#include "store.h"
#include <QDate>
#include <QFile>
#include <QTextStream>
#include <limits>

QString statusName(int status) {
    const char* names[] = {"Pending", "Packed", "Shipped", "Delivered"};
    return names[status];
}

static QString cleanText(QString text) {
    return text.remove('|').simplified();
}

Store::Store(const QString& path) : folder(path) {
    load();
    if (catalog.size() == 0) {
        addProduct("Wireless Mouse", 350, 25);
        addProduct("Mechanical Keyboard", 1200, 10);
        addProduct("USB-C Cable", 120, 60);
        addProduct("Headphones", 850, 4);
        addProduct("Laptop Stand", 600, 15);
        addProduct("Webcam", 950, 8);
    }
}

Store::~Store() {
    for (auto n = orders.first(); n; n = n->next) delete n->data;
}

Result Store::addProduct(const QString& name, double price, int stock) {
    QString clean = cleanText(name);
    if (clean.isEmpty() || price <= 0 || stock < 0) return {false, "Invalid product data"};
    int code = catalog.size() ? catalog[catalog.size() - 1].code + 1 : 101;
    catalog.push({code, clean, price, stock});
    save();
    return {true, "Product added to catalog"};
}

Product* Store::findProduct(int code) {
    int low = 0, high = catalog.size() - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (catalog[mid].code == code) return &catalog[mid];
        if (catalog[mid].code < code) low = mid + 1;
        else high = mid - 1;
    }
    return nullptr;
}

void Store::searchProducts(const QString& text, int sortMode, DynArray<Product*>& out) {
    for (int i = 0; i < catalog.size(); i++) {
        Product& p = catalog[i];
        if (p.name.contains(text, Qt::CaseInsensitive) || QString::number(p.code) == text)
            out.push(&p);
    }
    mergeSort(out, 0, out.size() - 1, [sortMode](Product* a, Product* b) {
        if (sortMode == 1) return a->name.toLower() < b->name.toLower();
        if (sortMode == 2) return a->price < b->price;
        if (sortMode == 3) return a->price > b->price;
        return a->code < b->code;
    });
}

Node<CartItem>* Store::findInCart(int code) {
    for (auto n = cart.first(); n; n = n->next)
        if (n->data.code == code) return n;
    return nullptr;
}

void Store::changeCart(int code, int quantity) {
    Node<CartItem>* node = findInCart(code);
    if (quantity == 0) {
        if (node) cart.remove(node);
    } else if (node) {
        node->data.quantity = quantity;
    } else {
        cart.add({code, quantity});
    }
}

Result Store::setQuantity(int code, int quantity) {
    Product* p = findProduct(code);
    if (!p || quantity < 0) return {false, "Invalid request"};
    if (quantity > p->stock) return {false, "Out of stock"};
    Node<CartItem>* node = findInCart(code);
    int old = node ? node->data.quantity : 0;
    if (old == quantity) return {true, "No change"};
    history.push({code, old});
    changeCart(code, quantity);
    return {true, quantity ? "Cart updated" : "Product removed from cart"};
}

Result Store::addToCart(int code, int quantity) {
    Node<CartItem>* node = findInCart(code);
    Result r = setQuantity(code, quantity + (node ? node->data.quantity : 0));
    if (r.ok) r.text = "Product added to cart";
    return r;
}

Result Store::undo() {
    if (history.empty()) return {false, "Nothing to undo"};
    CartItem last = history.pop();
    changeCart(last.code, last.quantity);
    return {true, "Last action undone"};
}

double Store::cartTotal() {
    double total = 0;
    for (auto n = cart.first(); n; n = n->next)
        total += findProduct(n->data.code)->price * n->data.quantity;
    return total;
}

