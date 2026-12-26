// Announcement voice: Pocket TTS by Kyutai, French model, "Estelle" voice, chosen by ear.
// int8 ONNX export by Vincweb (https://huggingface.co/Vincweb/pocket-tts-french-onnx),
// onnxruntime-web in WASM on a single thread.
// The box's page is plain HTTP (local network address): no WebGPU, no SharedArrayBuffer, no Cache
// API; about 136 MB downloaded once per visit (the browser's HTTP cache helps).
// Loop adapted from export/generate_onnx.py and from pocket_tts.
// Model: CC BY 4.0, "Pocket TTS by Kyutai" (credited in the page's info); Estelle voice: CC0.
// No UI; nothing loads before the first speak().

const ORT_VERSION = '1.31.1';
const ORT_BASE = `https://cdn.jsdelivr.net/npm/onnxruntime-web@${ORT_VERSION}/dist/`;
// Third-party repository: pinned on the commit that was listened to when choosing the voice ("sha"
// field of https://huggingface.co/api/models/Vincweb/pocket-tts-french-onnx), so that a change in
// the repository neither changes the voice nor breaks the page. New version: listen again, then
// change this SHA and the sizes in FILES.
const HF_COMMIT = '84541283b060685dbc7f9f9d8066f4b00235820c';
const HF_BASE = `https://huggingface.co/Vincweb/pocket-tts-french-onnx/resolve/${HF_COMMIT}/`;

// ---------- Generation settings (pocket_tts defaults, see manifest.json) ----------
const TEMPERATURE = 0.3;             // variance of the Gaussian noise given to the flow head (standard deviation √0.3)
const NOISE_CLAMP = null;            // noise truncated to ± this value; null = pure Gaussian (Kyutai default)
const SAMPLER_DECODE_STEPS = 1;      // LSD steps of the flow head per 80 ms frame (1 = a single call)
const EOS_THRESHOLD = -4.0;          // speech is over when the end logit passes this threshold
const MIN_FRAMES_BEFORE_EOS = 6;     // end of speech ignored during the first 6 frames (0.48 s)
const FRAMES_AFTER_EOS = null;       // frames kept after the end; null = Kyutai estimate (5 if ≤ 4 words, else 3)
const TOKENS_PER_SECOND = 3.0;       // assumed minimum rate, to bound the length: tokens / 3 + 2 s
const GEN_SECONDS_PADDING = 2.0;     // margin added to that bound, in seconds
const MAX_FRAMES = 375;              // hard cap per chunk of text (30 s), against endless generation
const MAX_TOKENS_PER_CHUNK = 50;     // longer text is split into groups of sentences of at most 50 tokens
const DECODER_FRAMES_PER_CALL = 12;  // frames decoded by Mimi per call

const SAMPLE_RATE = 24000;
const FRAME_RATE = 12.5;
const LATENT_DIM = 32;
const COND_DIM = 1024;

// Expected sizes (bytes): only used for the progress bar.
const FILES = {
  'manifest.json': 5318,
  'tokenizer.json': 246403,
  'text_embeddings.f16': 8194048,
  'flow_lm_main_int8.onnx': 76063417,
  'flow_lm_flow_int8.onnx': 9966003,
  'mimi_decoder_int8.onnx': 22688110,
  'voices/estelle.f16': 3784704,
};
const ORT_WASM = 'ort-wasm-simd-threaded.wasm';
const ORT_WASM_SIZE = 14848852;

export const VOICES = ['estelle'];

// ---------- Download with progress ----------
async function fetchBytes(url, onBytes) {
  const res = await fetch(url);
  if (!res.ok) throw new Error(`${url.split('/').pop()}: HTTP ${res.status}`);
  if (!res.body || !res.body.getReader) {
    const buf = new Uint8Array(await res.arrayBuffer());
    onBytes(buf.length);
    return buf;
  }
  const reader = res.body.getReader();
  const parts = [];
  let size = 0;
  for (;;) {
    const { done, value } = await reader.read();
    if (done) break;
    parts.push(value);
    size += value.length;
    onBytes(size);
  }
  const out = new Uint8Array(size);
  let p = 0;
  for (const part of parts) { out.set(part, p); p += part.length; }
  return out;
}

