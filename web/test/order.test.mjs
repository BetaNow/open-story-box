import test from 'node:test';
import assert from 'node:assert/strict';
import { sendOrder } from '../lib/order.js';
import { BoxUnreachable } from '../lib/box.js';
import { ORDER_NOT_SAVED } from '../lib/labels.js';

const s = (id) => ({ id });
const ids = (list) => list.map((x) => x.id);
const refused = () => new Error('Invalid order: the list changed, reload the page');

// A fake box: `replies` says, attempt by attempt, what the PUT answers; refresh() moves the
// order on screen to the next list of `screens` (like render() after a reload).
function fake(screens, replies, refreshFails = null) {
  let screen = 0;
  const puts = [];
  let refreshes = 0;
  return {
    puts,
    get refreshes() { return refreshes; },
    order: () => screens[screen].slice(),
    put: async (list) => {
      puts.push(ids(list));
      const reply = replies[puts.length - 1];
      if (reply) throw reply;
    },
    refresh: async () => {
      refreshes++;
      if (refreshFails) throw refreshFails;
      screen = Math.min(screen + 1, screens.length - 1);
    },
  };
}

test('sendOrder: accepted the first time, no reload', async () => {
  const f = fake([[s('b'), s('a')]], []);
  const accepted = await sendOrder(f);
  assert.deepEqual(ids(accepted), ['b', 'a']);
  assert.deepEqual(f.puts, [['b', 'a']]);
  assert.equal(f.refreshes, 0);
});

test('sendOrder: refused (a story arrived during an upload), reloaded, merged, resent without error', async () => {
  const f = fake([[s('b'), s('a')], [s('b'), s('a'), s('c')]], [refused()]);
  const accepted = await sendOrder(f);
  assert.deepEqual(ids(accepted), ['b', 'a', 'c']);
  assert.deepEqual(f.puts, [['b', 'a'], ['b', 'a', 'c']]);
  assert.equal(f.refreshes, 1);
});

test('sendOrder: an upload of several files; resend as long as the box’s list changes', async () => {
  const f = fake(
    [[s('b'), s('a')], [s('b'), s('a'), s('c')], [s('b'), s('a'), s('c'), s('d')], [s('b'), s('a'), s('c'), s('d'), s('e')]],
    [refused(), refused(), refused()]);
  const accepted = await sendOrder(f);
  assert.deepEqual(ids(accepted), ['b', 'a', 'c', 'd', 'e']);
  assert.equal(f.puts.length, 4);
  assert.equal(f.refreshes, 3);
});

test('sendOrder: a second refusal with an unchanged list: the page’s message, without "reload"', async () => {
  const second = new Error('Error writing to the card');
  const f = fake([[s('b'), s('a')]], [new Error('Error 500'), second]);
  await assert.rejects(sendOrder(f), (err) => {
    assert.equal(err.message, ORDER_NOT_SAVED);
    assert.ok(!/reload/i.test(err.message));
    assert.equal(err.cause, second);
    return true;
  });
  assert.equal(f.puts.length, 2);  // a single new attempt
});

test('sendOrder: never endless (attempt limit)', async () => {
  const screens = Array.from({ length: 30 }, (_, i) => Array.from({ length: i + 2 }, (__, j) => s('x' + j)));
  const f = fake(screens, Array.from({ length: 30 }, refused));
  await assert.rejects(sendOrder({ order: f.order, put: f.put, refresh: f.refresh, maxTries: 5 }), { message: ORDER_NOT_SAVED });
  assert.equal(f.puts.length, 5);
});

test('sendOrder: box asleep on the first send: BoxUnreachable as is, no reload and no new attempt', async () => {
  const f = fake([[s('b'), s('a')]], [new BoxUnreachable()]);
  await assert.rejects(sendOrder(f), (err) => err instanceof BoxUnreachable);
  assert.equal(f.refreshes, 0);
  assert.equal(f.puts.length, 1);
});

test('sendOrder: box asleep during the reload or the new attempt: BoxUnreachable', async () => {
  const a = fake([[s('b'), s('a')]], [refused()], new BoxUnreachable());
  await assert.rejects(sendOrder(a), (err) => err instanceof BoxUnreachable);
  const b = fake([[s('b'), s('a')], [s('b'), s('a'), s('c')]], [refused(), new BoxUnreachable()]);
  await assert.rejects(sendOrder(b), (err) => err instanceof BoxUnreachable);
});

test('sendOrder: reload fails (another reason): the page’s message', async () => {
  const f = fake([[s('b'), s('a')]], [refused()], new Error('SD card not found'));
  await assert.rejects(sendOrder(f), { message: ORDER_NOT_SAVED });
});
