// Builds the small test files web/test/fixtures/*.bin (synthetic ID3 tags).
// Run by the tests if the files are missing, or by hand: node web/test/make_fixtures.mjs
import { mkdirSync, writeFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

export const FIXTURES = join(dirname(fileURLToPath(import.meta.url)), 'fixtures');

const synchsafe = (n) => [(n >> 21) & 0x7f, (n >> 14) & 0x7f, (n >> 7) & 0x7f, n & 0x7f];
const be32 = (n) => [(n >>> 24) & 0xff, (n >>> 16) & 0xff, (n >>> 8) & 0xff, n & 0xff];
const latin1 = (s) => [...s].map((c) => c.charCodeAt(0) & 0xff);

function frame(version, id, payload) {
  const size = version === 4 ? synchsafe(payload.length) : be32(payload.length);
  return [...latin1(id), ...size, 0, 0, ...payload];
}

function tag(version, frames) {
  const all = [...frames.flat(), ...new Array(16).fill(0)];  // frames then padding
  return Uint8Array.from([...latin1('ID3'), version, 0, 0, ...synchsafe(all.length), ...all,
    0xff, 0xfb, 0x90, 0x00]);  // start of an MP3 frame after the tag
}

function utf16WithBom(s) {
  const out = [0xff, 0xfe];
  for (const c of s) {
    const code = c.charCodeAt(0);
    out.push(code & 0xff, code >> 8);
  }
  return out;
}

// ID3v2.3, TIT2 in UTF-16 with a BOM (after another frame).
export function tit2Utf16() {
  return tag(3, [frame(3, 'TPE1', [0, ...latin1('Narrator')]),
    frame(3, 'TIT2', [1, ...utf16WithBom('Little Red Riding Hood'), 0, 0])]);
}

// ID3v2.4: TIT2 in UTF-8 and a JPEG APIC (synchsafe sizes).
export function apicV24() {
  const jpeg = [0xff, 0xd8, 0xff, 0xe0, ...new Array(300).fill(0x42), 0xff, 0xd9];
  const title = [...new TextEncoder().encode('Summer’s café 🐺')];  // check-release: allow
  return tag(4, [frame(4, 'TIT2', [3, ...title]),
    frame(4, 'APIC', [0, ...latin1('image/jpeg'), 0, 3, ...latin1('cover'), 0, ...jpeg])]);
}

// ID3v2.3, TIT2 in ISO-8859-1, with an accented letter.
export function tit2Latin1() {
  return tag(3, [frame(3, 'TIT2', [0, ...latin1('Café')])]);  // check-release: allow
}

export function writeFixtures() {
  mkdirSync(FIXTURES, { recursive: true });
  writeFileSync(join(FIXTURES, 'tit2_utf16.bin'), tit2Utf16());
  writeFileSync(join(FIXTURES, 'apic_v24.bin'), apicV24());
  writeFileSync(join(FIXTURES, 'tit2_latin1.bin'), tit2Latin1());
}

if (process.argv[1] === fileURLToPath(import.meta.url)) writeFixtures();