Result Store::checkout(const QString& customer) {
    QString name = cleanText(customer);
    if (name.isEmpty()) return {false, "Enter the customer name"};
    if (cart.empty()) return {false, "Cart is empty"};
    Order* order = new Order;
    order->id = nextOrderId++;
    order->customer = name;
    order->date = QDate::currentDate().toString(Qt::ISODate);
    order->status = 0;
    order->total = cartTotal();
    for (auto n = cart.first(); n; n = n->next) {
        Product* p = findProduct(n->data.code);
        p->stock -= n->data.quantity;
        order->items.add({p->code, p->name, p->price, n->data.quantity});
    }
    orders.add(order);
    waiting.enqueue(order);
    cart.clear();
    history.clear();
    save();
    return {true, QString("Order #%1 placed").arg(order->id)};
}

Result Store::processNext() {
    if (waiting.empty()) return {false, "No orders waiting"};
    Order* order = waiting.front();
    order->status++;
    if (order->status == 3) waiting.dequeue();
    save();
    return {true, QString("Order #%1 %2").arg(order->id).arg(statusName(order->status).toLower())};
}

void Store::searchOrders(const QString& text, int sortMode, DynArray<Order*>& out) {
    for (auto n = orders.first(); n; n = n->next) {
        Order* o = n->data;
        if (o->customer.contains(text, Qt::CaseInsensitive) || QString::number(o->id) == text)
            out.push(o);
    }
    mergeSort(out, 0, out.size() - 1, [sortMode](Order* a, Order* b) {
        if (sortMode == 1) return a->total > b->total;
        if (a->date != b->date) return a->date > b->date;
        return a->id > b->id;
    });
}

void Store::bestSellers(DynArray<Sale>& out) {
    for (auto n = orders.first(); n; n = n->next) {
        for (auto item = n->data->items.first(); item; item = item->next) {
            int i = 0;
            while (i < out.size() && out[i].name != item->data.name) i++;
            if (i == out.size()) out.push({item->data.name, 0});
            out[i].quantity += item->data.quantity;
        }
    }
    mergeSort(out, 0, out.size() - 1, [](const Sale& a, const Sale& b) {
        return a.quantity > b.quantity;
    });
}

void Store::save() {
    // An empty path denotes an isolated, in-memory demo store.
    if (folder.isEmpty()) return;
    QFile products(folder + "/catalog.txt");
    if (products.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&products);
        // Preserve prices when the text files are loaded after a restart.
        out.setRealNumberPrecision(std::numeric_limits<double>::max_digits10);
        for (int i = 0; i < catalog.size(); i++) {
            Product& p = catalog[i];
            out << p.code << '|' << p.name << '|' << p.price << '|' << p.stock << '\n';
        }
    }
    QFile file(folder + "/orders.txt");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream out(&file);
    out.setRealNumberPrecision(std::numeric_limits<double>::max_digits10);
    for (auto n = orders.first(); n; n = n->next) {
        Order* o = n->data;
        out << "O|" << o->id << '|' << o->customer << '|' << o->date << '|' << o->status << '|' << o->total << '\n';
        for (auto i = o->items.first(); i; i = i->next)
            out << "I|" << i->data.code << '|' << i->data.name << '|' << i->data.price << '|' << i->data.quantity << '\n';
    }
}

void Store::load() {
    if (folder.isEmpty()) return;
    QFile products(folder + "/catalog.txt");
    if (products.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&products);
        while (!in.atEnd()) {
            QString line = in.readLine();
            auto part = [&line](int i) { return line.section('|', i, i); };
            catalog.push({part(0).toInt(), part(1), part(2).toDouble(), part(3).toInt()});
        }
    }
    QFile file(folder + "/orders.txt");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in(&file);
    Order* current = nullptr;
    while (!in.atEnd()) {
        QString line = in.readLine();
        auto part = [&line](int i) { return line.section('|', i, i); };
        if (part(0) == "O") {
            current = new Order;
            current->id = part(1).toInt();
            current->customer = part(2);
            current->date = part(3);
            current->status = part(4).toInt();
            current->total = part(5).toDouble();
            orders.add(current);
            if (current->status < 3) waiting.enqueue(current);
            nextOrderId = current->id + 1;
        } else if (current) {
            current->items.add({part(1).toInt(), part(2), part(3).toDouble(), part(4).toInt()});
        }
    }
}
