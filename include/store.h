#pragma once
#include <QString>
#include "structures.h"

struct Product {
    int code;
    QString name;
    double price;
    int stock;
};

struct CartItem {
    int code;
    int quantity;
};

struct OrderItem {
    int code;
    QString name;
    double price;
    int quantity;
};

struct Order {
    int id;
    QString customer;
    QString date;
    int status;
    double total;
    LinkedList<OrderItem> items;
};

struct Sale {
    QString name;
    int quantity;
};

struct Result {
    bool ok;
    QString text;
};

QString statusName(int status);

class Store {
public:
    explicit Store(const QString& folder);
    ~Store();

    LinkedList<CartItem> cart;

    Result addProduct(const QString& name, double price, int stock);
    Product* findProduct(int code);
    void searchProducts(const QString& text, int sortMode, DynArray<Product*>& out);

    Result addToCart(int code, int quantity);
    Result setQuantity(int code, int quantity);
    Result undo();
    double cartTotal();

    Result checkout(const QString& customer);
    Result processNext();
    void searchOrders(const QString& text, int sortMode, DynArray<Order*>& out);
    void bestSellers(DynArray<Sale>& out);
    int waitingOrders() const { return waiting.size(); }

private:
    DynArray<Product> catalog;
    LinkedList<Order*> orders;
    Queue<Order*> waiting;
    Stack<CartItem> history;
    QString folder;
    int nextOrderId = 1001;

    Node<CartItem>* findInCart(int code);
    void changeCart(int code, int quantity);
    void load();
    void save();
};
