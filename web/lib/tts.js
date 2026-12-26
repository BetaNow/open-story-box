// Announcements: 16-bit mono WAV files at 22,050 Hz, the format the box plays.
import { speak } from './voice.js';

export const ANNOUNCEMENT_RATE = 22050;

// Low-pass filter (Hamming-windowed sinc, 63 taps, gain 1 for a constant sound) before bringing a
// finer sound (24 kHz voice, 44.1 or 48 kHz recording) down to 22,050 Hz: without it, anything
// over 11,025 Hz folds back as a lower whistle and makes the "s" sounds harsh.
// Cutoff at 0.45 × 22,050 Hz (≈ 9.9 kHz). Chosen in listening tests.
const LOWPASS_TAPS = 63;
const LOWPASS_CUTOFF = 0.45;

function lowpass(samples, rate) {
  const N = LOWPASS_TAPS, M = (N - 1) / 2, fc = LOWPASS_CUTOFF * ANNOUNCEMENT_RATE / rate;
  const h = new Float32Array(N);
  let sum = 0;
  for (let i = 0; i < N; i++) {
    const x = i - M;
    const sinc = x === 0 ? 2 * fc : Math.sin(2 * Math.PI * fc * x) / (Math.PI * x);
    h[i] = sinc * (0.54 - 0.46 * Math.cos((2 * Math.PI * i) / (N - 1)));
    sum += h[i];
  }
  for (let i = 0; i < N; i++) h[i] /= sum;
  const out = new Float32Array(samples.length);
  for (let n = 0; n < samples.length; n++) {
    let acc = 0;
    for (let k = 0; k < N; k++) {
      const j = n + k - M;
      if (j >= 0 && j < samples.length) acc += h[k] * samples[j];
    }
    out[n] = acc;
  }
  return out;
}

// Samples at any rate -> samples at 22,050 Hz: low-pass filter if the rate is higher, then linear
// resampling (⌊n × 22,050 / rate⌋ samples).
// A sound already at 22,050 Hz passes as is.
function toAnnouncementRate(samples, sampleRate) {
  if (sampleRate === ANNOUNCEMENT_RATE) return samples;
  const src = sampleRate > ANNOUNCEMENT_RATE ? lowpass(samples, sampleRate) : samples;
  const n = Math.floor(samples.length * ANNOUNCEMENT_RATE / sampleRate);
  const pcm = new Float32Array(n);
  const step = sampleRate / ANNOUNCEMENT_RATE;
  for (let i = 0; i < n; i++) {
    const x = i * step;
    const j = Math.floor(x);
    const t = x - j;
    const a = src[j];
    const b = j + 1 < src.length ? src[j + 1] : a;
    pcm[i] = a + (b - a) * t;
  }
  return pcm;
}

// Samples (-1..1) -> 16-bit mono WAV file at 22,050 Hz.
export function wavFromPcm(samples, sampleRate) {
  const pcm = toAnnouncementRate(samples, sampleRate);
  const out = new Uint8Array(44 + pcm.length * 2);
  const v = new DataView(out.buffer);
  const ascii = (o, s) => { for (let i = 0; i < 4; i++) out[o + i] = s.charCodeAt(i); };
  ascii(0, 'RIFF'); v.setUint32(4, 36 + pcm.length * 2, true); ascii(8, 'WAVE');
  ascii(12, 'fmt '); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, 1, true);
  v.setUint32(24, ANNOUNCEMENT_RATE, true); v.setUint32(28, ANNOUNCEMENT_RATE * 2, true);
  v.setUint16(32, 2, true); v.setUint16(34, 16, true);
  ascii(36, 'data'); v.setUint32(40, pcm.length * 2, true);
  for (let i = 0; i < pcm.length; i++) {
    const s = Math.max(-1, Math.min(1, pcm[i] || 0));
    v.setInt16(44 + i * 2, s < 0 ? Math.round(s * 32768) : Math.round(s * 32767), true);
  }
  return out;
}

// Audio file from the phone or computer (m4a voice memo, mp3, wav...) -> announcement WAV.
// Browser only: decoded by the browser, mixed to mono, cut at `maxSeconds`.
export async function audioFileToWav(file, maxSeconds = 20) {
  const Ctx = window.AudioContext || window.webkitAudioContext;
  const ctx = new Ctx();
  try {
    const decoded = await ctx.decodeAudioData(await file.arrayBuffer());
    const length = Math.min(decoded.length, Math.floor(decoded.sampleRate * maxSeconds));
    const mono = new Float32Array(length);
    for (let c = 0; c < decoded.numberOfChannels; c++) {
      const data = decoded.getChannelData(c);
      for (let i = 0; i < length; i++) mono[i] += data[i] / decoded.numberOfChannels;
    }
    return new Blob([wavFromPcm(mono, decoded.sampleRate)], { type: 'audio/wav' });
  } finally {
    ctx.close?.();
  }
}

// ---------- Voice (Pocket TTS, in the browser of the parents' computer) ----------
// Speech is made on the computer; from a phone, stories are sent without an announcement (the box
// beeps) and the page says so.
// Voice chosen by ear: Pocket TTS by Kyutai, "Estelle".
const VOICE = 'estelle';
// Switched off: this voice only speaks French. Parents add their own recording instead.
export const VOICE_ENABLED = false;
// Downloaded once per visit: model ≈ 121 MB (Hugging Face) + onnxruntime-web ≈ 15 MB (jsDelivr).
export const VOICE_DOWNLOAD_LABEL = 'about 140 MB';
// Silence at the start of an announcement: Estelle's first consonant is soft, and the box's
// amplifier starts at the same time as the sound; without this pause, the start of the title is lost.
const LEAD_SECONDS = 0.1;

export function isComputer(userAgent, maxTouchPoints) {
  if (/iPhone|iPad|iPod|Android|Mobile/i.test(userAgent)) return false;
  if (/Macintosh/.test(userAgent) && maxTouchPoints > 1) return false;  // iPad in desktop mode
  return true;
}

export async function ttsAvailable() {
  return VOICE_ENABLED && typeof WebAssembly === 'object' && isComputer(navigator.userAgent, navigator.maxTouchPoints || 0);
}

// Voice (samples -1..1 at any rate) -> announcement WAV: 0.1 s of silence
// (round(0.1 × 22,050) = 2,205 zero samples), then the voice brought to 22,050 Hz.
export function announcementFromPcm(samples, rate) {
  const voice = toAnnouncementRate(samples, rate);
  const pcm = new Float32Array(Math.round(LEAD_SECONDS * ANNOUNCEMENT_RATE) + voice.length);
  pcm.set(voice, pcm.length - voice.length);   // the leading silence stays at zero
  return wavFromPcm(pcm, ANNOUNCEMENT_RATE);
}

// Title -> 16-bit mono 22,050 Hz announcement WAV. `onProgress(fraction)` while the voice
// downloads (VOICE_DOWNLOAD_LABEL, once per visit: the page is not secure, so the browser cannot
// keep it; its cache speeds it up afterwards).
export async function makeAnnouncement(title, onProgress) {
  const { samples, rate } = await speak(String(title).trim(), VOICE, onProgress);
  return new Blob([announcementFromPcm(samples, rate)], { type: 'audio/wav' });
}
