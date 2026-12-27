#include <httplib.h>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryFile>
#include <QUuid>
#include <algorithm>
#include <chrono>
#include <map>
#include <memory>
#include <cmath>
#include <iostream>
#include <limits>
#include <mutex>
#include "store.h"

using httplib::Request;
using httplib::Response;

namespace {
constexpr int defaultPort = 8080;

using Clock = std::chrono::steady_clock;
struct DemoSession {
    Store store{QString()};
    Clock::time_point lastSeen = Clock::now();
    int actions = 0;
};

// Access only while holding the server mutex.
class DemoSessions {
    std::map<std::string, std::unique_ptr<DemoSession>> sessions;
public:
    DemoSession& get(const Request& req, Response& res) {
        const auto now = Clock::now();
        for (auto it = sessions.begin(); it != sessions.end();) {
            if (now - it->second->lastSeen > std::chrono::minutes(30))
                it = sessions.erase(it);
            else ++it;
        }
        const auto cookie = req.get_header_value("Cookie");
        const auto pos = cookie.find("parcel_demo=");
        std::string id;
        if (pos != std::string::npos && (pos == 0 || cookie[pos-1] == ' ' || cookie[pos-1] == ';')) {
            const auto start = pos + 12;
            id = cookie.substr(start, cookie.find(';', start) - start);
        }
        auto it = sessions.find(id);
        if (it == sessions.end()) {
            if (sessions.size() >= 128) {
                const auto oldest = std::min_element(sessions.begin(), sessions.end(),
                    [](const auto& a, const auto& b) {
                        return a.second->lastSeen < b.second->lastSeen;
                    });
                sessions.erase(oldest);
            }
            id = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
            it = sessions.emplace(id, std::make_unique<DemoSession>()).first;
            const auto secure = qEnvironmentVariableIsSet("RENDER") ? "; Secure" : "";
            res.set_header("Set-Cookie", "parcel_demo=" + id +
                "; Path=/; HttpOnly; SameSite=Strict" + secure);
        }
        it->second->lastSeen = now;
        return *it->second;
    }
};

void reply(Response &res, const QJsonObject &data) {
    res.set_header("Cache-Control", "no-store");
    res.set_content(QJsonDocument(data).toJson(QJsonDocument::Compact).toStdString(),
                    "application/json; charset=utf-8");
}

QString param(const Request &req, const char *key) {
    return QString::fromStdString(req.get_param_value(key));
}

QJsonObject snapshot(Store &store, const Request &req) {
    DynArray<Product*> products;
    DynArray<Order*> orders;
    DynArray<Sale> best;
    store.searchProducts(param(req, "search"), param(req, "sort").toInt(), products);
    store.searchOrders(param(req, "osearch"), param(req, "osort").toInt(), orders);
    store.bestSellers(best);

    QJsonArray catalog, cart, history, sales;
    for (int i = 0; i < products.size(); ++i) {
        const auto &p = *products[i];
        catalog.append(QJsonObject{{"code", p.code}, {"name", p.name},
                                   {"price", p.price}, {"stock", p.stock}});
    }
    for (auto n = store.cart.first(); n; n = n->next) {
        const auto &line = n->data;
        const auto *p = store.findProduct(line.code);
        if (!p) continue;
        cart.append(QJsonObject{{"code", p->code}, {"name", p->name},
                                {"qty", line.quantity}, {"subtotal", p->price * line.quantity}});
    }
    for (int i = 0; i < orders.size(); ++i) {
        const auto &o = *orders[i];
        QString items;
        for (auto n = o.items.first(); n; n = n->next) {
            items += n->data.name + " x" + QString::number(n->data.quantity) + "  ";
        }
        history.append(QJsonObject{{"id", o.id}, {"customer", o.customer},
                                   {"date", o.date}, {"items", items},
                                   {"total", o.total}, {"status", statusName(o.status)}});
    }
    for (int i = 0; i < best.size(); ++i) {
        sales.append(QJsonObject{{"name", best[i].name}, {"quantity", best[i].quantity}});
    }
    return {{"products", catalog}, {"cart", cart}, {"total", store.cartTotal()},
            {"orders", history}, {"waiting", store.waitingOrders()}, {"best", sales}};
}

Result change(Store &store, const std::string &path, const QJsonObject &body) {
    if (path == "/api/undo") return store.undo();
    if (path == "/api/process") return store.processNext();
    if (path == "/api/checkout") return store.checkout(body.value("customer").toString());
    if (path == "/api/product") {
        const double price = body.value("price").toDouble(-1);
        const int stock = body.value("stock").toInt(-1);
        if (!(price > 0) || !std::isfinite(price) || stock < 0)
            return {false, "Invalid product data"};
        return store.addProduct(body.value("name").toString(), price, stock);
    }
    const int code = body.value("code").toInt(-1);
    const int qty = body.value("qty").toInt(-1);
    if (code < 0 || qty < 0) return {false, "Invalid request"};
    if (path == "/api/setqty") return store.setQuantity(code, qty);
    if (path == "/api/add") {
        if (qty == 0) return {false, "Quantity must be positive"};
        for (auto n = store.cart.first(); n; n = n->next) {
            if (n->data.code == code &&
                qty > std::numeric_limits<int>::max() - n->data.quantity)
                return {false, "Out of stock"};
        }
        return store.addToCart(code, qty);
    }
    return {false, "Unknown action"};
}
} // namespace