// ---------- float16 -> float32 ----------
let HALF = null;
function halfTable() {
  if (HALF) return HALF;
  HALF = new Float32Array(65536);
  for (let h = 0; h < 65536; h++) {
    const s = h & 0x8000 ? -1 : 1, e = (h >> 10) & 0x1f, m = h & 0x3ff;
    HALF[h] = e === 0 ? s * m * 2 ** -24 : e === 31 ? (m ? NaN : s * Infinity) : s * (1 + m / 1024) * 2 ** (e - 15);
  }
  return HALF;
}
function halfToFloat(u16, start = 0, count = u16.length - start) {
  const t = halfTable();
  const out = new Float32Array(count);
  for (let i = 0; i < count; i++) out[i] = t[u16[start + i]];
  return out;
}

// ---------- Tokens: Kyutai's tokenizer.json (Unigram, byte fallback), like HF tokenizers ----------
class Unigram {
  constructor(json) {
    const m = json.model;
    if (m.type !== 'Unigram') throw new Error('unexpected tokenizer.json: ' + m.type);
    this.unkId = m.unk_id;
    this.byteFallback = !!m.byte_fallback;
    this.ids = new Map();
    this.scores = new Float64Array(m.vocab.length);
    this.root = { next: new Map(), id: -1 };
    let min = Infinity;
    m.vocab.forEach(([piece, score], id) => {
      this.ids.set(piece, id);
      this.scores[id] = score;
      if (score < min) min = score;
      let node = this.root;
      for (const ch of piece) {
        let n = node.next.get(ch);
        if (!n) node.next.set(ch, n = { next: new Map(), id: -1 });
        node = n;
      }
      node.id = id;
    });
    this.unkScore = min - 10;  // K_UNK_PENALTY of HF tokenizers
  }
  // "Prepend ▁" normalizer then Metaspace pre-tokenization (spaces -> ▁, cut before each ▁).
  encode(text) {
    if (!text) return [];
    const marked = ('▁' + text).replace(/ /g, '▁');
    const words = [];
    let cur = '';
    for (const ch of marked) {
      if (ch === '▁' && cur) { words.push(cur); cur = ''; }
      cur += ch;
    }
    if (cur) words.push(cur);
    return words.flatMap((w) => this.encodeWord(w));
  }
  // Viterbi over the vocabulary pieces; unknown characters are merged then replaced by their bytes.
  encodeWord(word) {
    const chars = Array.from(word);
    const n = chars.length;
    const best = Array.from({ length: n + 1 }, () => ({ score: 0, start: -1, id: -1 }));
    for (let i = 0; i < n; i++) {
      const base = best[i].score;
      let node = this.root, single = false;
      for (let j = i; j < n; j++) {
        node = node.next.get(chars[j]);
        if (!node) break;
        if (node.id < 0) continue;
        const cand = base + this.scores[node.id];
        const t = best[j + 1];
        if (t.start < 0 || cand > t.score) { t.score = cand; t.start = i; t.id = node.id; }
        if (j === i) single = true;
      }
      if (!single) {
        const t = best[i + 1];
        const cand = base + this.unkScore;
        if (t.start < 0 || cand > t.score) { t.score = cand; t.start = i; t.id = this.unkId; }
      }
    }
    const pieces = [];
    let unk = [];
    for (let end = n; end > 0;) {
      const { start, id } = best[end];
      const piece = chars.slice(start, end).join('');
      if (id === this.unkId) unk.push(piece);
      else {
        if (unk.length) { pieces.push(unk.reverse().join('')); unk = []; }
        pieces.push(piece);
      }
      end = start;
    }
    if (unk.length) pieces.push(unk.reverse().join(''));
    pieces.reverse();
    const ids = [];
    for (const p of pieces) {
      const id = this.ids.get(p);
      if (id !== undefined) { ids.push(id); continue; }
      if (this.byteFallback) {
        const bytes = [...new TextEncoder().encode(p)].map((b) => this.ids.get(`<0x${b.toString(16).toUpperCase().padStart(2, '0')}>`));
        if (bytes.every((b) => b !== undefined)) { ids.push(...bytes); continue; }
      }
      ids.push(this.unkId);
    }
    return ids;
  }
}

