// Announcement voice: Pocket TTS by Kyutai, English model, run in the browser of the parents' computer.
// int8 ONNX export by Kevin AHM (https://huggingface.co/KevinAHM/pocket-tts-onnx), onnxruntime-web in
// WASM on a single thread.
// The box's page is plain HTTP (local network address): no WebGPU, no SharedArrayBuffer, no Cache
// API; about 160 MB downloaded once per visit (the browser's HTTP cache helps).
// Loop adapted from pocket_tts_onnx.py (Apache 2.0) and from pocket_tts (MIT).
// Model: CC BY 4.0, "Pocket TTS by Kyutai" (credited in the page's info).
// No UI; nothing loads before the first speak().

const ORT_VERSION = '1.31.1';
const ORT_BASE = `https://cdn.jsdelivr.net/npm/onnxruntime-web@${ORT_VERSION}/dist/`;
// Third-party repositories: pinned on the commits that were listened to when choosing the voice, so that
// a change there neither changes the voice nor breaks the page. New version: listen again, then change
// these commits and the sizes in FILES.
const MODEL_BASE = 'https://huggingface.co/KevinAHM/pocket-tts-onnx/resolve/58a6d00cf13d239b6748cb0769f35c580a8f606c/onnx/english_2026-04/';
const VOICE_BASE = 'https://huggingface.co/kyutai/tts-voices/resolve/323332d33f997de8394f24a193e1a76df720e01a/';
// The voice to imitate: a few seconds of someone reading, from Kyutai's list of free voices.
const VOICE_FILE = 'voice-zero/caro_davy.wav';

// ---------- Generation settings (pocket_tts defaults) ----------
const TEMPERATURE = 0.7;             // variance of the Gaussian noise given to the flow head (standard deviation √0.7)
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
  'bundle.json': 24381,
  'tokenizer.model': 59339,
  'bos_before_voice.npy': 4224,
  'text_conditioner_int8.onnx': 16388384,
  'mimi_encoder_int8.onnx': 20779616,
  'flow_lm_main_int8.onnx': 76341079,
  'flow_lm_flow_int8.onnx': 9962530,
  'mimi_decoder_int8.onnx': 22684077,
};
const VOICE_SIZE = 743528;
const ORT_WASM = 'ort-wasm-simd-threaded.wasm';
const ORT_WASM_SIZE = 14848852;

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

// ---------- Tokens: Kyutai's tokenizer.model (SentencePiece, Unigram, byte fallback) ----------
// The file is a protobuf. Field 1, repeated: a piece { 1: text, 2: score (float), 3: type }. The type is
// 1 by default, 2 for "unknown", 6 for a byte.
export function readTokenizer(bytes) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  let p = 0;
  const varint = () => {
    let v = 0, shift = 1, b;
    do { b = bytes[p++]; v += (b & 127) * shift; shift *= 128; } while (b & 128);
    return v;
  };
  const vocab = [];
  let unkId = 0, byteFallback = false;
  while (p < bytes.length) {
    const tag = varint(), end = varint() + p;
    if (tag !== 10) { p = end; continue; }
    let piece = '', score = 0, type = 1;
    while (p < end) {
      const field = varint();
      if (field === 10) { const n = varint(); piece = new TextDecoder().decode(bytes.subarray(p, p + n)); p += n; }
      else if (field === 21) { score = view.getFloat32(p, true); p += 4; }
      else if (field === 24) type = varint();
      else throw new Error('unexpected tokenizer.model');
    }
    if (type === 2) unkId = vocab.length;
    if (type === 6) byteFallback = true;
    vocab.push([piece, score]);
  }
  return { vocab, unkId, byteFallback };
}

