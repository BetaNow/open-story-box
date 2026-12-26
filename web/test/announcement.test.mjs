import test from 'node:test';
import assert from 'node:assert/strict';
import { prepareAndSend } from '../lib/announcement.js';
import { BoxUnreachable, ScreenOff } from '../lib/box.js';
import { announcementFailureMessage, ASLEEP_BANNER, SCREEN_OFF } from '../lib/labels.js';

const wav = { name: 'announcement.wav' };
const voiceFailed = (err) => announcementFailureMessage('voice', err);

test('prepareAndSend: success -> the prepared WAV is sent', async () => {
  const sent = [];
  const out = await prepareAndSend({
    prepare: async () => wav,
    send: async (w) => { sent.push(w); return { ok: true }; },
    prepareFailed: voiceFailed,
  });
  assert.deepEqual(out, { ok: true });
  assert.deepEqual(sent, [wav]);
});

test('prepareAndSend: the voice fails -> the voice message, nothing is sent', async () => {
  let sent = 0;
  await assert.rejects(
    prepareAndSend({
      prepare: async () => { throw new TypeError('Failed to fetch dynamically imported module'); },
      send: async () => { sent++; },
      prepareFailed: voiceFailed,
    }),
    { message: announcementFailureMessage('voice', new Error('x')) },
  );
  assert.equal(sent, 0);
});

// The message must not blame the Internet connection when it is the box that refused the upload.
test('prepareAndSend: the box refuses the upload -> the box’s message, no "Internet"', async () => {
  const err = await prepareAndSend({
    prepare: async () => wav,
    send: async () => { throw new Error('Card full'); },
    prepareFailed: voiceFailed,
  }).catch((e) => e);
  assert.equal(err.message, 'The box didn’t get the announcement: Card full');
  assert.ok(!err.message.includes('Internet'));
});

test('prepareAndSend: box unreachable -> BoxUnreachable and its sleep message', async () => {
  const unreachable = new BoxUnreachable();
  const err = await prepareAndSend({
    prepare: async () => wav,
    send: async () => { throw unreachable; },
    prepareFailed: voiceFailed,
  }).catch((e) => e);
  assert.equal(err, unreachable);
  assert.equal(err.message, ASLEEP_BANNER);
});

// The screen turned off during the upload: the message is shown as is, without "didn’t get".
test('prepareAndSend: screen off during the upload -> ScreenOff and its message, as is', async () => {
  const off = new ScreenOff();
  const err = await prepareAndSend({
    prepare: async () => wav,
    send: async () => { throw off; },
    prepareFailed: voiceFailed,
  }).catch((e) => e);
  assert.equal(err, off);
  assert.equal(err.message, SCREEN_OFF);
});

test('prepareAndSend: unreadable recording -> the message specific to recordings', async () => {
  await assert.rejects(
    prepareAndSend({
      prepare: async () => { throw new DOMException('Unable to decode audio data', 'EncodingError'); },
      send: async () => {},
      prepareFailed: () => 'This audio file couldn’t be read.',
    }),
    { message: 'This audio file couldn’t be read.' },
  );
});
