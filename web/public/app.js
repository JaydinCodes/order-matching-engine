const $ = id => document.getElementById(id);
const integer = new Intl.NumberFormat('en-US', { maximumFractionDigits: 0 });
const price = new Intl.NumberFormat('en-US', { minimumFractionDigits: 2, maximumFractionDigits: 2 });
const money = cents => cents == null ? '—' : '$' + price.format(cents / 100);
const number = n => integer.format(n);
const sum = (rows, key) => rows.reduce((total, row) => total + row[key], 0);
let engine;
let state = { acceptedOrders: 0, bids: [], asks: [], trades: [] };
let side = 0;

function call(name, ...args) {
  const ptr = engine[name](...args);
  return JSON.parse(engine.UTF8ToString(ptr));
}
function snapshot() { state = call('_ome_snapshot'); render(); }
function feedback(message, type = '') {
  $('feedback').textContent = message;
  $('feedback').className = 'feedback' + (type ? ' ' + type : '');
}
function setStatus(message, kind) {
  $('engine-state').className = 'engine-state ' + kind;
  $('engine-state').lastElementChild.textContent = message;
}
function cell(row, text, css = '') {
  const td = document.createElement('td');
  td.textContent = text;
  if (css) td.className = css;
  row.append(td);
  return td;
}
function empty(tbody, columns, message) {
  const td = cell(tbody.insertRow(), message, 'empty');
  td.colSpan = columns;
}
function renderLevels(id, rows, buy) {
  const tbody = $(id);
  const max = Math.max(1, ...rows.map(level => level.quantity));
  tbody.replaceChildren();
  if (!rows.length) { empty(tbody, 3, buy ? 'No buy orders' : 'No sell orders'); return; }
  for (const level of rows) {
    const row = tbody.insertRow();
    row.className = buy ? 'bid-row' : 'ask-row';
    cell(row, price.format(level.priceCents / 100), 'price-cell ' + (buy ? 'buy-text' : 'sell-text'));
    const qty = cell(row, number(level.quantity), 'qty-cell');
    const fill = document.createElement('span');
    fill.className = 'qty-fill';
    fill.style.width = (level.quantity / max * 100) + '%';
    fill.setAttribute('aria-hidden', 'true');
    qty.append(fill);
    const queue = cell(row, '');
    const details = document.createElement('details');
    const summary = document.createElement('summary');
    summary.textContent = number(level.orders.length);
    summary.setAttribute('aria-label', `${level.orders.length} orders at ${money(level.priceCents)}; inspect FIFO queue`);
    const list = document.createElement('ul');
    for (const order of level.orders) {
      const li = document.createElement('li');
      li.textContent = `#${order.id} · ${number(order.quantity)} · seq ${order.sequence}`;
      list.append(li);
    }
    details.append(summary, list);
    queue.append(details);
  }
}
function render() {
  const { bids, asks, trades, acceptedOrders } = state;
  const bestBid = bids[0]?.priceCents, bestAsk = asks[0]?.priceCents;
  $('last-price').textContent = money(trades.at(-1)?.priceCents);
  $('best-bid').textContent = money(bestBid);
  $('best-ask').textContent = money(bestAsk);
  $('spread').textContent = money(bestBid == null || bestAsk == null ? null : bestAsk - bestBid);
  $('volume').textContent = number(sum(trades, 'quantity'));
  const buyQty = sum(bids, 'quantity'), sellQty = sum(asks, 'quantity');
  const total = buyQty + sellQty;
  $('bid-bar').style.width = (total ? buyQty / total * 100 : 0) + '%';
  $('ask-bar').style.width = (total ? sellQty / total * 100 : 0) + '%';
  $('bid-total').textContent = number(buyQty) + ' bid units';
  $('ask-total').textContent = number(sellQty) + ' ask units';
  $('depth-display').setAttribute('aria-label', `${number(buyQty)} bid units, ${number(sellQty)} ask units`);
  $('resting-count').textContent = number([...bids, ...asks].reduce((n, level) => n + level.orders.length, 0)) + ' resting';
  $('accepted').textContent = number(acceptedOrders) + ' / 1,000';
  $('trade-count').textContent = number(trades.length) + (trades.length === 1 ? ' trade' : ' trades');
  renderLevels('bids', bids, true);
  renderLevels('asks', asks, false);
  const tbody = $('trades');
  tbody.replaceChildren();
  if (!trades.length) empty(tbody, 6, 'No trades yet. Submit a crossing order to generate a fill.');
  else for (const trade of [...trades].reverse()) {
    const row = tbody.insertRow();
    for (const value of [`#${trade.id}`, money(trade.priceCents), number(trade.quantity), `#${trade.buyId}`, `#${trade.sellId}`, trade.sequence]) cell(row, String(value));
  }
  $('export').disabled = !trades.length;
}
function setSide(next) {
  side = next;
  document.querySelectorAll('[data-side]').forEach(button => button.setAttribute('aria-pressed', String(Number(button.dataset.side) === side)));
  const submit = $('submit');
  submit.className = 'primary ' + (side === 0 ? 'buy-button' : 'sell-button');
  submit.firstChild.textContent = side === 0 ? 'Place buy order ' : 'Place sell order ';
}
function updateNotional() {
  const p = $('price').valueAsNumber, q = $('quantity').valueAsNumber;
  $('notional').textContent = Number.isFinite(p) && Number.isInteger(q) && p > 0 && q > 0 && p <= 1000000 && q <= 1000000 ? money(Math.round(p * 100) * q) : '—';
}
// All sample liquidity and fills go through the actual C++ engine.
const SAMPLE = [
  [0,9975,18],[0,9975,8],[0,9950,30],[0,9925,23],[0,9900,41],[0,9875,15],
  [1,10025,24],[1,10050,18],[1,10050,12],[1,10075,37],[1,10100,45],[1,10125,16],
  [0,10025,4],[1,9975,3]
];
function loadSample() {
  engine._ome_reset();
  for (const order of SAMPLE) {
    const result = call('_ome_submit', ...order, 0);
    if (!result.accepted) throw new Error(result.error);
  }
  snapshot();
  feedback('Sample loaded. Place a crossing order to watch the book update.', 'success');
}
function handleError(error) {
  console.error(error);
  setStatus('Engine unavailable', 'error');
  $('form-fields').disabled = true;
  $('load-demo').disabled = true;
  $('reset').disabled = true;
  $('export').disabled = true;
  feedback('Could not run the C++ WebAssembly engine. Check that the build completed and reload this page.', 'failure');
}
$('order-form').addEventListener('submit', event => {
  event.preventDefault();
  if (!engine || !$('order-form').reportValidity()) return;
  const p = $('price').valueAsNumber, q = $('quantity').valueAsNumber;
  const id = $('order-id').value === '' ? 0 : $('order-id').valueAsNumber;
  const cents = Math.round(p * 100);
  if (!Number.isFinite(p) || p < 0.01 || p > 1000000 || Math.abs(p * 100 - cents) > 0.00001 || !Number.isInteger(q) || q < 1 || q > 1000000 || !Number.isInteger(id) || id < 0 || id > 1000000000) {
    feedback('Enter a valid price, whole-number quantity and optional order ID.', 'failure'); return;
  }
  try {
    const result = call('_ome_submit', side, cents, q, id);
    if (!result.accepted) { feedback(`Order rejected: ${result.error}`, 'failure'); return; }
    snapshot();
    feedback(`Order #${result.orderId} accepted · ${number(result.filled)} filled · ${number(result.resting)} resting${result.tradeCount ? ` · ${result.tradeCount} ${result.tradeCount === 1 ? 'trade' : 'trades'}` : ''}.`, 'success');
    $('order-id').value = '';
  } catch (error) { handleError(error); }
});
document.querySelectorAll('[data-side]').forEach(button => button.addEventListener('click', () => setSide(Number(button.dataset.side))));
for (const id of ['price','quantity']) $(id).addEventListener('input', updateNotional);
$('load-demo').addEventListener('click', () => {
  if (!engine || (state.acceptedOrders && !window.confirm('Replace this session with a fresh sample book?'))) return;
  try { loadSample(); } catch (error) { handleError(error); }
});
$('reset').addEventListener('click', () => {
  if (!engine || (state.acceptedOrders && !window.confirm('Clear all orders and trade history in this tab?'))) return;
  try { engine._ome_reset(); snapshot(); feedback('Session reset. Submit your first limit order.'); } catch (error) { handleError(error); }
});
$('export').addEventListener('click', () => {
  if (!state.trades.length) return;
  const csv = ['trade_id,execution_price,quantity,buy_order_id,sell_order_id,sequence', ...state.trades.map(t => [t.id,(t.priceCents / 100).toFixed(2),t.quantity,t.buyId,t.sellId,t.sequence].join(','))].join('\r\n');
  const url = URL.createObjectURL(new Blob([csv + '\r\n'], { type: 'text/csv;charset=utf-8' }));
  const a = document.createElement('a');
  a.href = url; a.download = 'match-trades.csv'; document.body.append(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
});
async function init() {
  try {
    if (typeof WebAssembly !== 'object') throw new Error('WebAssembly not supported');
    const { default: createEngine } = await import('./engine.mjs');
    engine = await createEngine();
    loadSample();
    $('form-fields').disabled = false;
    $('load-demo').disabled = false;
    $('reset').disabled = false;
    setStatus('C++ engine ready', 'ready');
  } catch (error) { handleError(error); }
}
init();
