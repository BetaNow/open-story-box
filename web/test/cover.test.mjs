import { test } from 'node:test';
import assert from 'node:assert/strict';
import { rgb565FromRgba, rgbaFromRgb565, textColorFor } from '../lib/cover.js';

test('big-endian RGB565', () => {
  const px = new Uint8ClampedArray(240 * 240 * 4); px.set([255, 0, 0, 255], 0);
  const out = rgb565FromRgba(px);
  assert.equal(out.length, 115200); assert.equal(out[0], 0xF8); assert.equal(out[1], 0x00);
});

test('RGB565: green and blue', () => {
  const px = new Uint8ClampedArray(240 * 240 * 4);
  px.set([0, 255, 0, 255], 4);   // 2nd pixel green -> 0x07E0
  px.set([0, 0, 255, 255], 8);   // 3rd pixel blue -> 0x001F
  const out = rgb565FromRgba(px);
  assert.deepEqual([...out.slice(2, 6)], [0x07, 0xE0, 0x00, 0x1F]);
});

test('round trip for the preview', () => {
  const back = rgbaFromRgb565(Uint8Array.from([0xF8, 0x00, 0x07, 0xE0]));
  assert.deepEqual([...back.slice(0, 8)], [255, 0, 0, 255, 0, 255, 0, 255]);
});

test('textColorFor: black on a light background, white on a dark one', () => {
  assert.equal(textColorFor('#ffff00'), '#000000');
  assert.equal(textColorFor('#00ffff'), '#000000');
  assert.equal(textColorFor('#0000ff'), '#ffffff');
  assert.equal(textColorFor('#ff0000'), '#ffffff');
});

test('textColorFor: at least 3:1 on any chosen color', () => {
  const lum = (hex) => [0, 1, 2].reduce((sum, i) => {
    const v = parseInt(hex.slice(1 + 2 * i, 3 + 2 * i), 16) / 255;
    return sum + [0.2126, 0.7152, 0.0722][i] * (v <= 0.03928 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4);
  }, 0);
  for (let r = 0; r < 256; r += 15) for (let g = 0; g < 256; g += 15) for (let b = 0; b < 256; b += 15) {
    const hex = '#' + [r, g, b].map((v) => v.toString(16).padStart(2, '0')).join('');
    const l = lum(hex);
    const ratio = textColorFor(hex) === '#000000' ? (l + 0.05) / 0.05 : 1.05 / (l + 0.05);
    assert.ok(ratio >= 3, `${hex}: ${ratio}`);
  }
});
