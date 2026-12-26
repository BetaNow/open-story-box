import test from 'node:test';
import assert from 'node:assert/strict';
import { createBoxLink, createQueue, createHiddenLog, BoxUnreachable, ScreenOff } from '../lib/box.js';
import { ASLEEP_BANNER, SCREEN_OFF, UPLOAD_ABORTED, boxErrorMessage } from '../lib/labels.js';

// Fake clock and timers: nothing fires without advance().
function fakeClock() {
  let t = 0;
  let nextId = 1;
  const timers = new Map();
  return {
    now: () => t,
    setTimer(fn, ms) { const id = nextId++; timers.set(id, { at: t + ms, ms, fn }); return id; },
    clearTimer(id) { timers.delete(id); },
    armed: () => [...timers.values()].map((x) => x.ms),
    async advance(ms) {
      const end = t + ms;
      for (;;) {
        const due = [...timers.entries()].filter(([, x]) => x.at <= end).sort((a, b) => a[1].at - b[1].at)[0];
        if (!due) break;
        timers.delete(due[0]);
        t = due[1].at;
        due[1].fn();
        await flush();
      }
      t = end;
      await flush();
    },
  };
}
const flush = async () => { for (let i = 0; i < 10; i++) await Promise.resolve(); };

const json = (status, body) => ({ ok: status >= 200 && status < 300, status, json: async () => body });

// Fake fetch: handler(path, options) -> { delay?, res? | fail? }
function fakeFetch(clock, handler) {
  const calls = [];
  const fn = (path, options = {}) => {
    calls.push({ path, options });
    const plan = handler(path, options, calls.length);
    return new Promise((resolve, reject) => {
      if (options.signal) {
        options.signal.addEventListener('abort', () => reject(new Error('aborted')));
      }
      if (plan.fail) { reject(new Error('network')); return; }
      if (plan.delay) clock.setTimer(() => resolve(plan.res), plan.delay);
      else resolve(plan.res);
    });
  };
  fn.calls = calls;
  return fn;
}

function setup(handler, extra = {}) {
  const clock = fakeClock();
  const fetchFn = fakeFetch(clock, handler);
  const states = [];
  const wakes = [];
  const link = createBoxLink({
    fetchFn,
    now: clock.now,
    setTimer: clock.setTimer,
    clearTimer: clock.clearTimer,
    onState: (s) => states.push(s),
    onWake: () => wakes.push(clock.now()),
    ...extra,
  });
  return { clock, fetchFn, states, wakes, link };
}

test('starting state: connecting', () => {
  const { link } = setup(() => ({ res: json(200, {}) }));
  assert.equal(link.state, 'connecting');
});

test('response received: state awake', async () => {
  const { link, states, fetchFn } = setup(() => ({ res: json(200, { ok: 1 }) }));
  const data = await link.request('/api/info');
  assert.deepEqual(data, { ok: 1 });
  assert.equal(link.state, 'awake');
  assert.deepEqual(states, ['awake']);
  assert.equal(fetchFn.calls[0].options.cache, 'no-store');
});

test('HTTP error: the box’s message, still awake', async () => {
  const { link, clock } = setup(() => ({ res: json(400, { error: 'Title too long' }) }));
  await assert.rejects(link.request('/api/x'), (e) => e.message === 'Title too long' && e.status === 400 && !(e instanceof BoxUnreachable));
  assert.equal(link.state, 'awake');
  assert.deepEqual(clock.armed(), []);
});

test('HTTP error without a message: the problem and the fix in the page’s words (not “Error 500”)', async () => {
  const { link } = setup(() => ({ res: { ok: false, status: 500, json: async () => { throw new SyntaxError('not JSON'); } } }));
  await assert.rejects(link.request('/api/x'),
    { message: 'The box couldn’t do that (error 500). Try again in a moment.' });
  const other = setup(() => ({ res: json(503, {}) }));  // JSON without "error"
  await assert.rejects(other.link.request('/api/x'), { message: boxErrorMessage(503) });
});

test('network failure: BoxUnreachable, state asleep, retry every 5 s', async () => {
  const { link, clock } = setup(() => ({ fail: true }));
  await assert.rejects(link.request('/api/info'), (e) => e instanceof BoxUnreachable && e.message === ASLEEP_BANNER);
  assert.equal(link.state, 'asleep');
  assert.ok(clock.armed().includes(5000));
});