export class Unigram {
  constructor(m) {
    this.unkId = m.unkId;
    this.byteFallback = m.byteFallback;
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
    this.unkScore = min - 10;  // SentencePiece's penalty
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

// Signs people type or paste in titles, and how the voice should read them: it only knows plain quotes,
// and has never seen the others.
const REPLACE = {
  '’': "'", '‘': "'", '“': '"', '”': '"', '«': '"', '»': '"', '…': '.', '–': ',', '—': ',',  // check-release: allow
  '(': ', ', '[': ', ', ')': '', ']': '', '&': ' and ', '#': ' number ', '_': ' ', '/': ' ', '*': ' ', '~': ' ',
};

export function prepareText(raw) {
  let text = Array.from(raw.normalize('NFC').trim(), (c) => REPLACE[c] ?? c).join('');
  text = text.split(/\s+/).filter(Boolean).join(' ');
  text = text.replace(/ ,/g, ',').replace(/([.!?…])\s*[,;:]/g, '$1');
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
function chunks(text, tok) {
  const prepared = prepareText(text).text;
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

// A fresh state for a model: one tensor per entry of the bundle. `make(type, data, shape)` -> tensor.
export function initialState(make, entries) {
  return Object.fromEntries(entries.map(({ input_name: name, dtype, shape, fill }) => {
    const n = shape.reduce((a, b) => a * b, 1);
    const data = dtype === 'int64' ? new BigInt64Array(n) : dtype === 'bool' ? new Uint8Array(n) : new Float32Array(n);
    if (fill === 'ones') data.fill(dtype === 'int64' ? 1n : 1);
    if (fill === 'nan') data.fill(NaN);
    return [name, make(dtype, data, shape)];
  }));
}
const carry = (state, out, entries) => { for (const e of entries) state[e.input_name] = out[e.output_name]; };

// Sound file -> mono samples at SAMPLE_RATE (the browser resamples).
async function decodeVoice(bytes) {
  const Ctx = window.OfflineAudioContext || window.webkitOfflineAudioContext;
  const audio = await new Ctx(1, 1, SAMPLE_RATE).decodeAudioData(bytes.buffer);
  const mono = new Float32Array(audio.length);
  for (let c = 0; c < audio.numberOfChannels; c++) {
    const data = audio.getChannelData(c);
    for (let i = 0; i < mono.length; i++) mono[i] += data[i] / audio.numberOfChannels;
  }
  return mono;
}

// Contents of a one-dimension float32 .npy file.
function readNpy(bytes) {
  const start = 10 + (bytes[8] | bytes[9] << 8);
  return new Float32Array(bytes.slice(start).buffer);
}

async function load(onProgress) {
  const ort = await loadOrt();
  const sizes = { ...FILES, [VOICE_FILE]: VOICE_SIZE, [ORT_WASM]: ORT_WASM_SIZE };
  const total = Object.values(sizes).reduce((a, b) => a + b, 0);
  const got = {};
  const get = async (name, base = MODEL_BASE) => [name, await fetchBytes(base + name, (n) => {
    got[name] = n;
    let sum = 0;
    for (const k in got) sum += Math.min(got[k], sizes[k]);
    onProgress?.(Math.min(1, sum / total));
  })];
  const file = Object.fromEntries(await Promise.all([
    ...Object.keys(FILES).map((n) => get(n)), get(VOICE_FILE, VOICE_BASE), get(ORT_WASM, ORT_BASE),
  ]));
  ort.env.wasm.wasmBinary = file[ORT_WASM];

  const session = (name) => ort.InferenceSession.create(file[name], { executionProviders: ['wasm'], graphOptimizationLevel: 'all' });
  const bundle = JSON.parse(new TextDecoder().decode(file['bundle.json']));
  const E = {
    ort, bundle,
    tok: new Unigram(readTokenizer(file['tokenizer.model'])),
    text: await session('text_conditioner_int8.onnx'),
    main: await session('flow_lm_main_int8.onnx'),
    flow: await session('flow_lm_flow_int8.onnx'),
    mimi: await session('mimi_decoder_int8.onnx'),
  };
  // The voice sample goes through the encoder, then once through the main model: the state it leaves
  // there is the voice. The encoder is of no use afterwards.
  const encoder = await session('mimi_encoder_int8.onnx');
  const sample = await decodeVoice(file[VOICE_FILE]);
  const encoded = await encoder.run({ [encoder.inputNames[0]]: new ort.Tensor('float32', sample, [1, 1, sample.length]) });
  const speaker = encoded[encoder.outputNames[0]].data;
  await encoder.release?.();
  const start = readNpy(file['bos_before_voice.npy']);
  const prompt = new Float32Array(start.length + speaker.length);
  prompt.set(start);
  prompt.set(speaker, start.length);
  E.voice = initialState((type, data, shape) => new ort.Tensor(type, data, shape), bundle.flow_lm_state_manifest);
  await feedMain(E, E.voice, prompt);
  onProgress?.(1);
  return E;
}

// Gives embeddings (voice or text) to the main model; its state moves on.
async function feedMain({ ort, main, bundle }, state, embeddings) {
  const out = await main.run({
    sequence: new ort.Tensor('float32', new Float32Array(0), [1, 0, LATENT_DIM]),
    text_embeddings: new ort.Tensor('float32', embeddings, [1, embeddings.length / COND_DIM, COND_DIM]),
    ...state,
  });
  carry(state, out, bundle.flow_lm_state_manifest);
}

// ---------- Generating one chunk of text ----------
async function generate(E, text) {
  const { ort, tok, main, flow, mimi, bundle } = E;
  const { text: prepared, framesAfterEosGuess } = prepareText(text);
  const ids = tok.encode(prepared);
  const embedded = await E.text.run({ [E.text.inputNames[0]]: new ort.Tensor('int64', BigInt64Array.from(ids, BigInt), [1, ids.length]) });
  const feeds = { ...E.voice };
  await feedMain(E, feeds, embedded[E.text.outputNames[0]].data);
  const [conditioning, eosLogit] = main.outputNames, [direction] = flow.outputNames, [sound] = mimi.outputNames;

  const noText = new ort.Tensor('float32', new Float32Array(0), [1, 0, COND_DIM]);
  const limit = Math.min(MAX_FRAMES, Math.ceil((ids.length / TOKENS_PER_SECOND + GEN_SECONDS_PADDING) * FRAME_RATE));
  const afterEos = FRAMES_AFTER_EOS ?? framesAfterEosGuess + 2;
  const std = Math.sqrt(TEMPERATURE);
  let latent = new ort.Tensor('float32', new Float32Array(LATENT_DIM).fill(NaN), [1, 1, LATENT_DIM]);  // NaN = start (BOS)
  const latents = [];
  let eosStep = null;
  for (let step = 0; step < limit; step++) {
    const out = await main.run({ sequence: latent, text_embeddings: noText, ...feeds });
    carry(feeds, out, bundle.flow_lm_state_manifest);
    if (eosStep === null && step >= MIN_FRAMES_BEFORE_EOS && out[eosLogit].data[0] > EOS_THRESHOLD) eosStep = step;
    if (eosStep !== null && step >= eosStep + afterEos) break;
    // LSD flow head: x = noise, then x += flow(c, s, t, x) / N for each step.
    const x = noise(LATENT_DIM, std);
    for (let i = 0; i < SAMPLER_DECODE_STEPS; i++) {
      const r = await flow.run({
        c: out[conditioning],
        s: new ort.Tensor('float32', new Float32Array([i / SAMPLER_DECODE_STEPS]), [1, 1]),
        t: new ort.Tensor('float32', new Float32Array([(i + 1) / SAMPLER_DECODE_STEPS]), [1, 1]),
        x: new ort.Tensor('float32', x, [1, LATENT_DIM]),
      });
      const dir = r[direction].data;
      for (let d = 0; d < LATENT_DIM; d++) x[d] += dir[d] / SAMPLER_DECODE_STEPS;
    }
    latents.push(x);
    latent = new ort.Tensor('float32', x, [1, 1, LATENT_DIM]);
  }

  // Mimi decoder, with its streaming state reset for each chunk.
  const state = initialState((type, data, shape) => new ort.Tensor(type, data, shape), bundle.mimi_state_manifest);
  const audio = [];
  for (let k = 0; k < latents.length; k += DECODER_FRAMES_PER_CALL) {
    const group = latents.slice(k, k + DECODER_FRAMES_PER_CALL);
    const lat = new Float32Array(group.length * LATENT_DIM);
    group.forEach((g, j) => lat.set(g, j * LATENT_DIM));
    const out = await mimi.run({ latent: new ort.Tensor('float32', lat, [1, group.length, LATENT_DIM]), ...state });
    carry(state, out, bundle.mimi_state_manifest);
    audio.push(out[sound].data);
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
export function speak(text, onProgress) {
  const job = queue.then(async () => {
    if (!engine) engine = load(onProgress).catch((err) => { engine = null; throw err; });
    const E = await engine;
    const parts = [];
    for (const chunk of chunks(text, E.tok)) parts.push(await untilEndOfSpeech(() => generate(E, chunk)));
    const samples = new Float32Array(parts.reduce((a, b) => a + b.length, 0));
    let p = 0;
    for (const s of parts) { for (let i = 0; i < s.length; i++) samples[p + i] = Math.max(-1, Math.min(1, s[i])); p += s.length; }
    return { samples, rate: SAMPLE_RATE };
  });
  queue = job.catch(() => {});
  return job;
}
