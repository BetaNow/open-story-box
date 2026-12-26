#!/usr/bin/env node
// Mock box server: same API as firmware/src/api.cpp, to develop the parents' page without the
// box. Serves web/ as is (no build).
// Usage: node tools/mock-server.mjs [port] [--local] [--full] [--empty] [--no-sd] [--many] [--old-box]
//   port      : 8080 by default; 0 picks a free one
//   --local   : listen on 127.0.0.1 only
//   --full    : the "card" is full, every upload answers 507
//   --empty   : no demo stories at the start
//   --no-sd   : no SD card (like the box: sdOk false, empty list, upload refused with 503)
//   --many    : 30 stories (long titles included); covers served slowly, like the box
//   --old-box : older box that only knows the volume setting
import http from 'node:http';
import { Readable } from 'node:stream';
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { dirname, extname, join, normalize, sep } from 'node:path';
import { fileURLToPath } from 'node:url';
import { randomBytes } from 'node:crypto';

const args = process.argv.slice(2);
const PORT = Number(args.find((a) => /^\d+$/.test(a)) ?? 8080);
const LOCAL = args.includes('--local');
const FULL = args.includes('--full');
const NO_SD = args.includes('--no-sd');
const MANY = args.includes('--many');
const OLD_BOX = args.includes('--old-box');
const WEB = normalize(join(dirname(fileURLToPath(import.meta.url)), '..', 'web'));
const DATA = mkdtempSync(join(tmpdir(), 'story-box-'));
const COVER_BYTES = 240 * 240 * 2;
const UPLOAD_DELAY_MS = 300;
const COVER_DELAY_MS = MANY ? 150 : 0;   // the box takes a moment to read 115 KB from its card
let coversInFlight = 0;

const DEFAULT_SETTINGS = { volumeMaxPct: 60, volumeReversed: false, model: 'classic', name: '' };
const state = {
  order: [], stories: new Map(),
  settings: OLD_BOX ? { volumeMaxPct: DEFAULT_SETTINGS.volumeMaxPct } : { ...DEFAULT_SETTINGS },
};
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const storyDir = (id) => join(DATA, id);
const validId = (id) => /^[0-9a-f]{8}$/.test(id);

// One check per setting: does the value have the right type?
const SETTING_CHECKS = {
  volumeMaxPct: (v) => Number.isInteger(v),
  volumeReversed: (v) => typeof v === 'boolean',
  model: (v) => ['classic', 'rugby', 'football', 'space'].includes(v),
  name: (v) => typeof v === 'string',
};

function newId() {
  let id;
  do id = randomBytes(4).toString('hex'); while (state.stories.has(id));
  return id;
}

// Like the box: control characters and repeated spaces removed, cut between two characters.
function cleanLine(raw, maxBytes) {
  const t = String(raw ?? '').replace(/[\u0000-\u001f\u007f]/g, ' ').replace(/\s+/g, ' ').trim();
  const bytes = new TextEncoder().encode(t);
  return bytes.length <= maxBytes ? t : new TextDecoder().decode(bytes.slice(0, maxBytes)).replace(/\ufffd+$/, '').trim();
}
const cleanTitle = (raw) => cleanLine(raw, 120) || 'Untitled';

function addStory(title, files) {
  const id = newId();
  mkdirSync(storyDir(id), { recursive: true });
  const info = { id, title: cleanTitle(title), hasCover: false, hasAnnouncement: false, audioBytes: 0 };
  writeFileSync(join(storyDir(id), 'audio.mp3'), files.audio);
  info.audioBytes = files.audio.length;
  if (files.announcement) {
    writeFileSync(join(storyDir(id), 'announcement.wav'), files.announcement);
    info.hasAnnouncement = true;
  }
  if (files.cover && files.cover.length === COVER_BYTES) {
    writeFileSync(join(storyDir(id), 'cover.rgb'), files.cover);
    info.hasCover = true;
  }
  state.stories.set(id, info);
  state.order.push(id);
  return id;
}