test('wake up: a successful /api/info turns awake and calls onWake once', async () => {
  let n = 0;
  const { link, clock, wakes, states } = setup((path) => {
    n++;
    return n <= 3 ? { fail: true } : { res: json(200, {}) }; // request + 2 failed retries, then success
  });
  await assert.rejects(link.request('/api/info'), BoxUnreachable);
  await clock.advance(5000);
  assert.equal(link.state, 'asleep');
  await clock.advance(5000);
  assert.equal(link.state, 'asleep');
  assert.equal(wakes.length, 0);
  await clock.advance(5000);
  assert.equal(link.state, 'awake');
  assert.equal(wakes.length, 1);
  assert.deepEqual(clock.armed(), []);
  await clock.advance(60000);
  assert.equal(wakes.length, 1);
  assert.deepEqual(states, ['asleep', 'awake']);
});

test('request succeeds while asleep: wake up, retries stopped', async () => {
  let n = 0;
  const { link, clock, wakes } = setup(() => (++n === 1 ? { fail: true } : { res: json(200, {}) }));
  await assert.rejects(link.request('/api/info'), BoxUnreachable);
  await link.request('/api/stories');
  assert.equal(link.state, 'awake');
  assert.equal(wakes.length, 1);
  assert.deepEqual(clock.armed(), []);
});

test('failure while asleep: a single retry loop', async () => {
  const { link, clock } = setup(() => ({ fail: true }));
  await assert.rejects(link.request('/api/a'), BoxUnreachable);
  await assert.rejects(link.request('/api/b'), BoxUnreachable);
  assert.equal(clock.armed().filter((ms) => ms === 5000).length, 1);
});

test('slow response (8 s): not asleep', async () => {
  const { link, clock, states } = setup(() => ({ delay: 8000, res: json(200, { ok: true }) }));
  const p = link.request('/api/info');
  await clock.advance(8000);
  assert.deepEqual(await p, { ok: true });
  assert.equal(link.state, 'awake');
  assert.ok(!states.includes('asleep'));
});

test('timeout passed (20 s): asleep', async () => {
  const { link, clock } = setup(() => ({ delay: 60000, res: json(200, {}) }));
  const p = link.request('/api/info');
  const outcome = assert.rejects(p, BoxUnreachable);
  await clock.advance(20000);
  await outcome;
  assert.equal(link.state, 'asleep');
});

test('25 min without an exchange (the WiFi turns off): maybe-asleep; 24 min: awake', async () => {
  const { link, clock, states } = setup(() => ({ res: json(200, {}) }));
  await link.request('/api/info');
  await clock.advance(24 * 60 * 1000);
  link.refreshState();
  assert.equal(link.state, 'awake');
  await clock.advance(60 * 1000);
  link.refreshState();
  assert.equal(link.state, 'maybe-asleep');
  assert.deepEqual(states, ['awake', 'maybe-asleep']);
});

test('no request on its own while the box is awake', async () => {
  const { link, clock, fetchFn } = setup(() => ({ res: json(200, {}) }));
  await link.request('/api/info');
  for (let i = 0; i < 4; i++) { await clock.advance(30 * 60 * 1000); link.refreshState(); }
  assert.equal(fetchFn.calls.length, 1);
});

test('check: true if the box answers, false otherwise', async () => {
  const ok = setup(() => ({ res: json(200, {}) }));
  assert.equal(await ok.link.check(), true);
  const ko = setup(() => ({ fail: true }));
  assert.equal(await ko.link.check(), false);
  assert.equal(ko.link.state, 'asleep');
});

// Update started while the page is retrying: the retry already on its way does not restart the
// loop (the box is rebooting, its silence is expected).
test('reboot mode: a retry already on its way does not restart the loop; "nothing learned" resumes it', async () => {
  let n = 0;
  const { link, clock } = setup(() => (++n === 1 ? { fail: true } : { delay: 60000, res: json(200, {}) }));
  await assert.rejects(link.request('/api/info'), BoxUnreachable);  // asleep, retry in 5 s
  await clock.advance(5000);   // retry on its way; it will pass the 20 s timeout
  link.beginReboot();
  await clock.advance(20000);  // the retry fails
  assert.ok(!clock.armed().includes(5000));
  await clock.advance(60000);
  assert.equal(n, 2);          // no other retry during the reboot
  link.endReboot(null);        // nothing learned: the previous state (asleep), retries included
  assert.equal(link.state, 'asleep');
  assert.ok(clock.armed().includes(5000));
});

