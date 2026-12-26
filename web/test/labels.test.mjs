import test from 'node:test';
import assert from 'node:assert/strict';
import {
  formatBytes, countLabel, storyMeta, statusText, initialView,
  moveId, announcementFailureMessage, ASLEEP_BANNER, NO_CARD_BANNER, WIFI_GESTURE,
  quoted, storyActions, deleteQuestion, renamedMessage,
  titleTooLong, TITLE_TOO_LONG, mergeOrder, sendSummary,
  batteryLabel, spaceLabel, NO_CARD_SPACE, volumeLabel, updatedMessage,
  cleanTitle, percent, storyCount, TITLE_MAX_BYTES, messageDuration, boxErrorMessage, volumeUnavailable,
  SCREEN_OFF, coverSavedMessage, IMAGE_UNREADABLE, previewLabel, PHOTO_CHOSEN, pageTitle,
} from '../lib/labels.js';

test('formatBytes: giga, mega, decimal point and non-finite value', () => {
  assert.equal(formatBytes(15e9), '15 GB');
  assert.equal(formatBytes(15.6e9), '15.6 GB');
  assert.equal(formatBytes(1.5e6), '1.5 MB');
  assert.equal(formatBytes(4.2e6), '4.2 MB');
  assert.equal(formatBytes(42.4e6), '42 MB');
  assert.equal(formatBytes(NaN), '…');
});

test('countLabel: none, one, several stories', () => {
  assert.equal(countLabel(0), 'No stories');
  assert.equal(countLabel(1), '1 story');
  assert.equal(countLabel(5), '5 stories');
});

test('storyMeta: number and announcement state', () => {
  assert.equal(storyMeta({ hasAnnouncement: true }, 1), '#2 · announcement ready');
  assert.equal(storyMeta({ hasAnnouncement: false }, 1), '#2 · no announcement');
  assert.equal(storyMeta({ hasAnnouncement: false }, 0), '#1 · no announcement');
});

test('statusText: the four states of the box', () => {
  assert.equal(statusText('connecting', 0), 'Connecting to the box…');
  assert.equal(statusText('awake', 5), 'Box connected · 5 stories');
  assert.equal(statusText('maybe-asleep', 5), 'The box’s WiFi may have turned off');
  assert.equal(statusText('asleep', 5), 'Box WiFi is off');
});

test('initialView: the stored value, else by device', () => {
  assert.equal(initialView('pile', true), 'grid');
  assert.equal(initialView(null, false), 'list');
  assert.equal(initialView('list', true), 'list');
  assert.equal(initialView('grid', false), 'grid');
});

test('moveId: swap, limits and no mutation', () => {
  const ids = ['a', 'b', 'c'];
  assert.equal(moveId(ids, 0, -1), null);
  assert.equal(moveId(ids, 2, 1), null);
  assert.deepEqual(moveId(ids, 1, -1), ['b', 'a', 'c']);
  assert.deepEqual(ids, ['a', 'b', 'c']);
});

test('announcementFailureMessage: voice or upload', () => {
  assert.equal(
    announcementFailureMessage('voice', new Error('x')),
    'The voice couldn’t be prepared. Check the computer’s Internet connection, then try again.',
  );
  const up = announcementFailureMessage('upload', new Error('Card full'));
  assert.equal(up, 'The box didn’t get the announcement: Card full');
  assert.ok(!up.includes('Internet'));
});

test('ASLEEP_BANNER and the WiFi gesture', () => {
  assert.equal(WIFI_GESTURE, 'press ● once, then hold ● for 5 seconds');
  assert.equal(ASLEEP_BANNER, 'The box’s WiFi is off. With the box on, press ● once, then hold ● for 5 seconds.');
  assert.equal(NO_CARD_BANNER, 'SD card not found in the box.');
});

test('quoted and deleteQuestion: curly quotes', () => {
  assert.equal(quoted('The wolf'), '“The wolf”');
  assert.equal(deleteQuestion('The wolf'), 'Delete “The wolf” from the box?');
});

