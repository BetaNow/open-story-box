import { test } from 'node:test';
import assert from 'node:assert/strict';
import { titleFromFilename, colorForId, BOX_COLORS, colorIndexForId, isMp3 } from '../lib/names.js';

test('title from a file name', () => {
  assert.equal(titleFromFilename('03 - The fox story.mp3'), 'The fox story');
  assert.equal(titleFromFilename('12_the_three_pigs.MP3'), 'the three pigs');
  assert.equal(titleFromFilename('7. The wolf.mp3'), 'The wolf');
  assert.equal(titleFromFilename("  Goldilocks' chair  .mp3"), "Goldilocks' chair");
});

test('title: accents split apart by the Mac are put back together (like seed_sd.py)', () => {
  assert.equal(titleFromFilename('cafe\u0301.mp3'), 'caf\u00e9');
});

test('same color as the C++ code', () => {
  assert.equal(colorForId('0000002a'), '#00ffff');  // test_text: 0x07FF
  assert.equal(colorForId('a1b2c3d4'), '#0000ff');  // test_text: 0x001F
});

test('the box’s 8 colors, named, in palette order', () => {
  assert.equal(BOX_COLORS.length, 8);
  assert.deepEqual(BOX_COLORS.map((c) => c.name), ['red', 'orange', 'yellow', 'green', 'cyan', 'blue', 'purple', 'magenta']);
  assert.equal(BOX_COLORS[0].hex, '#ff0000');
  assert.equal(BOX_COLORS[4].hex, '#00ffff');
  assert.equal(BOX_COLORS[5].hex, '#0000ff');
});

test('colorForId = the color of the index', () => {
  for (let i = 0; i < 20; i++) {
    const id = (i * 2654435761 >>> 0).toString(16).padStart(8, '0');
    const k = colorIndexForId(id);
    assert.ok(Number.isInteger(k) && k >= 0 && k < 8);
    assert.equal(colorForId(id), BOX_COLORS[k].hex);
  }
});

test('isMp3: extension or type', () => {
  assert.equal(isMp3({ name: 'a.MP3', type: '' }), true);
  assert.equal(isMp3({ name: 'a.m4a', type: 'audio/mp4' }), false);
  assert.equal(isMp3({ name: 'x', type: 'audio/mpeg' }), true);
});