test('createHiddenLog: hidden since t (screen off, other tab), or hidden now', () => {
  const log = createHiddenLog();
  assert.equal(log.since(0), false);
  log.change(true, 10);   // screen off at 10
  assert.equal(log.since(5), true);
  assert.equal(log.since(50), true);   // still hidden
  log.change(false, 20);  // back on at 20
  assert.equal(log.since(5), true);
  assert.equal(log.since(10), true);
  assert.equal(log.since(15), false);  // upload started after the screen went off
  log.change(false, 30);  // one more "visible" changes nothing
  assert.equal(log.since(5), true);
  log.change(true, 40);
  log.change(true, 45);   // still hidden: the moment kept stays 40
  log.change(false, 50);
  assert.equal(log.since(42), false);
  assert.equal(log.since(40), true);
});

test('createQueue(1): one task at a time', async () => {
  const q = createQueue(1);
  let running = 0;
  let max = 0;
  const task = (i) => async () => {
    running++; max = Math.max(max, running);
    await new Promise((r) => setImmediate(r));
    running--;
    return i;
  };
  const results = await Promise.all([1, 2, 3, 4, 5].map((i) => q.run(task(i))));
  assert.equal(max, 1);
  assert.deepEqual(results, [1, 2, 3, 4, 5]);
});

test('createQueue(2): never more than two tasks', async () => {
  const q = createQueue(2);
  let running = 0;
  let max = 0;
  const task = async () => {
    running++; max = Math.max(max, running);
    await new Promise((r) => setImmediate(r));
    running--;
  };
  await Promise.all([1, 2, 3, 4, 5].map(() => q.run(task)));
  assert.equal(max, 2);
});

test('createQueue: a failed task does not stop the queue', async () => {
  const q = createQueue(1);
  const a = q.run(async () => { throw new Error('failed'); });
  const b = q.run(async () => 'ok');
  await assert.rejects(a, { message: 'failed' });
  assert.equal(await b, 'ok');
});

// ---------- upload (fake XMLHttpRequest) ----------
// The browser calls only one of onload / onerror / onabort / ontimeout; here the test does it.
class FakeXHR {
  constructor() {
    this.upload = {};
    this.status = 0;
    this.responseText = '';
    this.aborted = false;
    FakeXHR.last = this;
  }
  open(method, url) { this.method = method; this.url = url; }
  send(body) { this.body = body; }
  respond(status, text) { this.status = status; this.responseText = text; this.onload(); }
  progress(loaded, total) { this.upload.onprogress({ lengthComputable: true, loaded, total }); }
  // Like the browser: abort() reports the stop through onabort.
  abort() { this.aborted = true; if (this.onabort) this.onabort(); }
}

async function withFakeXHR(fn) {
  const saved = globalThis.XMLHttpRequest;
  globalThis.XMLHttpRequest = FakeXHR;
  try {
    await fn();
  } finally {
    if (saved === undefined) delete globalThis.XMLHttpRequest;
    else globalThis.XMLHttpRequest = saved;
  }
}

// Promise whose outcome can be read without awaiting it (to check that it is settled).
function track(promise) {
  const t = { settled: false, value: undefined, error: undefined };
  t.done = promise.then((v) => { t.settled = true; t.value = v; }, (e) => { t.settled = true; t.error = e; });
  return t;
}

test('successful upload: POST, progress, contact noted, data returned', () => withFakeXHR(async () => {
  const { link, states } = setup(() => ({ res: json(200, {}) }));
  const progress = [];
  const form = { fake: 'form' };
  const p = link.upload('/api/stories', form, (f) => progress.push(f));
  const xhr = FakeXHR.last;
  assert.equal(xhr.method, 'POST');
  assert.equal(xhr.url, '/api/stories');
  assert.equal(xhr.body, form);
  xhr.upload.onprogress({ lengthComputable: true, loaded: 25, total: 100 });
  xhr.upload.onprogress({ lengthComputable: false, loaded: 50, total: 0 });
  xhr.respond(200, '{"id":"0a1b2c3d"}');
  assert.deepEqual(await p, { id: '0a1b2c3d' });
  assert.deepEqual(progress, [0.25]);
  assert.equal(link.state, 'awake');
  assert.deepEqual(states, ['awake']);
}));

