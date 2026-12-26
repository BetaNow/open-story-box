import { test } from 'node:test';
import assert from 'node:assert/strict';
import { existsSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { readId3 } from '../lib/id3.js';
import { FIXTURES, writeFixtures } from './make_fixtures.mjs';

function fixture(name) {
  if (!existsSync(join(FIXTURES, name))) writeFixtures();
  const b = readFileSync(join(FIXTURES, name));
  return b.buffer.slice(b.byteOffset, b.byteOffset + b.byteLength);
}

test('ID3v2.3 TIT2 UTF-16', () => assert.equal(readId3(fixture('tit2_utf16.bin')).title, 'Little Red Riding Hood'));
test('ID3v2.3 TIT2 ISO-8859-1', () => assert.equal(readId3(fixture('tit2_latin1.bin')).title, 'Café'));  // check-release: allow
test('ID3v2.4 TIT2 UTF-8', () => assert.equal(readId3(fixture('apic_v24.bin')).title, 'Summer’s café 🐺'));  // check-release: allow
test('ID3v2.4 APIC', () => {
  const { picture } = readId3(fixture('apic_v24.bin'));
  assert.equal(picture.mime, 'image/jpeg');
  assert.equal(picture.data[0], 0xff);
  assert.equal(picture.data[1], 0xd8);
  assert.equal(picture.data.length, 306);
});
test('no ID3', () => assert.deepEqual(readId3(new ArrayBuffer(10)), { title: null, picture: null }));
test('truncated tag: no crash', () => {
  const b = new Uint8Array(fixture('apic_v24.bin')).slice(0, 40);
  assert.doesNotThrow(() => readId3(b.buffer));
});