test('storyActions: order, "Play" greyed out without an announcement, voice on the computer only', () => {
  const keys = (list) => list.map((a) => a.key);
  const computer = storyActions({ hasAnnouncement: true }, true);
  assert.deepEqual(keys(computer), ['listen', 'rename', 'cover', 'voice', 'memo', 'delete']);
  assert.equal(computer[0].disabled, false);
  assert.equal(computer[3].label, 'Remake announcement');
  assert.equal(computer[5].danger, true);

  const fresh = storyActions({ hasAnnouncement: false }, true);
  assert.equal(fresh[0].disabled, true);
  assert.equal(fresh[3].label, 'Make announcement');

  assert.deepEqual(keys(storyActions({ hasAnnouncement: false }, false)), ['listen', 'rename', 'cover', 'memo', 'delete']);
  assert.equal(computer[2].label, 'Change cover');
});

test('storyActions: your own recording is offered as new or as a replacement', () => {
  const memo = (hasAnnouncement) => storyActions({ hasAnnouncement }, false).find((a) => a.key === 'memo').label;
  assert.equal(memo(false), 'Add your own announcement');
  assert.equal(memo(true), 'Replace with your own announcement');
});

test('cover: success message and unreadable image', () => {
  assert.equal(coverSavedMessage('The wolf'), 'New cover for “The wolf”.');
  assert.equal(IMAGE_UNREADABLE, 'This picture couldn’t be read. Choose a JPEG or PNG photo.');
});

test('renamedMessage: the old announcement is pointed out, with the right fix', () => {
  assert.equal(renamedMessage(false, true), 'Title saved.');
  assert.match(renamedMessage(true, true), /old title: remake it below\.$/);
  assert.match(renamedMessage(true, false), /your own recording, or remake it from the computer\.$/);
});

test('renamedMessage without the built-in voice: no mention of another device', () => {
  assert.equal(renamedMessage(true, false, false),
    'Title saved. The announcement still says the old title: replace it with your own recording.');
  assert.equal(renamedMessage(false, false, false), 'Title saved.');
});

test('titleTooLong: more than 120 UTF-8 bytes, outer spaces not counted', () => {
  assert.equal(titleTooLong('a'.repeat(120)), false);
  assert.equal(titleTooLong('a'.repeat(121)), true);
  assert.equal(titleTooLong('é'.repeat(60)), false);         // 120 bytes  // check-release: allow
  assert.equal(titleTooLong('é'.repeat(61)), true);          // 61 characters, 122 bytes  // check-release: allow
  assert.equal(titleTooLong('🐺'.repeat(30)), false);        // 120 bytes
  assert.equal(titleTooLong('🐺'.repeat(30) + 'a'), true);
  assert.equal(titleTooLong('  ' + 'a'.repeat(120) + ' \n'), false);
  assert.equal(titleTooLong(''), false);
  assert.equal(TITLE_TOO_LONG, 'Title too long.');
});

test('mergeOrder: local order kept, new ones at the end in the box’s order, missing ones removed', () => {
  const s = (id, title = id) => ({ id, title });
  const local = [s('c'), s('a'), s('b')];

  // Same set: the local order, with the stories as the box describes them.
  const fresh = [s('a', 'A renamed'), s('b'), s('c')];
  const same = mergeOrder(local, fresh);
  assert.deepEqual(same.map((x) => x.id), ['c', 'a', 'b']);
  assert.equal(same[1], fresh[0]);

  // b deleted, d and e added: a valid permutation of the box's list.
  const next = [s('a'), s('d'), s('c'), s('e')];
  const merged = mergeOrder(local, next);
  assert.deepEqual(merged.map((x) => x.id), ['c', 'a', 'd', 'e']);
  assert.deepEqual([...merged.map((x) => x.id)].sort(), next.map((x) => x.id).sort());

  assert.deepEqual(local.map((x) => x.id), ['c', 'a', 'b']);  // nothing is modified
  assert.deepEqual(mergeOrder([], next).map((x) => x.id), ['a', 'd', 'c', 'e']);
});