// ---------- Text preparation (pocket_tts.models.text_chunking.prepare_text_prompt) ----------
const TERMINAL = '.!?…';
const WEAK = ',;:-–—';
const CLOSERS = '"\'”’)]»';  // check-release: allow
const OPENERS = '"\'“‘([«';  // check-release: allow

function prepareText(raw, replace) {
  let text = raw.normalize('NFC').trim();
  text = Array.from(text, (c) => (c in replace ? replace[c] : c)).join('');
  text = text.split(/\s+/).filter(Boolean).join(' ');
  text = text.replace(/([.!?…])\s*[,;:]/g, '$1');
  if (!text) throw new Error('Empty text');
  text = text.replace(/;/g, ',');
  const framesAfterEosGuess = text.split(' ').length <= 4 ? 3 : 1;
  let start = 0;
  while (start < text.length && OPENERS.includes(text[start])) start++;
  if (start < text.length) text = text.slice(0, start) + text[start].toUpperCase() + text.slice(start + 1);
  let core = text;
  while (core && (CLOSERS + ' ').includes(core[core.length - 1])) core = core.slice(0, -1);
  const closers = text.slice(core.length).trim();
  if (core && !TERMINAL.includes(core[core.length - 1])) {
    if (WEAK.includes(core[core.length - 1])) {
      while (core && (WEAK + ' ').includes(core[core.length - 1])) core = core.slice(0, -1);
      text = core + '.' + closers;
    } else {
      text += '.';
    }
  }
  return { text, framesAfterEosGuess };
}

