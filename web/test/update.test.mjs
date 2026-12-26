import test from 'node:test';
import assert from 'node:assert/strict';
import { createBoxLink, BoxUnreachable } from '../lib/box.js';
import { runUpdate, REBOOT_SILENT } from '../lib/update.js';
import { UPLOAD_ABORTED } from '../lib/labels.js';

const flush = async () => { for (let i = 0; i < 10; i++) await Promise.resolve(); };

class FakeXHR {
  constructor() { this.upload = {}; this.status = 0; this.responseText = ''; this.aborted = false; FakeXHR.last = this; }
  open(method, url) { this.url = url; }
  send() {}
  respond(status, text) { this.status = status; this.responseText = text; this.onload(); }
  progress(loaded, total) { this.upload.onprogress({ lengthComputable: true, loaded, total }); }
  abort() { this.aborted = true; if (this.onabort) this.onabort(); }
}

// Real link, fake box: off for the link (fetch refused) as long as env.up is false.
// Clock that only moves through sleep(); fire(ms) triggers the timers of that duration.
function setup() {
  let t = 0;
  const timers = new Map();
  let nextId = 1;
  const states = [];
  const wakes = [];
  const calls = [];
  const env = { up: false };
  const link = createBoxLink({
    fetchFn: (path) => {
      calls.push(path);
      return env.up
        ? Promise.resolve({ ok: true, status: 200, json: async () => ({ version: '1.1.0' }) })
        : Promise.reject(new Error('network'));
    },
    now: () => t,
    setTimer: (fn, ms) => { const id = nextId++; timers.set(id, { fn, ms }); return id; },
    clearTimer: (id) => timers.delete(id),
    onState: (s) => states.push(s),
    onWake: () => wakes.push(t),
  });
  const sleep = async (ms) => { t += ms; await flush(); };
  const fire = async (ms) => {
    for (const [id, x] of [...timers]) if (x.ms === ms) { timers.delete(id); x.fn(); }
    await flush();
  };
  return Object.assign(env, {
    link, states, wakes, calls, now: () => t, sleep, fire,
    retryArmed: () => [...timers.values()].some((x) => x.ms === 5000),
  });
}

async function withFakeXHR(fn) {
  const saved = globalThis.XMLHttpRequest;
  globalThis.XMLHttpRequest = FakeXHR;
  try { await fn(); } finally {
    if (saved === undefined) delete globalThis.XMLHttpRequest; else globalThis.XMLHttpRequest = saved;
  }
}

// Promise whose outcome can be read without awaiting it.
function track(promise) {
  const t = { settled: false, value: undefined, error: undefined };
  t.done = promise.then((v) => { t.settled = true; t.value = v; }, (e) => { t.settled = true; t.error = e; });
  return t;
}

const back = (version) => ({ version });
const base = (env, fetchInfo, extra = {}) => ({
  link: env.link, form: {}, before: '1.0.0', fetchInfo, sleep: env.sleep, now: env.now, ...extra,
});

test('upload cut after 100%: no banner, no wake-up, version message', () => withFakeXHR(async () => {
  const env = setup();
  let polls = 0;
  const run = runUpdate(base(env, async () => (++polls < 3 ? null : back('1.1.0'))));
  await flush();
  FakeXHR.last.progress(100, 100);
  FakeXHR.last.onerror();
  const result = await run;
  assert.equal(result.ok, true);
  assert.equal(result.message, 'The box restarted (version 1.1.0, was 1.0.0).');
  assert.ok(!env.states.includes('asleep'));
  assert.equal(env.link.state, 'awake');
  assert.deepEqual(env.wakes, []);
  assert.equal(env.retryArmed(), false);
}));

// During the reboot, the check made when the tab comes back waits for its end: it neither
// shows the banner nor says "awake again".
test('tab back to the front while waiting: the check waits for the reboot to end', () => withFakeXHR(async () => {
  const env = setup();
  let polls = 0;
  let check = null;
  const run = runUpdate(base(env, async () => {
    if (polls === 1) check = track(env.link.check());  // visibilitychange
    if (++polls < 3) return null;
    env.up = true;
    return back('1.1.0');
  }));
  await flush();
  FakeXHR.last.respond(200, '{"ok":true,"message":"Update complete."}');
  const result = await run;
  assert.equal(result.ok, true);
  assert.match(result.message, /version 1\.1\.0/);
  await check.done;
  assert.equal(check.value, true);
  assert.deepEqual(env.calls, ['/api/info']);  // sent after the reboot
  assert.ok(!env.states.includes('asleep'));
  assert.deepEqual(env.wakes, []);
  assert.equal(env.retryArmed(), false);
}));

test('the box never comes back: clear message, the box counts as asleep (banner, retries)', () => withFakeXHR(async () => {
  const env = setup();
  const run = runUpdate(base(env, async () => null, { waitMs: 10000 }));
  await flush();
  FakeXHR.last.respond(200, '{}');
  const result = await run;
  assert.deepEqual(result, { ok: false, message: REBOOT_SILENT });
  assert.equal(env.link.state, 'asleep');
  assert.equal(env.retryArmed(), true);
}));