// Demo gradient; `variant` changes the direction and the hues (0: the original one).
function demoCover(variant = 0) {
  const out = Buffer.alloc(COVER_BYTES);
  for (let y = 0; y < 240; y++) {
    for (let x = 0; x < 240; x++) {
      let r = Math.floor((x * 31) / 239), g = Math.floor((y * 63) / 239), b = 31 - r;
      if (variant % 3 === 1) [r, b] = [b, r];
      if (variant % 3 === 2) { r = Math.floor(((239 - y) * 31) / 239); b = Math.floor((x * 31) / 239); g = 63 - g; }
      out.writeUInt16BE((r << 11) | (g << 5) | b, (y * 240 + x) * 2);
    }
  }
  return out;
}

// --many: 30 stories; one in two with a cover, one in three with an announcement; a 120-byte title
// with an emoji and a title made of a single long word, to check line wrapping.
const MANY_TITLES = [
  'The Three Little Pigs', 'The wolf 🐺 and the lamb', 'The fox story',
  'The little brown bear 🐻 who would not sleep before counting every star over the cliffs, one by one, all night long',
  'The turtle who wanted to see the sea before winter', 'Supercalifragilisticexpialidociousforlittlewolves',
  'Goldilocks and the Three Bears', 'Puss in Boots', 'Peter and the Wolf', 'The Little Red Hen',
  'The Ugly Duckling', 'The Pancake', 'The Mitten', 'Little Red Riding Hood',
  'The Bremen Town Musicians', 'Hansel and Gretel', 'The Gingerbread Man', 'The Goat and Her Kids',
  'The Tortoise and the Hare', 'The Ant and the Grasshopper', 'The Fox and the Crow', 'Thumbelina',
  'Jack and the Beanstalk', 'The Princess and the Pea', 'The Steadfast Tin Soldier',
  'Good night, little moon', 'One elephant on a swing', 'The Town Mouse and the Country Mouse',
  'The Seven Young Goats', 'Hello',
];

if (MANY) {
  MANY_TITLES.forEach((title, i) => addStory(title, {
    audio: Buffer.alloc(300_000 + i * 10_000),
    cover: i % 2 === 0 ? demoCover(i / 2) : null,
    announcement: i % 3 === 0 ? Buffer.alloc(44) : null,
  }));
} else if (!args.includes('--empty')) {
  addStory('The Three Little Pigs', { audio: Buffer.alloc(4_200_000), cover: demoCover() });
  addStory('The wolf 🐺 and the lamb', { audio: Buffer.alloc(600_000) });
}

// ---------- Responses ----------
function send(res, code, body, type = 'application/json; charset=utf-8') {
  const data = typeof body === 'string' || Buffer.isBuffer(body) ? body : JSON.stringify(body);
  res.writeHead(code, { 'Content-Type': type, 'Cache-Control': 'no-cache' });
  res.end(data);
}
const fail = (res, code, message) => send(res, code, { error: message });

async function readBody(req) {
  const chunks = [];
  for await (const c of req) chunks.push(c);
  return Buffer.concat(chunks);
}

async function readJson(req) {
  try { return JSON.parse((await readBody(req)).toString('utf8')); } catch { return null; }
}

async function readForm(req) {
  const request = new Request(`http://localhost${req.url}`, {
    method: req.method, headers: req.headers, body: Readable.toWeb(req), duplex: 'half',
  });
  return request.formData();
}

async function fileField(form, name) {
  const f = form.get(name);
  if (!f || typeof f === 'string' || f.size === 0) return null;
  return Buffer.from(await f.arrayBuffer());
}

const MIME = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8',
  '.css': 'text/css; charset=utf-8', '.svg': 'image/svg+xml', '.webp': 'image/webp' };

