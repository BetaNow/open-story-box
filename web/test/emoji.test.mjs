import { test } from 'node:test';
import assert from 'node:assert/strict';
import { STORY_EMOJIS, firstGrapheme, lastGrapheme } from '../lib/emoji.js';

test('24 story emojis, no duplicate, each a single grapheme', () => {
  assert.equal(STORY_EMOJIS.length, 24);
  assert.equal(new Set(STORY_EMOJIS).size, 24);
  for (const e of STORY_EMOJIS) assert.equal(firstGrapheme(e), e);
});

test('firstGrapheme: composed emojis kept whole', () => {
  assert.equal(firstGrapheme('🐺wolf'), '🐺');
  assert.equal(firstGrapheme('👨‍👩‍👧'), '👨‍👩‍👧');
  assert.equal(firstGrapheme('🇺🇸'), '🇺🇸');
  assert.equal(firstGrapheme('👍🏽'), '👍🏽');
});

test('firstGrapheme: spaces ignored, nothing if blank', () => {
  assert.equal(firstGrapheme('  C  '), 'C');
  assert.equal(firstGrapheme('   '), '');
  assert.equal(firstGrapheme(''), '');
});

test('lastGrapheme: what was just typed replaces the previous choice', () => {
  assert.equal(lastGrapheme('🐺🦊'), '🦊');
  assert.equal(lastGrapheme('🐺👨‍👩‍👧'), '👨‍👩‍👧');
  assert.equal(lastGrapheme('🐺C '), 'C');
  assert.equal(lastGrapheme('é'), 'é');  // check-release: allow
  assert.equal(lastGrapheme('  '), '');
  assert.equal(lastGrapheme(''), '');
});