test('upload, network failure: BoxUnreachable, state asleep, retries started', () => withFakeXHR(async () => {
  const { link, clock } = setup(() => ({ fail: true }));
  const p = link.upload('/api/stories', {});
  FakeXHR.last.onerror();
  await assert.rejects(p, (err) => err instanceof BoxUnreachable && err.message === ASLEEP_BANNER);
  assert.equal(link.state, 'asleep');
  assert.deepEqual(clock.armed(), [5000]);
}));

test('upload, 507 without a message: "Card full", the box stays awake', () => withFakeXHR(async () => {
  const { link } = setup(() => ({ res: json(200, {}) }));
  const p = link.upload('/api/stories', {});
  FakeXHR.last.respond(507, '');
  await assert.rejects(p, (err) => !(err instanceof BoxUnreachable) && err.message === 'Card full' && err.status === 507);
  assert.equal(link.state, 'awake');
}));

test('upload, refusal without a message: the problem and the fix in the page’s words', () => withFakeXHR(async () => {
  const { link } = setup(() => ({ res: json(200, {}) }));
  const p = link.upload('/api/stories', {});
  FakeXHR.last.respond(500, 'Internal');
  await assert.rejects(p, (err) => !(err instanceof BoxUnreachable) &&
    err.message === 'The box couldn’t do that (error 500). Try again in a moment.');
  assert.equal(link.state, 'awake');
}));

test('upload, refusal with a message: the box’s message', () => withFakeXHR(async () => {
  const { link } = setup(() => ({ res: json(200, {}) }));
  const p = link.upload('/api/stories', {});
  FakeXHR.last.respond(503, '{"error":"SD card not found"}');
  await assert.rejects(p, { message: 'SD card not found', status: 503 });
}));

test('upload interrupted (abort): clear rejection, never an endless wait', () => withFakeXHR(async () => {
  const { link } = setup(() => ({ res: json(200, {}) }));
  const t = track(link.upload('/api/stories', {}));
  FakeXHR.last.onabort();
  await flush();
  assert.equal(t.settled, true);
  assert.ok(t.error instanceof Error);
  assert.ok(!(t.error instanceof BoxUnreachable));
  assert.equal(t.error.message, UPLOAD_ABORTED);
  assert.equal(link.state, 'connecting');  // nothing learned about the box
}));

test('upload, timeout passed: BoxUnreachable, state asleep', () => withFakeXHR(async () => {
  const { link } = setup(() => ({ res: json(200, {}) }));
  const t = track(link.upload('/api/stories', {}));
  FakeXHR.last.ontimeout();
  await flush();
  assert.equal(t.settled, true);
  assert.ok(t.error instanceof BoxUnreachable);
  assert.equal(link.state, 'asleep');
}));

// The box serves one request at a time: a request made during an upload would wait behind it on
// the box, and a long upload would push it past its timeout (a false "box asleep").
test('request made during an upload: leaves after it, no timeout and no false sleep', () => withFakeXHR(async () => {
  const { link, clock, fetchFn } = setup(() => ({ res: json(200, { ok: 1 }) }));
  const up = link.upload('/api/stories', {});
  const xhr = FakeXHR.last;
  const t = track(link.request('/api/order', { method: 'PUT' }));
  for (let i = 1; i <= 6; i++) {  // a one-minute upload (more than the 20 s timeout), making progress
    await clock.advance(10000);
    xhr.progress(i, 6);
  }
  assert.equal(fetchFn.calls.length, 0);
  assert.equal(t.settled, false);
  assert.notEqual(link.state, 'asleep');
  xhr.respond(200, '{"id":"0a1b2c3d"}');
  await up;
  await flush();
  assert.equal(fetchFn.calls.length, 1);
  assert.equal(fetchFn.calls[0].path, '/api/order');
  await t.done;
  assert.deepEqual(t.value, { ok: 1 });
  assert.equal(link.state, 'awake');
}));