test('sendSummary: the result of an upload, with the fix when some are left', () => {
  assert.equal(sendSummary({ added: 1, left: 0, stop: '' }), '1 story added to the box.');
  assert.equal(sendSummary({ added: 3, left: 0, stop: '' }), '3 stories added to the box.');
  assert.equal(sendSummary({ added: 0, left: 0, stop: '' }), '');
  assert.equal(
    sendSummary({ added: 1, left: 2, stop: 'asked' }),
    '1 story added to the box. Sending stopped: the 2 remaining stories are waiting in “To send”.',
  );
  assert.equal(
    sendSummary({ added: 0, left: 1, stop: 'asked' }),
    'Sending stopped: the remaining story is waiting in “To send”.',
  );
  // No card: the next ones have no reason under their title, they wait.
  assert.equal(
    sendSummary({ added: 0, left: 2, stop: 'card' }),
    'SD card not found in the box: 2 stories are waiting in “To send”.',
  );
  assert.equal(
    sendSummary({ added: 1, left: 1, stop: 'card' }),
    '1 story added to the box. SD card not found in the box: the story is waiting in “To send”.',
  );
  assert.equal(
    sendSummary({ added: 2, left: 1, stop: '' }),
    '2 stories added to the box. 1 story wasn’t sent: the reason is under its title.',
  );
  assert.equal(
    sendSummary({ added: 0, left: 2, stop: '' }),
    '2 stories weren’t sent: the reason is under each title.',
  );
});

test('sendSummary: stories sent without an announcement (voice unavailable), with the fix', () => {
  const fix1 = 'Check the computer’s Internet connection, then tap the story and “Make announcement”.';
  const fixN = 'Check the computer’s Internet connection, then tap “Select”, “More actions” and “Make announcements”.';
  assert.equal(
    sendSummary({ added: 1, left: 0, stop: '', noVoice: 1 }),
    '1 story added to the box, without an announcement: the voice couldn’t be prepared. ' + fix1,
  );
  assert.equal(
    sendSummary({ added: 3, left: 0, stop: '', noVoice: 1 }),
    '3 stories added to the box, 1 of them without an announcement: the voice couldn’t be prepared. ' + fix1,
  );
  assert.equal(
    sendSummary({ added: 3, left: 0, stop: '', noVoice: 2 }),
    '3 stories added to the box, 2 of them without an announcement: the voice couldn’t be prepared. ' + fixN,
  );
  assert.equal(
    sendSummary({ added: 2, left: 0, stop: '', noVoice: 2 }),
    '2 stories added to the box, without an announcement: the voice couldn’t be prepared. ' + fixN,
  );
  assert.equal(
    sendSummary({ added: 2, left: 1, stop: 'asked', noVoice: 1 }),
    '2 stories added to the box, 1 of them without an announcement: the voice couldn’t be prepared. ' + fix1 +
    ' Sending stopped: the remaining story is waiting in “To send”.',
  );
  // Without the count (or 0): the usual result.
  assert.equal(sendSummary({ added: 2, left: 0, stop: '', noVoice: 0 }), '2 stories added to the box.');
});

// Locked iPhone (or sleeping Mac) during an upload: the page says so, not "WiFi off".
test('SCREEN_OFF: the screen turned off, and the fix', () => {
  assert.equal(SCREEN_OFF, 'Sending stopped when the screen turned off. Keep the screen on, then send again.');
});

test('cleanTitle, percent, storyCount: small shared labels', () => {
  assert.equal(cleanTitle('  The  wolf\n and\tthe lamb  '), 'The wolf and the lamb');
  assert.equal(cleanTitle(''), '');
  assert.equal(percent(0), '0%');
  assert.equal(percent(0.456), '46%');
  assert.equal(percent(1), '100%');
  assert.equal(storyCount(1), '1 story');
  assert.equal(storyCount(3), '3 stories');
  assert.equal(TITLE_MAX_BYTES, 120);
});

