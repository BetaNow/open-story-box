import { test } from 'node:test';
import assert from 'node:assert/strict';
import { wavFromPcm, announcementFromPcm, isComputer, ttsAvailable, VOICE_ENABLED } from '../lib/tts.js';

// The voice is made on the computer, not on the phone.
test('computer or phone', () => {
  const mac = 'Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.2 Safari/605.1.15';
  const chrome = 'Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36';
  const iphone = 'Mozilla/5.0 (iPhone; CPU iPhone OS 18_2 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.2 Mobile/15E148 Safari/604.1';
  const android = 'Mozilla/5.0 (Linux; Android 14; Pixel 8) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Mobile Safari/537.36';
  assert.equal(isComputer(mac, 0), true);
  assert.equal(isComputer(chrome, 0), true);
  assert.equal(isComputer(iphone, 5), false);
  assert.equal(isComputer(android, 5), false);
  assert.equal(isComputer(mac, 5), false);  // iPad in desktop mode
});

const tag = (b, i) => String.fromCharCode(b[i], b[i + 1], b[i + 2], b[i + 3]);

test('16-bit mono WAV at 22,050 Hz', () => {
  const b = wavFromPcm(new Float32Array([0, 1, -1]), 22050);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  assert.equal(b.length, 50);
  assert.equal(tag(b, 0), 'RIFF');
  assert.equal(tag(b, 8), 'WAVE');
  assert.equal(v.getUint16(22, true), 1);       // mono
  assert.equal(v.getUint32(24, true), 22050);
  assert.equal(v.getUint16(34, true), 16);
  assert.equal(v.getUint32(40, true), 6);       // 3 samples
  assert.deepEqual([v.getInt16(44, true), v.getInt16(46, true), v.getInt16(48, true)], [0, 32767, -32768]);
});

test('resampling from 44,100 Hz', () => {
  const b = wavFromPcm(new Float32Array([1, -1, 1, -1]), 44100);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  assert.equal(v.getUint32(24, true), 22050);
  assert.equal(v.getUint32(40, true), 4);       // 2 samples
  assert.equal(b.length, 48);
});

test('out-of-range values are clipped', () => {
  const b = wavFromPcm(new Float32Array([2, -3]), 22050);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  assert.deepEqual([v.getInt16(44, true), v.getInt16(46, true)], [32767, -32768]);
});

// ---------- 24 kHz voice (Pocket TTS) brought to the box's rate ----------
const samplesOf = (b) => {
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  const out = new Float32Array((b.length - 44) / 2);
  for (let i = 0; i < out.length; i++) out[i] = v.getInt16(44 + i * 2, true) / 32768;
  return out;
};
const rms = (x, from = 0, to = x.length) => {
  let s = 0;
  for (let i = from; i < to; i++) s += x[i] * x[i];
  return Math.sqrt(s / (to - from));
};
const sine = (freq, rate, n, amp = 0.5) => Float32Array.from({ length: n }, (_, i) => amp * Math.sin(2 * Math.PI * freq * i / rate));

test('24 kHz voice brought to 22,050 Hz', () => {
  assert.equal(wavFromPcm(new Float32Array(24000), 24000).length, 44 + 22050 * 2);
});

test('a constant sound keeps its level going from 24 kHz to 22,050 Hz', () => {
  const out = samplesOf(wavFromPcm(new Float32Array(24000).fill(0.5), 24000));
  // Away from the edges (the filter sees silence before the first sample and after the last).
  for (let i = 100; i < out.length - 100; i++) assert.ok(Math.abs(out[i] - 0.5) < 0.005, `sample ${i}: ${out[i]}`);
});

// Above 0.45 × 22,050 Hz the sound is cut before downsampling: without a filter, anything over
// 11,025 Hz folds back as a lower whistle and makes the "s" sounds harsh.
for (const freq of [11000, 11500]) {
  test(`${freq} Hz at 24 kHz strongly attenuated`, () => {
    const input = sine(freq, 24000, 24000);
    const out = samplesOf(wavFromPcm(input, 24000));
    assert.ok(rms(out, 100, out.length - 100) < 0.2 * rms(input), `RMS ${rms(out, 100, out.length - 100)} for ${rms(input)}`);
  });
}

test('a sound already at 22,050 Hz passes without a filter', () => {
  const input = Float32Array.from({ length: 200 }, (_, i) => (i % 2 ? -0.5 : 0.5));  // the highest pitch possible
  const b = wavFromPcm(input, 22050);
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  assert.equal(b.length, 44 + 200 * 2);
  for (let i = 0; i < 200; i++) assert.equal(v.getInt16(44 + i * 2, true), i % 2 ? -16384 : 16384);
});

// Announcement = 0.1 s of silence (Estelle's soft first consonant, the box's amplifier starting up)
// then the voice at 22,050 Hz: 2,205 zeros (0.1 × 22,050, rounded) + ⌊n × 22,050 / rate⌋.
test('announcement: 0.1 s of silence, then the voice', () => {
  for (const [n, rate] of [[24000, 24000], [1000, 24000], [777, 22050], [4410, 44100]]) {
    const b = announcementFromPcm(new Float32Array(n).fill(0.5), rate);
    assert.equal(b.length, 44 + (Math.round(0.1 * 22050) + Math.floor(n * 22050 / rate)) * 2, `${n} at ${rate} Hz`);
    const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
    assert.equal(v.getUint32(24, true), 22050);
    assert.equal(v.getUint32(40, true), b.length - 44);
  }
  const out = samplesOf(announcementFromPcm(new Float32Array(24000).fill(0.5), 24000));
  for (let i = 0; i < 2205; i++) assert.equal(out[i], 0, `sample ${i}`);
  assert.ok(Math.abs(out[2205 + 1000] - 0.5) < 0.005);  // the voice follows, at its level
});

// The built-in voice only speaks French for now: it is switched off, on computers too.
test('built-in voice: offered on a computer that can run it', async () => {
  assert.equal(VOICE_ENABLED, true);
  assert.equal(await ttsAvailable(), true);  // Node: not a phone, and has WebAssembly
});
