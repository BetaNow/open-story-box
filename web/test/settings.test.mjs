import test from 'node:test';
import assert from 'node:assert/strict';
import {
  MODELS, NAME_MAX_BYTES, NAME_TOO_LONG, nameTooLong, supportedSettings, settingSavedMessage,
} from '../lib/settings.js';

test('box models: the four values the box knows, in order', () => {
  assert.deepEqual(MODELS.map((m) => m.value), ['classic', 'rugby', 'football', 'space']);
  assert.deepEqual(MODELS.map((m) => m.label), ['Classic', 'Rugby', 'Football (soccer)', 'Space']);
});

test('name: at most 40 bytes in UTF-8, outer spaces not counted', () => {
  assert.equal(NAME_MAX_BYTES, 40);
  assert.equal(nameTooLong('a'.repeat(40)), false);
  assert.equal(nameTooLong('a'.repeat(41)), true);
  assert.equal(nameTooLong('é'.repeat(20)), false);  // check-release: allow
  assert.equal(nameTooLong('é'.repeat(21)), true);  // check-release: allow
  assert.equal(nameTooLong('  ' + 'a'.repeat(40) + ' '), false);
  assert.equal(NAME_TOO_LONG, 'Name too long.');
});

test('supportedSettings: a box that sends the new keys', () => {
  const all = { volumeMaxPct: 60, volumeReversed: false, model: 'classic', name: '' };
  assert.deepEqual(supportedSettings(all), ['model', 'name', 'volumeReversed']);
});

test('supportedSettings: an older box, or wrong types -> the settings stay hidden', () => {
  assert.deepEqual(supportedSettings({ volumeMaxPct: 60 }), []);
  assert.deepEqual(supportedSettings(null), []);
  assert.deepEqual(supportedSettings({ model: 'unicorn', name: 3, volumeReversed: 'no' }), []);
  assert.deepEqual(supportedSettings({ name: 'Sam' }), ['name']);
});

test('settingSavedMessage: one short confirmation per setting', () => {
  assert.equal(settingSavedMessage('model', 'football'), 'Box model: Football (soccer).');
  assert.equal(settingSavedMessage('name', 'Sam'), 'Name saved.');
  assert.equal(settingSavedMessage('name', ''), 'Name removed.');
  assert.equal(settingSavedMessage('volumeReversed', true), 'Volume knob reversed.');
  assert.equal(settingSavedMessage('volumeReversed', false), 'Volume knob back to normal.');
});