test('request made during an upload that fails: it still leaves afterwards', () => withFakeXHR(async () => {
  const { link, fetchFn } = setup(() => ({ res: json(200, { ok: 1 }) }));
  const up = link.upload('/api/stories', {});
  const xhr = FakeXHR.last;
  const t = track(link.request('/api/info'));
  xhr.respond(507, '');
  await assert.rejects(up, { message: 'Card full' });
  await t.done;
  assert.equal(fetchFn.calls.length, 1);
  assert.deepEqual(t.value, { ok: 1 });
}));

test('two uploads: the request waits for both to end', () => withFakeXHR(async () => {
  const { link, fetchFn } = setup(() => ({ res: json(200, {}) }));
  const a = link.upload('/api/stories', {});
  const xa = FakeXHR.last;
  const b = link.upload('/api/stories/0a1b2c3d/announcement', {});
  const t = track(link.request('/api/info'));
  xa.respond(200, '{}');
  await a;
  await flush();
  const xb = FakeXHR.last;  // the second leaves when the first is done
  assert.notEqual(xb, xa);
  assert.equal(fetchFn.calls.length, 0);
  xb.onabort();  // stopped by the browser
  await assert.rejects(b, { message: UPLOAD_ABORTED });
  await t.done;
  assert.equal(fetchFn.calls.length, 1);
}));

// The box serves one request at a time: a second upload started at the same time ("Make
// announcement" or "Update the box" while stories are being added) would wait behind the first,
// without progress; the watchdog would think it stalled. So it leaves when the first is done.
test('two uploads: the second waits its turn, no watchdog before it starts', () => withFakeXHR(async () => {
  const { link, clock } = setup(() => ({ res: json(200, {}) }));
  const starts = [];
  const a = track(link.upload('/api/stories', {}, null, () => starts.push('a')));
  const xa = FakeXHR.last;
  const b = track(link.upload('/api/stories/0a1b2c3d/announcement', {}, null, () => starts.push('b')));
  assert.equal(FakeXHR.last, xa);  // the second has not left
  assert.deepEqual(starts, ['a']);
  for (let i = 1; i <= 12; i++) {  // the first makes progress for two minutes
    await clock.advance(10000);
    xa.progress(i, 12);
  }
  assert.equal(b.settled, false);
  assert.equal(FakeXHR.last, xa);
  xa.respond(200, '{}');
  await a.done;
  await flush();
  const xb = FakeXHR.last;
  assert.notEqual(xb, xa);
  assert.equal(xb.url, '/api/stories/0a1b2c3d/announcement');
  assert.deepEqual(starts, ['a', 'b']);
  await clock.advance(20000);  // its watchdog starts with it
  xb.respond(200, '{"ok":true}');
  await b.done;
  assert.deepEqual(b.value, { ok: true });
  assert.equal(xb.aborted, false);
}));

// ---------- Watchdog: the box turns off or loses WiFi in the middle of an upload ----------
// Without it, the upload (and every request held behind it) would wait for the system to give up
// on the connection, one to several minutes. The box drops a dead connection in 10 to 15 s.
test('upload without progress for 30 s: stopped, box unreachable (not "interrupted")', () => withFakeXHR(async () => {
  const { link, clock } = setup(() => ({ res: json(200, {}) }));
  const t = track(link.upload('/api/stories', {}));
  const xhr = FakeXHR.last;
  xhr.progress(10, 100);
  await clock.advance(29999);
  assert.equal(t.settled, false);
  assert.equal(xhr.aborted, false);
  await clock.advance(1);
  await t.done;
  assert.equal(xhr.aborted, true);
  assert.ok(t.error instanceof BoxUnreachable);
  assert.equal(t.error.message, ASLEEP_BANNER);
  assert.equal(link.state, 'asleep');
  assert.ok(clock.armed().includes(5000));  // retries
}));

