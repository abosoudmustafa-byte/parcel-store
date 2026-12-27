const assert = require('node:assert/strict');
const {createDemoStore} = require('../web/browser-demo.js');
(async () => {
  const a = createDemoStore(), b = createDemoStore();
  const state = (store, q = '') => store.request('state?' + q);
  const post = (store, path, data = {}) => store.request(path, {method:'POST', body: JSON.stringify(data)});
  assert.equal((await state(a)).products.length, 6);
  assert.equal((await state(a, 'search=keyboard')).products.length, 1);
  assert.equal((await state(a,'sort=2')).products[0].price,120);
  assert.equal((await post(a,'add',{code:101,qty:2})).ok,true);
  assert.equal((await state(a)).total, 700);
  assert.equal((await state(b)).cart.length,0);
  assert.equal((await post(a,'undo')).ok,true);
  assert.equal((await state(a)).cart.length,0);
  assert.equal((await post(a,'add',{code:101,qty:1000})).ok,false);
  await post(a,'add',{code:101,qty:1});
  await post(a,'checkout',{customer:'Example Customer'});
  assert.equal((await state(a)).orders[0].status,'Pending');
  assert.equal((await state(a)).products[0].stock,24);
  assert.equal((await state(b)).products[0].stock,25);
  for (const status of ['Packed','Shipped','Delivered']) {
    assert.equal((await post(a,'process')).ok,true);
    assert.equal((await state(a)).orders[0].status,status);
  }
  assert.equal((await state(a)).waiting,0);
  assert.equal((await state(a)).best[0].quantity,1);
  assert.equal((await state(b)).orders.length,0);
  await post(a,'product',{name:'New Item',price:45,stock:5});
  assert.equal((await state(a)).products.length,7);
  assert.equal((await state(b)).products.length,6);
  console.log('Browser demo tests passed.');
})().catch(err=>{console.error(err);process.exitCode=1;});