int main(int argc, char **argv) {
    bool portOk = false;
    const int configuredPort = qEnvironmentVariableIntValue("PORT", &portOk);
    const int port = portOk && configuredPort > 0 && configuredPort <= 65535
        ? configuredPort : defaultPort;
    const bool demo = qEnvironmentVariable("DEMO_MODE") == "1";
    if (argc == 2 && std::string(argv[1]) == "--health") {
        httplib::Client client("127.0.0.1", port);
        const auto res = client.Get("/health");
        return res && res->status == 200 ? 0 : 1;
    }
    QFile page("web/index.html");
    if (!page.open(QIODevice::ReadOnly)) {
        std::cerr << "Cannot open web/index.html\n";
        return 1;
    }
    auto html = page.readAll().toStdString();
    if (demo) {
        const auto marker = html.find("<main>");
        if (marker != std::string::npos) {
            html.insert(marker + 6, "<div role=\"note\" style=\"padding:12px 16px;margin-bottom:16px;border:1px solid #7c91dc;border-radius:10px;\">Public demo: use fictional names. Your store is isolated and temporary.</div>");
        }
    }
    const QString dataDir = QDir::current().absoluteFilePath("data");
    std::unique_ptr<Store> store;
    if (!demo) {
        QTemporaryFile probe(dataDir + "/.write-test-XXXXXX");
        if (!QDir().mkpath(dataDir) || !probe.open()) {
            std::cerr << "Cannot write the store data directory\n";
            return 1;
        }
        probe.remove();
        store = std::make_unique<Store>(dataDir);
    }
    DemoSessions sessions;
    std::mutex mutex;
    httplib::Server server;
    server.set_payload_max_length(16 * 1024);
    server.Get("/health", [](const Request &, Response &res) {
        reply(res, {{"ok", true}});
    });

    // Only the dashboard is public. Data and source files are never served.
    server.Get(R"(/(index\.html)?)", [&](const Request &req, Response &res) {
        if (demo) {
            std::lock_guard<std::mutex> lock(mutex);
            sessions.get(req, res);
        }
        res.set_header("Cache-Control", "no-store");
        res.set_content(html, "text/html; charset=utf-8");
    });
    server.Get("/api/state", [&](const Request &req, Response &res) {
        std::lock_guard<std::mutex> lock(mutex);
        auto& current = demo ? sessions.get(req, res).store : *store;
        reply(res, snapshot(current, req));
    });
    server.Post(R"(/api/(add|setqty|undo|checkout|process|product))",
        [&](const Request &req, Response &res) {
            const auto json = QJsonDocument::fromJson(QByteArray::fromStdString(req.body));
            Result result{false, "Expected a JSON object"};
            if (json.isObject() &&
                req.get_header_value("Content-Type").find("application/json") == 0) {
                // The shared cart, undo history and order queue form one store.
                std::lock_guard<std::mutex> lock(mutex);
                if (demo) {
                    auto& session = sessions.get(req, res);
                    const auto body = json.object();
                    if (session.actions >= 250) {
                        result = {false, "Demo action limit reached. Open a new private window to start again."};
                    } else if (body.value("name").toString().size() > 100 ||
                               body.value("customer").toString().size() > 100 ||
                               body.value("stock").toDouble() > 100000 ||
                               body.value("qty").toDouble() > 100000 ||
                               body.value("price").toDouble() > 10000000) {
                        result = {false, "Demo input exceeds the allowed limit"};
                    } else {
                        ++session.actions;
                        result = change(session.store, req.path, body);
                    }
                } else {
                    result = change(*store, req.path, json.object());
                }
            }
            reply(res, {{"ok", result.ok}, {"text", result.text}});
        });
    std::cout << "Parcel listening on port " << port << std::endl;
    return server.listen("0.0.0.0", port) ? 0 : 1;
}
