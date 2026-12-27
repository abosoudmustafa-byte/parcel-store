/* Client-side equivalent of the Parcel API, used only for the static demo.
   The native C++ backend remains the canonical full-stack implementation. */
function createDemoStore() {
  const products = [
    ['Wireless Mouse', 350, 25],
    ['Mechanical Keyboard', 1200, 10],
    ['USB-C Cable', 120, 60],
    ['Headphones', 850, 4],
    ['Laptop Stand', 600, 15],
    ['Webcam', 950, 8],
  ].map(([name, price, stock], i) => ({code: 101 + i, name, price, stock}));
  const cart = new Map(), orders = [], history = [];
  const statuses = ['Pending', 'Packed', 'Shipped', 'Delivered'];
  let nextOrder = 1001;
  const result = (ok, text) => ({ok, text});
  const clean = value => typeof value === 'string' ? value.replaceAll('|', '').trim().replace(/\s+/g, ' ') : '';
  const product = code => products.find(p => p.code === code);
  const setCart = (code, quantity) => quantity === 0 ? cart.delete(code) : cart.set(code, quantity);
  const cartLines = () => [...cart].map(([code, qty]) => ({code, name: product(code).name, qty, subtotal: product(code).price * qty}));
  const total = () => cartLines().reduce((sum, line) => sum + line.subtotal, 0);
  function changeQuantity(code, quantity) {
    const p = product(code);
    if (!p || !Number.isSafeInteger(quantity) || quantity < 0) return result(false, 'Invalid request');
    if (quantity > p.stock) return result(false, 'Out of stock');
    const old = cart.get(code) || 0;
    if (old === quantity) return result(true, 'No change');
    history.push({code, quantity: old});
    setCart(code, quantity);
    return result(true, quantity ? 'Cart updated' : 'Product removed from cart');
  }
  function snapshot(query) {
    const term = (query.get('search') || '').toLowerCase(), sort = Number(query.get('sort'));
    const orderTerm = (query.get('osearch') || '').toLowerCase(), orderSort = Number(query.get('osort'));
    const catalog = products.filter(p => p.name.toLowerCase().includes(term) || String(p.code) === term)
      .map(p => ({...p}));
    catalog.sort((a, b) => sort === 1 ? a.name.toLowerCase().localeCompare(b.name.toLowerCase()) :
      sort === 2 ? a.price - b.price : sort === 3 ? b.price - a.price : a.code - b.code);
    const orderRows = orders.filter(o => o.customer.toLowerCase().includes(orderTerm) || String(o.id) === orderTerm)
      .map(o => ({id: o.id, customer: o.customer, date: o.date, total: o.total,
        status: statuses[o.status], items: o.lines.map(i => i.name + ' x' + i.qty).join('  ')}));
    orderRows.sort((a, b) => orderSort === 1 ? b.total - a.total : b.date.localeCompare(a.date) || b.id - a.id);
    const sales = new Map();
    for (const order of orders) for (const item of order.lines) sales.set(item.name, (sales.get(item.name) || 0) + item.qty);
    return {products: catalog, cart: cartLines(), total: total(), orders: orderRows,
      waiting: orders.filter(o => o.status < 3).length,
      best: [...sales].map(([name, quantity]) => ({name, quantity})).sort((a, b) => b.quantity - a.quantity)};
  }
  async function request(path, options = {}) {
    if (options.signal?.aborted) throw new Error('Request cancelled');
    const url = new URL(path, 'https://parcel.demo/');
    const action = url.pathname.slice(1);
    if (action === 'state') return snapshot(url.searchParams);
    let body = {};
    try { body = JSON.parse(options.body || '{}'); } catch { return result(false, 'Invalid JSON'); }
    if (action === 'add') {
      if (!Number.isSafeInteger(body.qty) || body.qty <= 0) return result(false, 'Quantity must be positive');
      const r = changeQuantity(body.code, (cart.get(body.code) || 0) + body.qty);
      return r.ok ? result(true, 'Product added to cart') : r;
    }
    if (action === 'setqty') return changeQuantity(body.code, body.qty);
    if (action === 'undo') {
      if (!history.length) return result(false, 'Nothing to undo');
      const last = history.pop();
      setCart(last.code, last.quantity);
      return result(true, 'Last action undone');
    }
    if (action === 'product') {
      const name = clean(body.name), {price, stock} = body;
      if (!name || name.length > 100 || !Number.isFinite(price) || price <= 0 || price > 1e7 ||
          !Number.isSafeInteger(stock) || stock < 0 || stock > 100000) return result(false, 'Invalid product data');
      products.push({code: products.at(-1).code + 1, name, price, stock});
      return result(true, 'Product added to catalog');
    }
    if (action === 'checkout') {
      const name = clean(body.customer);
      if (!name || name.length > 100) return result(false, 'Enter a fictional customer name');
      if (!cart.size) return result(false, 'Cart is empty');
      const lines = cartLines(), now = new Date();
      const date = [now.getFullYear(), String(now.getMonth()+1).padStart(2,'0'), String(now.getDate()).padStart(2,'0')].join('-');
      const order = {id: nextOrder++, customer: name, date, status: 0, total: total(), lines};
      for (const item of lines) product(item.code).stock -= item.qty;
      orders.push(order);
      cart.clear();
      history.length = 0;
      return result(true, 'Order #' + order.id + ' placed');
    }
    if (action === 'process') {
      const order = orders.find(o => o.status < 3);
      if (!order) return result(false, 'No orders waiting');
      order.status++;
      return result(true, 'Order #' + order.id + ' ' + statuses[order.status].toLowerCase());
    }
    return result(false, 'Unknown action');
  }
  return {request};
}
if (typeof module !== 'undefined' && module.exports) module.exports = {createDemoStore};
if (typeof window !== 'undefined') window.parcelDemo = createDemoStore();