test('each progress event restarts the watchdog', () => withFakeXHR(async () => {
  const { link, clock } = setup(() => ({ res: json(200, {}) }));
  const t = track(link.upload('/api/stories', {}));
  const xhr = FakeXHR.last;
  await clock.advance(20000);
  xhr.progress(20, 100);
  await clock.advance(20000);
  xhr.progress(40, 100);
  await clock.advance(29999);  // 69.999 s since the start, 29.999 s without progress
  assert.equal(t.settled, false);
  await clock.advance(1);
  await t.done;
  assert.ok(t.error instanceof BoxUnreachable);
}));

// After 100%, the box files the story and then answers: cutting a slow answer too early would
// send a story that was already added a second time (a duplicate). It gets 60 s.
test('after 100%: a slow response (45 s) is not cut', () => withFakeXHR(async () => {
  const { link, clock } = setup(() => ({ res: json(200, {}) }));
  const t = track(link.upload('/api/stories', {}));
  const xhr = FakeXHR.last;
  xhr.progress(100, 100);
  await clock.advance(45000);
  assert.equal(t.settled, false);
  assert.equal(xhr.aborted, false);
  xhr.respond(200, '{"id":"0a1b2c3d"}');
  await t.done;
  assert.deepEqual(t.value, { id: '0a1b2c3d' });
  assert.equal(link.state, 'awake');
}));

test('after 100%: no response within 60 s, box unreachable', () => withFakeXHR(async () => {
  const { link, clock } = setup(() => ({ res: json(200, {}) }));
  const t = track(link.upload('/api/stories', {}));
  const xhr = FakeXHR.last;
  xhr.progress(100, 100);
  await clock.advance(59999);
  assert.equal(t.settled, false);
  await clock.advance(1);
  await t.done;
  assert.equal(xhr.aborted, true);
  assert.ok(t.error instanceof BoxUnreachable);
  assert.equal(link.state, 'asleep');
}));

test('requests held behind a stalled upload: they leave when the watchdog stops it', () => withFakeXHR(async () => {
  const { link, clock, fetchFn } = setup(() => ({ fail: true }));  // the box turned off
  const up = track(link.upload('/api/stories', {}));
  const order = track(link.request('/api/order', { method: 'PUT' }));
  await clock.advance(29000);
  assert.equal(fetchFn.calls.length, 0);
  assert.equal(order.settled, false);
  await clock.advance(1000);
  await up.done;
  await order.done;
  assert.ok(up.error instanceof BoxUnreachable);
  assert.equal(fetchFn.calls[0].path, '/api/order');
  assert.ok(order.error instanceof BoxUnreachable);  // no endless wait
}));

// ---------- Screen turned off during an upload (locked iPhone, sleeping Mac) ----------
// iOS suspends the page and the upload dies: it is not the box that sleeps. A check decides.
test('page hidden during the upload, box answering: ScreenOff, no banner and no sleep', () => withFakeXHR(async () => {
  let hiddenAt = null;
  const { link, clock, states, fetchFn } = setup(() => ({ res: json(200, { version: '1.1.0' }) }),
    { hiddenSince: (t) => hiddenAt !== null && hiddenAt >= t });
  await clock.advance(1000);
  const t = track(link.upload('/api/stories', {}));
  const xhr = FakeXHR.last;
  const held = track(link.request('/api/order', { method: 'PUT' }));
  await clock.advance(3000);
  hiddenAt = clock.now();  // screen off
  await clock.advance(2000);
  xhr.onerror();           // on unlock: the upload is dead
  await t.done;
  assert.ok(t.error instanceof ScreenOff);
  assert.ok(!(t.error instanceof BoxUnreachable));
  assert.equal(t.error.message, SCREEN_OFF);
  assert.ok(!states.includes('asleep'));
  assert.equal(link.state, 'awake');
  await held.done;
  // The check goes first, then the held request.
  assert.deepEqual(fetchFn.calls.map((c) => c.path), ['/api/info', '/api/order']);
}));

test('page hidden during the upload, box really unreachable: asleep and banner', () => withFakeXHR(async () => {
  const { link, clock } = setup(() => ({ fail: true }), { hiddenSince: () => true });
  const t = track(link.upload('/api/stories', {}));
  FakeXHR.last.onerror();
  await t.done;
  assert.ok(t.error instanceof BoxUnreachable);
  assert.equal(link.state, 'asleep');
  assert.ok(clock.armed().includes(5000));
}));

