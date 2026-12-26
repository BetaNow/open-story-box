import test from 'node:test';
import assert from 'node:assert/strict';
import { untilEndOfSpeech, NO_END_OF_SPEECH } from '../lib/voice.js';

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