// Long text: sentences grouped into chunks of at most MAX_TOKENS_PER_CHUNK tokens
// (simplified split_into_best_sentences: no further split at commas).
function chunks(text, tok, replace) {
  const prepared = prepareText(text, replace).text;
  const sentences = prepared.match(/[^.!?…]*[.!?…]+["'”’)\]»]*\s*|[^.!?…]+$/g) || [prepared];  // check-release: allow
  const out = [];
  let cur = '', count = 0;
  for (const s of sentences) {
    const n = tok.encode(s.trim()).length;
    if (cur && count + n > MAX_TOKENS_PER_CHUNK) { out.push(cur.trim()); cur = ''; count = 0; }
    cur += s; count += n;
  }
  if (cur.trim()) out.push(cur.trim());
  return out;
}

// ---------- Gaussian noise ----------
let spare = null;
function gauss() {
  if (spare !== null) { const v = spare; spare = null; return v; }
  let u = 0;
  while (u === 0) u = Math.random();
  const r = Math.sqrt(-2 * Math.log(u)), a = 2 * Math.PI * Math.random();
  spare = r * Math.sin(a);
  return r * Math.cos(a);
}
function noise(n, std) {
  const x = new Float32Array(n);
  for (let i = 0; i < n; i++) {
    let v;
    do v = gauss() * std; while (NOISE_CLAMP !== null && Math.abs(v) > NOISE_CLAMP);
    x[i] = v;
  }
  return x;
}

// ---------- Loading (only once) ----------
let engine = null;

async function loadOrt() {
  const ort = await import(ORT_BASE + 'ort.wasm.min.mjs');
  ort.env.wasm.numThreads = 1;
  ort.env.wasm.proxy = false;
  ort.env.wasm.wasmPaths = ORT_BASE;
  return ort;
}

async function load(onProgress) {
  const ort = await loadOrt();
  const sizes = { ...FILES, [ORT_WASM]: ORT_WASM_SIZE };
  const total = Object.values(sizes).reduce((a, b) => a + b, 0);
  const got = {};
  const tick = () => {
    if (!onProgress) return;
    let sum = 0;
    for (const k in got) sum += Math.min(got[k], sizes[k]);
    onProgress(Math.min(1, sum / total));
  };
  const get = (name, url = HF_BASE + name) => fetchBytes(url, (n) => { got[name] = n; tick(); });
  const names = Object.keys(FILES);
  const jobs = names.map((n) => get(n));
  jobs.push(get(ORT_WASM, ORT_BASE + ORT_WASM));
  const bytes = await Promise.all(jobs);
  const file = Object.fromEntries(names.map((n, i) => [n, bytes[i]]));
  ort.env.wasm.wasmBinary = bytes[names.length];

  const manifest = JSON.parse(new TextDecoder().decode(file['manifest.json']));
  const replace = { ...manifest.replace_characters, '–': ',' };  // en dash: added by Kyutai since the export
  const tok = new Unigram(JSON.parse(new TextDecoder().decode(file['tokenizer.json'])));
  const e16 = file['text_embeddings.f16'];
  const table = new Uint16Array(e16.buffer, e16.byteOffset, e16.byteLength / 2);

  const opts = { executionProviders: ['wasm'], graphOptimizationLevel: 'all' };
  const main = await ort.InferenceSession.create(file['flow_lm_main_int8.onnx'], opts);
  const flow = await ort.InferenceSession.create(file['flow_lm_flow_int8.onnx'], opts);
  const mimi = await ort.InferenceSession.create(file['mimi_decoder_int8.onnx'], opts);

  // Voice state = the flow LM's key/value cache already filled with the voice sample (float16, layer by layer).
  const voices = {};
  for (const id of VOICES) {
    const info = manifest.voices[id];
    const raw = info && file[info.file];
    if (!raw) continue;
    const u16 = new Uint16Array(raw.buffer, raw.byteOffset, raw.byteLength / 2);
    const feeds = {};
    let p = 0;
    manifest.flow_layers.forEach((layer, i) => {
      const off = info.offsets[i];
      const n = 2 * off * layer.heads * layer.head_dim;
      feeds[`cache_${i}`] = new ort.Tensor('float32', halfToFloat(u16, p, n), [2, 1, off, layer.heads, layer.head_dim]);
      feeds[`offset_${i}`] = new ort.Tensor('int64', BigInt64Array.from([BigInt(off)]), [1]);
      p += n;
    });
    voices[id] = feeds;
  }
  if (onProgress) onProgress(1);
  return { ort, manifest, replace, tok, table, main, flow, mimi, voices };
}

// ---------- Generating one chunk of text ----------
async function generate(E, text, feedsVoice) {
  const { ort, tok, table, main, flow, mimi, manifest } = E;
  const { text: prepared, framesAfterEosGuess } = prepareText(text, E.replace);
  const ids = tok.encode(prepared);
  const emb = new Float32Array(ids.length * COND_DIM);
  const t = halfTable();
  ids.forEach((id, k) => { for (let d = 0; d < COND_DIM; d++) emb[k * COND_DIM + d] = t[table[id * COND_DIM + d]]; });

  const carry = (feeds, out, names) => { for (const name of names) if (name.startsWith('out_')) feeds[name.slice(4)] = out[name]; };
  const feeds = { ...feedsVoice };
  const prefill = await main.run({
    sequence: new ort.Tensor('float32', new Float32Array(0), [1, 0, LATENT_DIM]),
    text_embeddings: new ort.Tensor('float32', emb, [1, ids.length, COND_DIM]),
    ...feeds,
  });
  carry(feeds, prefill, main.outputNames);

  const noText = new ort.Tensor('float32', new Float32Array(0), [1, 0, COND_DIM]);
  const limit = Math.min(MAX_FRAMES, Math.ceil((ids.length / TOKENS_PER_SECOND + GEN_SECONDS_PADDING) * FRAME_RATE));
  const afterEos = FRAMES_AFTER_EOS ?? framesAfterEosGuess + 2;
  const std = Math.sqrt(TEMPERATURE);
  let latent = new ort.Tensor('float32', new Float32Array(LATENT_DIM).fill(NaN), [1, 1, LATENT_DIM]);  // NaN = start (BOS)
  const latents = [];
  let eosStep = null;
  for (let step = 0; step < limit; step++) {
    const out = await main.run({ sequence: latent, text_embeddings: noText, ...feeds });
    carry(feeds, out, main.outputNames);
    if (eosStep === null && step >= MIN_FRAMES_BEFORE_EOS && out.eos_logit.data[0] > EOS_THRESHOLD) eosStep = step;
    if (eosStep !== null && step >= eosStep + afterEos) break;
    // LSD flow head: x = noise, then x += flow(c, s, t, x) / N for each step.
    const x = noise(LATENT_DIM, std);
    for (let i = 0; i < SAMPLER_DECODE_STEPS; i++) {
      const r = await flow.run({
        c: out.conditioning,
        s: new ort.Tensor('float32', new Float32Array([i / SAMPLER_DECODE_STEPS]), [1, 1]),
        t: new ort.Tensor('float32', new Float32Array([(i + 1) / SAMPLER_DECODE_STEPS]), [1, 1]),
        x: new ort.Tensor('float32', x, [1, LATENT_DIM]),
      });
      const dir = r.flow_dir.data;
      for (let d = 0; d < LATENT_DIM; d++) x[d] += dir[d] / SAMPLER_DECODE_STEPS;
    }
    latents.push(x);
    latent = new ort.Tensor('float32', x, [1, 1, LATENT_DIM]);
  }

  // Mimi decoder, with its streaming state reset for each chunk.
  const state = {};
  manifest.mimi_states.forEach((s, i) => {
    const n = s.shape.reduce((a, b) => a * b, 1);
    const data = s.dtype === 'bool' ? new Uint8Array(n).fill(s.key === 'first' ? 1 : 0)
      : s.dtype === 'int64' ? new BigInt64Array(n) : new Float32Array(n);
    state[`mimi_${i}`] = new ort.Tensor(s.dtype, data, s.shape);
  });
  const audio = [];
  for (let k = 0; k < latents.length; k += DECODER_FRAMES_PER_CALL) {
    const group = latents.slice(k, k + DECODER_FRAMES_PER_CALL);
    const lat = new Float32Array(group.length * LATENT_DIM);
    group.forEach((g, j) => lat.set(g, j * LATENT_DIM));
    const out = await mimi.run({ latent: new ort.Tensor('float32', lat, [1, group.length, LATENT_DIM]), ...state });
    carry(state, out, mimi.outputNames);
    audio.push(out.audio.data);
  }
  const samples = new Float32Array(audio.reduce((a, b) => a + b.length, 0));
  let p = 0;
  for (const a of audio) { samples.set(a, p); p += a.length; }
  const fade = Math.min(samples.length, SAMPLE_RATE / 200);  // 5 ms fade-in: click of the fresh decoder
  for (let i = 0; i < fade; i++) samples[i] *= i / fade;
  return { samples, ended: eosStep !== null };
}

// Frame cap reached without an end of speech: the title is followed by babble. Sampling is
// random: try once more. Twice in a row is a voice failure (the story is sent without an
// announcement and "Make announcement" tries again) rather than an announcement with babble kept
// as a success: announcements are made once and kept.
// attempt() -> { samples, ended }.
export const NO_END_OF_SPEECH = 'The voice couldn’t find the end of the title.';

export async function untilEndOfSpeech(attempt, tries = 2) {
  for (let i = 0; i < tries; i++) {
    const { samples, ended } = await attempt();
    if (ended) return samples;
  }
  throw new Error(NO_END_OF_SPEECH);
}

// ---------- Interface ----------
let queue = Promise.resolve();

// Text -> { samples: Float32Array (-1..1), rate: 24000 }. `onProgress(fraction)` during the
// download (first call of the visit only). One call at a time; a failed load is retried on the
// next call.
export function speak(text, voiceId = VOICES[0], onProgress) {
  const job = queue.then(async () => {
    if (!engine) engine = load(onProgress).catch((err) => { engine = null; throw err; });
    const E = await engine;
    const voice = E.voices[voiceId];
    if (!voice) throw new Error(`Unknown voice: ${voiceId}`);
    const parts = [];
    for (const chunk of chunks(text, E.tok, E.replace)) parts.push(await untilEndOfSpeech(() => generate(E, chunk, voice)));
    const samples = new Float32Array(parts.reduce((a, b) => a + b.length, 0));
    let p = 0;
    for (const s of parts) { for (let i = 0; i < s.length; i++) samples[p + i] = Math.max(-1, Math.min(1, s[i])); p += s.length; }
    return { samples, rate: SAMPLE_RATE };
  });
  queue = job.catch(() => {});
  return job;
}
