import { test } from 'node:test';
import assert from 'node:assert/strict';
import { runEach, bulkSummary, bulkDeleteQuestion, placeGroup, voiceTargets } from '../lib/bulk.js';

const S = (id, hasAnnouncement = false) => ({ id, title: 'T' + id, hasAnnouncement });

test('runEach: one by one, in order', async () => {
  const log = [];
  let running = 0;
  const r = await runEach([S(1), S(2), S(3)], async (s) => {
    assert.equal(++running, 1);
    await new Promise((ok) => setTimeout(ok, 1));
    running--;
    log.push(s.id);
  }, { onStep: (i) => log.push('i' + i) });
  assert.deepEqual(log, ['i0', 1, 'i1', 2, 'i2', 3]);
  assert.equal(r.done.length, 3);
  assert.equal(r.failed, null);
});

test('runEach: stops at the first error, without touching the next ones', async () => {
  const seen = [];
  const r = await runEach([S(1), S(2), S(3)], async (s) => {
    seen.push(s.id);
    if (s.id === 2) throw new Error('refused');
  });
  assert.deepEqual(seen, [1, 2]);
  assert.deepEqual(r.done.map((s) => s.id), [1]);
  assert.equal(r.failed.id, 2);
  assert.equal(r.error.message, 'refused');
});

test('runEach: "Stop" lets the current one finish', async () => {
  let stop = false;
  const r = await runEach([S(1), S(2), S(3)], async () => { stop = true; }, { stopped: () => stop });
  assert.deepEqual(r.done.map((s) => s.id), [1]);
  assert.equal(r.failed, null);
});

test('bulkSummary: success, stop, failure', () => {
  const ok = (n) => ({ done: Array.from({ length: n }, (_, i) => S(i)), failed: null, error: null });
  assert.equal(bulkSummary('delete', ok(1), 1), '1 story deleted.');
  assert.equal(bulkSummary('delete', ok(3), 3), '3 stories deleted.');
  assert.equal(bulkSummary('voice', ok(1), 1), '1 announcement made.');
  assert.equal(bulkSummary('voice', ok(2), 2), '2 announcements made.');
  assert.equal(bulkSummary('delete', ok(1), 5), 'Stopped: 1 story deleted out of 5.');
  assert.equal(bulkSummary('voice', ok(0), 5), 'Stopped: nothing changed.');
  const ko = { done: [S(1)], failed: S(2), error: new Error('Reason.') };
  assert.equal(bulkSummary('delete', ko, 3), '1 story deleted. “T2”: Reason.');
  assert.equal(bulkSummary('delete', { ...ko, done: [] }, 3), '“T2”: Reason.');
});

test('bulkDeleteQuestion: the title for one, the count for several', () => {
  assert.match(bulkDeleteQuestion([S(1)]), /T1/);
  assert.equal(bulkDeleteQuestion([S(1), S(2)]), 'Delete these 2 stories from the box?');
});

test('placeGroup: to the start or the end, order kept, always the same stories', () => {
  const list = [S(1), S(2), S(3), S(4)];
  const ids = new Set([2, 4]);
  assert.deepEqual(placeGroup(list, ids, true).map((s) => s.id), [2, 4, 1, 3]);
  assert.deepEqual(placeGroup(list, ids, false).map((s) => s.id), [1, 3, 2, 4]);
});

test('voiceTargets: those without an announcement, else all (a recording is not overwritten for nothing)', () => {
  assert.deepEqual(voiceTargets([S(1, true), S(2)]).map((s) => s.id), [2]);
  assert.deepEqual(voiceTargets([S(1, true), S(2, true)]).map((s) => s.id), [1, 2]);
});