test('messageDuration: 5 s, then 0.3 s per word beyond 8, 12 s at most; an error stays at least 9 s', () => {
  const words = (n) => Array(n).fill('word').join(' ');
  assert.equal(messageDuration('Title saved.', 'info'), 5000);
  assert.equal(messageDuration(words(8), 'info'), 5000);
  assert.equal(messageDuration(words(9), 'info'), 5300);
  assert.equal(messageDuration(words(20), 'info'), 8600);
  assert.equal(messageDuration(words(60), 'info'), 12000);
  // Punctuation alone (":", "●") does not count as a word.
  assert.equal(messageDuration(words(8) + ' : ● —', 'info'), 5000);
  // The advice after a rename (21 words) stays 8.9 s.
  assert.equal(messageDuration('Title saved. The announcement still says the old title: replace it with your own recording, or remake it from the computer.'), 8900);
  assert.equal(messageDuration('Card full.', 'error'), 9000);
  assert.equal(messageDuration(words(20), 'error'), 9000);
  assert.equal(messageDuration(words(30), 'error'), 11600);
  assert.equal(messageDuration(words(60), 'error'), 12000);
});

test('boxErrorMessage: the problem and the fix, with the box’s code', () => {
  assert.equal(boxErrorMessage(500), 'The box couldn’t do that (error 500). Try again in a moment.');
  assert.equal(boxErrorMessage(404), 'The box couldn’t do that (error 404). Try again in a moment.');
});

test('volumeUnavailable: why the slider is greyed out, and how to try again', () => {
  assert.equal(volumeUnavailable(true, ''),
    'Volume unavailable: the box’s WiFi is off. With the box on, press ● once, then hold ● for 5 seconds. Then open the settings again.');
  assert.equal(volumeUnavailable(false, 'The box couldn’t do that (error 500). Try again in a moment.'),
    'Volume unavailable. The box couldn’t do that (error 500). Try again in a moment.');
});

test('batteryLabel: percentage, or "unknown" when the box does not measure it', () => {
  assert.equal(batteryLabel(76), '76%');
  assert.equal(batteryLabel(0), '0%');
  assert.equal(batteryLabel(-1), 'unknown');
  assert.equal(batteryLabel(undefined), 'unknown');
});

test('spaceLabel: "X of Y", or the missing SD card', () => {
  assert.equal(spaceLabel({ sdOk: true, freeBytes: 12e9, totalBytes: 15e9 }), '12 GB of 15 GB');
  assert.equal(spaceLabel({ sdOk: false, freeBytes: 0, totalBytes: 0 }), NO_CARD_SPACE);
  assert.equal(NO_CARD_SPACE, 'SD card not found in the box');
});

test('volumeLabel and updatedMessage', () => {
  assert.equal(volumeLabel(60), '60%');
  assert.equal(updatedMessage('1.2.0', '1.1.0'), 'The box restarted (version 1.2.0, was 1.1.0).');
  assert.equal(updatedMessage('1.2.0', '1.2.0'), 'The box restarted (version 1.2.0).');
  assert.equal(updatedMessage('1.2.0', undefined), 'The box restarted (version 1.2.0).');
});

test('previewLabel: emoji on a color, color alone, photo', () => {
  assert.equal(previewLabel('🦉', 'blue', false), 'Preview: 🦉 on blue background');
  assert.equal(previewLabel('', 'red', false), 'Preview: red background');
  assert.equal(previewLabel('🦉', 'blue', true), 'Preview: photo');
  assert.equal(PHOTO_CHOSEN, 'Photo selected.');
});

test('pageTitle: the name of the child, or Story Box', () => {
  assert.equal(pageTitle(''), 'Story Box');
  assert.equal(pageTitle('   '), 'Story Box');
  assert.equal(pageTitle(undefined), 'Story Box');
  assert.equal(pageTitle('Léa'), 'Léa’s stories');  // check-release: allow
  assert.equal(pageTitle('James'), 'James’s stories');
  assert.equal(pageTitle("O'Neil"), "O'Neil’s stories");
  assert.equal(pageTitle('<b>x</b>'), '<b>x</b>’s stories');
});
