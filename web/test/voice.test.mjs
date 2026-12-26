import test from 'node:test';
import assert from 'node:assert/strict';
import { untilEndOfSpeech, NO_END_OF_SPEECH, prepareText, readTokenizer, initialState, Unigram } from '../lib/voice.js';

// A generation attempt: { samples, ended } (ended: end of speech found before the frame cap).
function attempts(...ended) {
  const calls = [];
  const attempt = async () => {
    const n = calls.length;
    calls.push(n);
    return { samples: `attempt ${n + 1}`, ended: ended[n] };
  };
  return { attempt, calls };
}

test('untilEndOfSpeech: end of speech the first time -> a single generation', async () => {
  const { attempt, calls } = attempts(true);
  assert.equal(await untilEndOfSpeech(attempt), 'attempt 1');
  assert.equal(calls.length, 1);
});

// Random sampling: a cap reached without end of speech (title followed by babble) has a good
// chance of not happening again.
test('untilEndOfSpeech: cap without end of speech -> a second generation, kept', async () => {
  const { attempt, calls } = attempts(false, true);
  assert.equal(await untilEndOfSpeech(attempt), 'attempt 2');
  assert.equal(calls.length, 2);
});

// Twice without an end: the voice fails (the story is sent without an announcement and "Make
// announcement" tries again) rather than an announcement with babble saved as a success. No loop.
test('untilEndOfSpeech: twice without end of speech -> voice failure, no third attempt', async () => {
  const { attempt, calls } = attempts(false, false, true);
  await assert.rejects(untilEndOfSpeech(attempt), { message: NO_END_OF_SPEECH });
  assert.equal(calls.length, 2);
});

// A tokenizer.model file is a protobuf: field 1 = the pieces { 1: text, 2: score, 3: type }.
function tokenizerFile(pieces) {
  const bytes = [];
  for (const [text, score, type] of pieces) {
    const t = new TextEncoder().encode(text);
    const f = new Uint8Array(new Float32Array([score]).buffer);
    const body = [0x0a, t.length, ...t, 0x15, ...f, ...(type === 1 ? [] : [0x18, type])];
    bytes.push(0x0a, body.length, ...body);
  }
  return new Uint8Array([...bytes, 0x12, 2, 0x18, 1]);  // field 2, the training settings: skipped
}
const PIECES = [['<unk>', 0, 2], ['<0x7E>', 0, 6], ['▁', -3, 1], ['▁the', -1, 1], ['▁t', -2, 1], ['he', -2.5, 1], ['▁pig', -4, 1], ['s', -2, 1]];

test('readTokenizer: pieces, scores, unknown and byte pieces of tokenizer.model', () => {
  const t = readTokenizer(tokenizerFile(PIECES));
  assert.deepEqual(t.vocab.map(([piece]) => piece), PIECES.map(([piece]) => piece));
  assert.equal(t.vocab[5][1], -2.5);
  assert.equal(t.unkId, 0);
  assert.equal(t.byteFallback, true);
});

test('Unigram: the best pieces, and bytes for an unknown character', () => {
  const tok = new Unigram(readTokenizer(tokenizerFile(PIECES)));
  assert.deepEqual(tok.encode('the pigs'), [3, 6, 7]);
  assert.deepEqual(tok.encode('the ~'), [3, 2, 1]);
});

// The voice only knows plain quotes and no parentheses.
test('prepareText: titles as people type them', () => {
  const said = (title) => prepareText(title).text;
  assert.equal(said('the three little pigs'), 'The three little pigs.');
  assert.equal(said('  Dr. Mouse’s   12 boats '), "Dr. Mouse's 12 boats.");
  assert.equal(said('“Who’s there?”'), '"Who\'s there?"');
  assert.equal(said('Cinderella (part 2)'), 'Cinderella, part 2.');
  assert.equal(said('Hansel & Gretel'), 'Hansel and Gretel.');
  assert.equal(said('Story #3'), 'Story number 3.');
  assert.equal(said('01_the_moon'), '01 the moon.');
  assert.equal(said('Once upon a time…'), 'Once upon a time.');
  assert.throws(() => said('   '), /Empty/);
});

test('initialState: one tensor per entry, filled as the model asks', () => {
  const make = (type, data, dims) => ({ type, data, dims });
  const s = initialState(make, [
    { input_name: 'state_0', dtype: 'float32', shape: [1, 2], fill: 'nan' },
    { input_name: 'state_1', dtype: 'float32', shape: [0], fill: 'empty' },
    { input_name: 'state_2', dtype: 'int64', shape: [1], fill: 'zeros' },
    { input_name: 'state_3', dtype: 'bool', shape: [2], fill: 'ones' },
  ]);
  assert.ok(s.state_0.data.every(Number.isNaN) && s.state_0.data.length === 2);
  assert.equal(s.state_1.data.length, 0);
  assert.equal(s.state_2.data[0], 0n);
  assert.deepEqual([...s.state_3.data], [1, 1]);
});
