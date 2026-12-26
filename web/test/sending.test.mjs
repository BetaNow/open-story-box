import { test } from 'node:test';
import assert from 'node:assert/strict';
import { batchRatio, remainingSeconds, remainingLabel, alreadySent, deliver, storyBody } from '../lib/sending.js';

test('batchRatio: in bytes, not in number of stories', () => {
  assert.equal(batchRatio([100, 300], 0, 0), 0);
  assert.equal(batchRatio([100, 300], 0, 0.5), 0.125);
  assert.equal(batchRatio([100, 300], 1, 0.5), 0.625);
  assert.equal(batchRatio([100, 300], 2, 0), 1);
  assert.equal(batchRatio([], 0, 0), 0);
});

test('remainingSeconds: nothing too early, then at the pace held', () => {
  assert.equal(remainingSeconds(5, 0.5), null);
  assert.equal(remainingSeconds(100, 0.001), null);
  assert.equal(remainingSeconds(60, 0.25), 180);
  assert.equal(remainingSeconds(60, 1), 0);
});

test('remainingLabel: minutes, then hours by five minutes', () => {
  assert.equal(remainingLabel(null), '');
  assert.equal(remainingLabel(20), 'less than a minute left');
  assert.equal(remainingLabel(120), 'about 2 min left');
  assert.equal(remainingLabel(200), 'about 4 min left');
  assert.equal(remainingLabel(59 * 60), 'about 59 min left');
  assert.equal(remainingLabel(3600), 'about 1 h left');
  assert.equal(remainingLabel(4000), 'about 1 h 10 min left');
  assert.equal(remainingLabel(3601), 'about 1 h 5 min left');
});

test('alreadySent: an unknown story of the same size, never an old one', () => {
  const list = [{ id: 'a', audioBytes: 10 }, { id: 'b', audioBytes: 20 }];
  assert.equal(alreadySent(list, new Set(['a']), 20).id, 'b');
  assert.equal(alreadySent(list, new Set(['a', 'b']), 20), null);  // the same file sent twice on purpose
  assert.equal(alreadySent(list, new Set(), 30), null);
});

class Cut extends Error {}

// Simulated box: `plan` says what happens on each send ('ok', 'cut', 'lost': kept but the
// answer is lost, 'full': refused).
function fakeBox(plan, stories = [{ id: 'old', audioBytes: 10 }]) {
  const box = { stories, sends: 0, pauses: 0 };
  box.args = {
    size: 10, known: { ids: null, mine: new Set() }, trace: { before: null }, isCut: (e) => e instanceof Cut,
    list: async () => box.stories.slice(),
    pause: async () => { box.pauses++; },
    send: async () => {
      const what = plan[box.sends++] || 'ok';
      if (what === 'full') throw new Error('Card full');
      const id = 'n' + box.sends;
      if (what !== 'cut') box.stories.push({ id, audioBytes: 10 });
      if (what !== 'ok') throw new Cut();
      return { id };
    },
  };
  return box;
}

test('deliver: no cut, a single send', async () => {
  const box = fakeBox(['ok']);
  assert.equal(await deliver(box.args), 'n1');
  assert.deepEqual([box.sends, box.pauses, box.stories.length], [1, 0, 2]);
});

test('deliver: cut, it is sent again after the pause', async () => {
  const box = fakeBox(['cut', 'cut', 'ok']);
  assert.equal(await deliver(box.args), 'n3');
  assert.deepEqual([box.sends, box.pauses, box.stories.length], [3, 2, 2]);
});

test('deliver: kept by the box but the answer lost, no duplicate', async () => {
  const box = fakeBox(['lost']);
  assert.equal(await deliver(box.args), 'n1');
  assert.deepEqual([box.sends, box.pauses, box.stories.length], [1, 1, 2]);
});

test('deliver: same file twice in the batch, the second one is really sent', async () => {
  const box = fakeBox(['ok', 'cut', 'ok']);
  await deliver(box.args);
  await deliver({ ...box.args, trace: { before: null } });
  assert.equal(box.stories.length, 3);
});

test('deliver: cut before even the first list', async () => {
  const box = fakeBox(['ok']);
  const list = box.args.list;
  let first = true;
  box.args.list = async () => { if (first) { first = false; throw new Cut(); } return list(); };
  assert.equal(await deliver(box.args), 'n1');
  assert.deepEqual([box.sends, box.pauses], [1, 1]);
});

test('deliver: a refusal from the box is not a cut', async () => {
  const box = fakeBox(['full']);
  await assert.rejects(deliver(box.args), /Card full/);
  assert.equal(box.pauses, 0);
});

test('deliver: "Stop" during the pause, or endless cuts', async () => {
  const stopped = fakeBox(['cut']);
  stopped.args.pause = async () => { throw new Error('stopped'); };
  await assert.rejects(deliver(stopped.args), /stopped/);
  const cut = fakeBox(Array(20).fill('cut'));
  await assert.rejects(deliver(cut.args), Cut);
  assert.equal(cut.sends, 6);
});

test('deliver: kept by the box, "Stop", then sent again in another batch: no duplicate', async () => {
  const box = fakeBox(['lost', 'ok']);
  const resume = box.args.pause;
  box.args.pause = async () => { throw new Error('stopped'); };
  await assert.rejects(deliver(box.args), /stopped/);
  box.args.pause = resume;
  const known = { ids: null, mine: box.args.known.mine };
  // Another story of the same size is sent first: it is not taken for the first one.
  await deliver({ ...box.args, known, trace: { before: null } });
  assert.equal(await deliver({ ...box.args, known }), 'n1');
  assert.deepEqual([box.sends, box.stories.length], [2, 3]);
});

test('storyBody: one JSON line, then the files end to end', async () => {
  const body = storyBody({
    title: 'The “wolf”\n🐺', audio: new Blob(['AAAA']), announcement: new Blob(['BB']), cover: Uint8Array.from([1, 2, 10]),
  });
  assert.equal(body.type, 'application/octet-stream');
  const bytes = Buffer.from(await body.arrayBuffer());
  const cut = bytes.indexOf(10);
  assert.deepEqual(JSON.parse(bytes.subarray(0, cut).toString('utf8')),
    { title: 'The “wolf”\n🐺', audio: 4, announcement: 2, cover: 3 });
  assert.deepEqual([...bytes.subarray(cut + 1)], [65, 65, 65, 65, 66, 66, 1, 2, 10]);
});

test('storyBody: without announcement or cover', async () => {
  const text = await storyBody({ title: 'x', audio: new Blob(['A']) }).text();
  assert.equal(text, '{"title":"x","audio":1,"announcement":0,"cover":0}\nA');
});
