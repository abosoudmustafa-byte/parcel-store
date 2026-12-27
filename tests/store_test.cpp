#include "store.h"
#include <cassert>
#include <iostream>

int main() {
    Store a{QString()};
    Store b{QString()};
    DynArray<Product*> products;
    a.searchProducts("", 0, products);
    assert(products.size() == 6);
    const int code = products[0]->code;
    assert(a.findProduct(code));
    assert(a.addToCart(code, 2).ok);
    assert(a.cartTotal() == 2 * products[0]->price);
    assert(b.cart.empty());
    assert(a.undo().ok && a.cart.empty());
    assert(a.setQuantity(code, 1).ok);
    const int oldStock = a.findProduct(code)->stock;
    assert(a.checkout("Demo Customer").ok);
    assert(a.findProduct(code)->stock == oldStock - 1);
    assert(b.findProduct(code)->stock == oldStock);
    assert(a.waitingOrders() == 1 && b.waitingOrders() == 0);
    for (int i = 0; i < 3; ++i) assert(a.processNext().ok);
    assert(a.waitingOrders() == 0);
    assert(!a.processNext().ok);
    assert(a.addProduct("New item", 25, 5).ok);
    DynArray<Product*> extra;
    a.searchProducts("New item", 0, extra);
    assert(extra.size() == 1);
    std::cout << "Store core tests passed.\n";
}