function serveStatic(res, urlPath) {
  const rel = urlPath === '/' ? 'index.html' : decodeURIComponent(urlPath.slice(1));
  const path = normalize(join(WEB, rel));
  if (!path.startsWith(WEB + sep) || !existsSync(path) || statSync(path).isDirectory()) {
    return fail(res, 404, 'Page not found');
  }
  send(res, 200, readFileSync(path), MIME[extname(path)] || 'application/octet-stream');
}

// ---------- Routes (same as the box) ----------
async function handle(req, res) {
  const url = new URL(req.url, 'http://localhost');
  const p = url.pathname;
  const m = p.match(/^\/api\/stories\/([^/]+)(?:\/(cover|announcement|title))?$/);

  if (p === '/api/info' && req.method === 'GET') {
    return send(res, 200, { version: '1.0.0-beta.1-mock', battery: 76, sdOk: !NO_SD,
      freeBytes: FULL || NO_SD ? 0 : 15_000_000_000, totalBytes: NO_SD ? 0 : 15_629_320_192,
      address: `http://story-box.local (mock server)` });
  }
  if (p === '/api/stories' && req.method === 'GET') {
    return send(res, 200, NO_SD ? [] : state.order.map((id) => state.stories.get(id)));
  }
  if (p === '/api/stories' && req.method === 'POST') {
    await sleep(UPLOAD_DELAY_MS);
    if (NO_SD) { await readBody(req); return fail(res, 503, 'SD card not found in the box'); }
    if (FULL) { await readBody(req); return fail(res, 507, 'The card is full'); }
    const form = await readForm(req);
    const audio = await fileField(form, 'audio');
    if (!audio) return fail(res, 400, 'The audio file is missing');
    const id = addStory(form.get('title'), {
      audio, announcement: await fileField(form, 'announcement'), cover: await fileField(form, 'cover'),
    });
    return send(res, 200, { id });
  }
  if (p === '/api/stories/raw' && req.method === 'POST') {
    const body = await readBody(req);
    if (NO_SD) return fail(res, 503, 'SD card not found in the box');
    if (FULL) return fail(res, 507, 'The card is full');
    const cut = body.indexOf(10);
    let h;
    try { h = JSON.parse(body.subarray(0, cut).toString('utf8')); } catch { h = null; }
    const sizes = h ? [h.audio, h.announcement, h.cover] : [];
    const right = typeof h?.title === 'string' && sizes.every((n) => Number.isInteger(n) && n >= 0) && h.audio > 0 &&
      sizes[0] + sizes[1] + sizes[2] === body.length - cut - 1 && (!h.cover || h.cover === COVER_BYTES);
    if (!right) return fail(res, 400, 'The upload couldn’t be read');
    const a = cut + 1, b = a + h.audio, c = b + h.announcement;
    return send(res, 200, { id: addStory(h.title, {
      audio: body.subarray(a, b), announcement: h.announcement ? body.subarray(b, c) : null, cover: h.cover ? body.subarray(c) : null,
    }) });
  }
  if (m) {
    const id = m[1];
    const story = validId(id) ? state.stories.get(id) : null;
    if (!story) { await readBody(req); return fail(res, 404, 'Story not found'); }
    if (m[2] === 'cover' && req.method === 'GET') {
      if (!story.hasCover) return fail(res, 404, 'File not found');
      // The box serves one request at a time: flag a page that sends several.
      if (++coversInFlight > 1) console.warn(`Warning: ${coversInFlight} covers requested at once`);
      try {
        await sleep(COVER_DELAY_MS);
        return send(res, 200, readFileSync(join(storyDir(id), 'cover.rgb')), 'application/octet-stream');
      } finally {
        coversInFlight--;
      }
    }
    if (m[2] === 'cover' && req.method === 'POST') {
      await sleep(UPLOAD_DELAY_MS);
      if (FULL) { await readBody(req); return fail(res, 507, 'The card is full'); }
      // Like the box: exactly 240 × 240 RGB565 pixels, else refused and the old one stays.
      const cover = await fileField(await readForm(req), 'cover');
      if (!cover || cover.length !== COVER_BYTES) return fail(res, 400, 'Invalid cover');
      writeFileSync(join(storyDir(id), 'cover.rgb'), cover);
      story.hasCover = true;
      return send(res, 200, { ok: true });
    }
    if (m[2] === 'announcement' && req.method === 'GET') {
      if (!story.hasAnnouncement) return fail(res, 404, 'File not found');
      return send(res, 200, readFileSync(join(storyDir(id), 'announcement.wav')), 'audio/wav');
    }
    if (m[2] === 'announcement' && req.method === 'POST') {
      await sleep(UPLOAD_DELAY_MS);
      if (FULL) { await readBody(req); return fail(res, 507, 'The card is full'); }
      const wav = await fileField(await readForm(req), 'announcement');
      if (!wav) return fail(res, 400, 'The announcement file is missing');
      writeFileSync(join(storyDir(id), 'announcement.wav'), wav);
      story.hasAnnouncement = true;
      return send(res, 200, { ok: true });
    }
    if (m[2] === 'title' && req.method === 'POST') {
      const body = await readJson(req);
      if (!body || typeof body.title !== 'string') return fail(res, 400, 'Title missing');
      story.title = cleanTitle(body.title);
      return send(res, 200, { ok: true });
    }
    if (!m[2] && req.method === 'DELETE') {
      rmSync(storyDir(id), { recursive: true, force: true });
      state.stories.delete(id);
      state.order = state.order.filter((x) => x !== id);
      return send(res, 200, { ok: true });
    }
  }
  if (p === '/api/order' && req.method === 'PUT') {
    const wanted = await readJson(req);
    const ok = Array.isArray(wanted) && wanted.length === state.order.length &&
      new Set(wanted).size === wanted.length && wanted.every((id) => state.stories.has(id));
    if (!ok) return fail(res, 400, 'The list has changed. Reload the page.');
    state.order = wanted;
    return send(res, 200, { ok: true });
  }
  if (p === '/api/settings' && req.method === 'GET') return send(res, 200, state.settings);
  if (p === '/api/settings' && req.method === 'PUT') {
    const body = await readJson(req);
    // Partial update: every known key sent must have the right type, else nothing changes.
    const keys = body && typeof body === 'object' && !Array.isArray(body)
      ? Object.keys(body).filter((k) => k in state.settings) : [];
    if (!keys.length || !keys.every((k) => SETTING_CHECKS[k](body[k]))) return fail(res, 400, 'Invalid setting');
    for (const k of keys) state.settings[k] = body[k];
    if (keys.includes('name')) state.settings.name = cleanLine(body.name, 40);
    state.settings.volumeMaxPct = Math.min(100, Math.max(10, state.settings.volumeMaxPct));
    return send(res, 200, state.settings);
  }
  if (p === '/api/update' && req.method === 'POST') {
    await readBody(req);
    await sleep(UPLOAD_DELAY_MS * 3);
    return send(res, 200, { ok: true, message: 'Update complete: the box is restarting.' });
  }
  if (p.startsWith('/api/')) { await readBody(req); return fail(res, 404, 'Page not found'); }
  if (req.method === 'GET') return serveStatic(res, p);
  return fail(res, 404, 'Page not found');
}

const server = http.createServer((req, res) => {
  handle(req, res).catch((e) => {
    console.error(e);
    if (!res.headersSent) fail(res, 500, 'Mock server error');
  });
});
server.listen(PORT, LOCAL ? '127.0.0.1' : undefined, () => {
  const host = LOCAL ? '127.0.0.1' : 'localhost';
  console.log(`Mock box server: http://${host}:${server.address().port}${FULL ? ' (card full)' : ''}${NO_SD ? ' (no SD card)' : ''}${MANY ? ' (30 stories)' : ''}${OLD_BOX ? ' (older box)' : ''}`);
  console.log(`Data: ${DATA}`);
});