test('page hidden during a stalled upload: the watchdog also checks before saying "asleep"', () => withFakeXHR(async () => {
  const { link, clock, states } = setup(() => ({ res: json(200, {}) }), { hiddenSince: () => true });
  const t = track(link.upload('/api/stories', {}));
  await clock.advance(30000);
  await t.done;
  assert.equal(FakeXHR.last.aborted, true);
  assert.ok(t.error instanceof ScreenOff);
  assert.ok(!states.includes('asleep'));
}));

test('page never hidden: network failure = asleep, without a check', () => withFakeXHR(async () => {
  const { link, fetchFn } = setup(() => ({ res: json(200, {}) }), { hiddenSince: () => false });
  const t = track(link.upload('/api/stories', {}));
  FakeXHR.last.onerror();
  await t.done;
  assert.ok(t.error instanceof BoxUnreachable);
  assert.equal(link.state, 'asleep');
  assert.equal(fetchFn.calls.length, 0);
}));

test('update upload (reboot mode): page hidden or not, no check', () => withFakeXHR(async () => {
  const { link, fetchFn, states } = setup(() => ({ res: json(200, {}) }), { hiddenSince: () => true });
  const t = track(link.upload('/api/update', {}, null, () => link.beginReboot()));
  FakeXHR.last.onerror();
  await t.done;
  assert.ok(t.error instanceof BoxUnreachable);
  assert.equal(fetchFn.calls.length, 0);
  assert.ok(!states.includes('asleep'));  // silence expected
}));

// ---------- Reboot after an update ----------
test('during the reboot, requests and uploads wait for its end, then leave', () => withFakeXHR(async () => {
  const { link, fetchFn, states } = setup(() => ({ res: json(200, []) }));
  const up = track(link.upload('/api/update', {}, null, () => link.beginReboot()));
  const xu = FakeXHR.last;
  xu.respond(200, '{"ok":true}');
  await up.done;
  const asked = track(link.request('/api/stories'));
  const story = track(link.upload('/api/stories', {}));
  await flush();
  assert.equal(FakeXHR.last, xu);  // the story upload waits
  assert.equal(fetchFn.calls.length, 0);
  link.endReboot(true);
  await flush();
  const xs = FakeXHR.last;
  assert.notEqual(xs, xu);
  assert.equal(fetchFn.calls.length, 0);  // the request waits for the upload to end
  xs.respond(200, '{"id":"0a1b2c3d"}');
  await story.done;
  await asked.done;
  assert.deepEqual(story.value, { id: '0a1b2c3d' });
  assert.deepEqual(asked.value, []);
  assert.ok(!states.includes('asleep'));
}));

test('upload refused by the browser at the start: rejected, and requests do not stay stuck', () => withFakeXHR(async () => {
  const { link, fetchFn } = setup(() => ({ res: json(200, {}) }));
  const send = FakeXHR.prototype.send;
  FakeXHR.prototype.send = () => { throw new Error('InvalidStateError'); };
  try {
    await assert.rejects(link.upload('/api/stories', {}), { message: 'InvalidStateError' });
  } finally {
    FakeXHR.prototype.send = send;
  }
  await link.request('/api/info');
  assert.equal(fetchFn.calls.length, 1);
}));

test('response cut while being read: the box is unreachable, not an empty list', async () => {
  const cut = { ok: true, status: 200, json: async () => { throw new TypeError('Load failed'); } };
  const { link } = setup(() => ({ res: cut }));
  await assert.rejects(link.request('/api/stories'), BoxUnreachable);
  assert.equal(link.state, 'asleep');
});

test('truncated response (incomplete JSON): unreachable too', async () => {
  const { link } = setup(() => ({ res: { ok: true, status: 200, json: async () => { throw new SyntaxError('end'); } } }));
  await assert.rejects(link.request('/api/stories'), BoxUnreachable);
});

test('body that never arrives: the timeout is still running', async () => {
  const { link, clock } = setup((path, options) => ({
    res: { ok: true, status: 200, json: () => new Promise((_, reject) => {
      options.signal.addEventListener('abort', () => reject(new Error('aborted')));
    }) },
  }));
  const outcome = assert.rejects(link.request('/api/stories'), BoxUnreachable);
  await flush();  // the headers are there, the body is taking its time
  await clock.advance(20000);
  await outcome;
});