test('upload cut before the end: failure passed on, the box counts as asleep', () => withFakeXHR(async () => {
  const env = setup();
  const run = runUpdate(base(env, async () => null));
  await flush();
  FakeXHR.last.progress(40, 100);
  FakeXHR.last.onerror();
  await assert.rejects(run, BoxUnreachable);
  assert.equal(env.link.state, 'asleep');
}));

test('file refused by the box: its message, awake, silence is an alert again', () => withFakeXHR(async () => {
  const env = setup();
  const run = runUpdate(base(env, async () => null));
  await flush();
  FakeXHR.last.respond(400, '{"error":"Invalid file"}');
  await assert.rejects(run, /Invalid file/);
  assert.equal(env.link.state, 'awake');
  assert.equal(await env.link.check(), false);
  assert.equal(env.link.state, 'asleep');
}));

// ---------- Upload watchdog ----------
test('update upload stalled before the end: watchdog, the box counts as asleep (not "awake")', () => withFakeXHR(async () => {
  const env = setup();
  const run = runUpdate(base(env, async () => back('1.1.0')));
  await flush();
  FakeXHR.last.progress(40, 100);
  await env.fire(30000);
  await assert.rejects(run, BoxUnreachable);
  assert.equal(FakeXHR.last.aborted, true);
  assert.equal(env.link.state, 'asleep');
  assert.ok(!env.states.includes('awake'));
  assert.equal(env.retryArmed(), true);
}));

test('update upload with no response after 100%: watchdog, then wait for the box to return', () => withFakeXHR(async () => {
  const env = setup();
  const run = runUpdate(base(env, async () => back('1.1.0')));
  await flush();
  FakeXHR.last.progress(100, 100);
  await env.fire(60000);
  const result = await run;
  assert.equal(result.ok, true);
  assert.equal(env.link.state, 'awake');
  assert.ok(!env.states.includes('asleep'));
}));

// ---------- End of reboot mode ----------
test('update stopped by the browser: nothing learned, the previous state stays (not "awake")', () => withFakeXHR(async () => {
  const env = setup();
  const run = runUpdate(base(env, async () => back('1.1.0')));
  await flush();
  FakeXHR.last.onabort();
  await assert.rejects(run, { message: UPLOAD_ABORTED });
  assert.equal(env.link.state, 'connecting');
  assert.ok(!env.states.includes('awake'));
}));

test('update stopped by the browser, box asleep before: it stays so, retries resumed', () => withFakeXHR(async () => {
  const env = setup();
  assert.equal(await env.link.check(), false);  // asleep, retries
  const run = runUpdate(base(env, async () => back('1.1.0')));
  await flush();
  assert.equal(env.retryArmed(), false);  // reboot: retries suspended
  FakeXHR.last.onabort();
  await assert.rejects(run, { message: UPLOAD_ABORTED });
  assert.equal(env.link.state, 'asleep');
  assert.equal(env.retryArmed(), true);
  assert.deepEqual(env.states, ['asleep']);
}));

test('an error while waiting (onSent) does not leave the link in reboot mode', () => withFakeXHR(async () => {
  const env = setup();
  const run = runUpdate(base(env, async () => back('1.1.0'), { onSent: () => { throw new Error('display'); } }));
  await flush();
  FakeXHR.last.respond(200, '{}');
  await assert.rejects(run, { message: 'display' });
  // Silence is an alert again: the check is not taken as expected.
  assert.equal(await env.link.check(), false);
  assert.equal(env.link.state, 'asleep');
  assert.equal(env.retryArmed(), true);
}));

// ---------- Update while stories are being added ----------
test('update started during a story upload: it waits its turn, the story’s failure is not hidden', () => withFakeXHR(async () => {
  const env = setup();
  const story = track(env.link.upload('/api/stories', {}));
  const xs = FakeXHR.last;
  let started = 0;
  const run = runUpdate(base(env, async () => back('1.1.0'), { onStart: () => started++ }));
  await flush();
  assert.equal(FakeXHR.last, xs);  // the update waits for the story to finish
  assert.equal(started, 0);
  xs.onerror();  // the box turns off while the story is being sent
  await story.done;
  assert.ok(story.error instanceof BoxUnreachable);
  assert.equal(env.link.state, 'asleep');  // banner and retries: not hidden by the update
  const xu = FakeXHR.last;
  assert.notEqual(xu, xs);
  assert.equal(xu.url, '/api/update');
  assert.equal(started, 1);
  xu.onerror();
  await assert.rejects(run, BoxUnreachable);
  assert.equal(env.link.state, 'asleep');
  assert.equal(env.retryArmed(), true);
}));

test('story upload started during the reboot: it leaves once the box is back', () => withFakeXHR(async () => {
  const env = setup();
  let polls = 0;
  let story = null;
  const run = runUpdate(base(env, async () => {
    if (++polls === 1) story = track(env.link.upload('/api/stories', {}));
    if (polls < 3) return null;
    env.up = true;
    return back('1.1.0');
  }));
  await flush();
  const xu = FakeXHR.last;
  xu.respond(200, '{}');
  const result = await run;
  assert.equal(result.ok, true);
  await flush();
  const xs = FakeXHR.last;
  assert.notEqual(xs, xu);
  assert.equal(xs.url, '/api/stories');
  xs.respond(200, '{"id":"0a1b2c3d"}');
  await story.done;
  assert.deepEqual(story.value, { id: '0a1b2c3d' });
  assert.ok(!env.states.includes('asleep'));
}));
