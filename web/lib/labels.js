// Labels and small rules of the parents' page (pure functions, no display).

// A title typed or read from an MP3: spaces, tabs and line breaks reduced to one space.
export function cleanTitle(text) {
  return String(text).replace(/\s+/g, ' ').trim();
}

// 0.456 -> "46%" (progress of a preparation or an upload).
export function percent(p) {
  return Math.round(p * 100) + '%';
}

// 1 -> "1 story"; 3 -> "3 stories".
export function storyCount(n) {
  return n === 1 ? '1 story' : `${n} stories`;
}

// 15e9 -> "15 GB"; 1.5e6 -> "1.5 MB"; 42.4e6 -> "42 MB"; not a finite value -> "…".
export function formatBytes(n) {
  if (!Number.isFinite(n)) return '…';
  const format = (value, digits) => value.toLocaleString('en-US', { maximumFractionDigits: digits });
  if (n >= 1e9) return format(n / 1e9, 1) + ' GB';
  return format(n / 1e6, n < 1e7 ? 1 : 0) + ' MB';
}

export function countLabel(n) {
  return n === 0 ? 'No stories' : storyCount(n);
}

// index 0 -> "#1"
export function storyMeta(story, index) {
  return `#${index + 1} · ${story.hasAnnouncement ? 'announcement ready' : 'no announcement'}`;
}

// The gesture that turns on the box's WiFi, off by default (same words as the screen and manual).
export const WIFI_GESTURE = 'press ● once, then hold ● for 5 seconds';

// state: 'connecting' | 'awake' (the box answers) | 'maybe-asleep' (25 min without an exchange,
// its WiFi may have turned off) | 'asleep' (it no longer answers: WiFi off, most of the time)
export function statusText(state, count) {
  switch (state) {
    case 'awake': return 'Box connected · ' + countLabel(count);
    case 'maybe-asleep': return 'The box’s WiFi may have turned off';
    case 'asleep': return 'Box WiFi is off';
    default: return 'Connecting to the box…';
  }
}

// The stored view if valid, else grid on a computer and list on a phone.
export function initialView(stored, computer) {
  if (stored === 'grid' || stored === 'list') return stored;
  return computer ? 'grid' : 'list';
}

// New list with the item swapped with its neighbor; null out of bounds.
export function moveId(ids, index, delta) {
  const target = index + delta;
  if (index < 0 || index >= ids.length || target < 0 || target >= ids.length) return null;
  const next = ids.slice();
  [next[index], next[target]] = [next[target], next[index]];
  return next;
}

// Order on screen (while reordering) and a new list from the box: the local order for known
// stories (described as the box describes them), new ones at the end in the box's order, missing
// ones removed. The result is always a permutation of `next`.
export function mergeOrder(local, next) {
  const byId = new Map(next.map((s) => [s.id, s]));
  const kept = local.filter((s) => byId.has(s.id)).map((s) => byId.get(s.id));
  const known = new Set(kept.map((s) => s.id));
  return kept.concat(next.filter((s) => !known.has(s.id)));
}

// Reorder: the order was not accepted even after reloading the list; the screen went back to the
// box's order. (The box's own text, "reload the page", would cut an upload in progress.)
export const ORDER_NOT_SAVED = 'The order couldn’t be saved, so the list shows the box’s order. Try again.';

// Longer than `max` bytes in UTF-8, outer spaces not counted.
export function tooManyBytes(text, max) {
  return new TextEncoder().encode(String(text).trim()).length > max;
}

// The box keeps 120 bytes of title (UTF-8): an accent takes 2, an emoji 4. This is also the
// maxlength of the title fields (120 characters): titleTooLong covers the rest.
export const TITLE_MAX_BYTES = 120;
export const TITLE_TOO_LONG = 'Title too long.';

export function titleTooLong(text) {
  return tooManyBytes(text, TITLE_MAX_BYTES);
}

// Heading and tab title of the page, from the name set in the settings. Plain text only.
export function pageTitle(name) {
  const clean = String(name ?? '').trim();
  return clean ? `${clean}’s stories` : 'Story Box';
}

// Result of an upload. added: stories added; left: stories still in "To send"; stop: the upload
// stopped because the parent asked ('asked') or for lack of a card ('card'), the next ones wait
// with no reason written under their title; noVoice: stories added without an announcement because
// the voice could not be prepared.
export function sendSummary({ added, left, stop, noVoice = 0 }) {
  const parts = [];
  if (added) {
    const done = storyCount(added) + ' added to the box';
    if (!noVoice) {
      parts.push(done + '.');
    } else {
      parts.push(done + (noVoice < added ? `, ${noVoice} of them` : ',') +
        ' without an announcement: the voice couldn’t be prepared. ' +
        'Check the computer’s Internet connection, then tap ' +
        (noVoice === 1 ? 'the story and “Make announcement”.' : '“Select”, “More actions” and “Make announcements”.'));
    }
  }
  if (left && stop === 'asked') {
    parts.push('Sending stopped: ' + (left === 1 ? 'the remaining story is' : `the ${left} remaining stories are`) +
      ' waiting in “To send”.');
  } else if (left && stop === 'card') {
    parts.push('SD card not found in the box: ' + (left === 1 ? 'the story is' : `${left} stories are`) +
      ' waiting in “To send”.');
  } else if (left) {
    parts.push(left === 1
      ? '1 story wasn’t sent: the reason is under its title.'
      : `${left} stories weren’t sent: the reason is under each title.`);
  }
  return parts.join(' ');
}

// stage: 'voice' | 'upload'
export function announcementFailureMessage(stage, err) {
  if (stage === 'voice') {
    return 'The voice couldn’t be prepared. Check the computer’s Internet connection, then try again.';
  }
  return 'The box didn’t get the announcement: ' + err.message;
}

// The title between curly quotes.
export function quoted(title) {
  return '“' + title + '”';
}

// Actions of a story's sheet, in order. The voice is only made on the computer; "Play" stays
// visible but greyed out without an announcement.
export function storyActions(story, voiceOk) {
  const actions = [
    { key: 'listen', label: 'Play announcement', disabled: !story.hasAnnouncement },
    { key: 'rename', label: 'Rename' },
    { key: 'cover', label: 'Change cover' },
  ];
  if (voiceOk) actions.push({ key: 'voice', label: story.hasAnnouncement ? 'Remake announcement' : 'Make announcement' });
  actions.push(
    { key: 'memo', label: story.hasAnnouncement ? 'Replace with your own announcement' : 'Add your own announcement' },
    { key: 'delete', label: 'Delete', danger: true },
  );
  return actions;
}

export function coverSavedMessage(title) {
  return 'New cover for ' + quoted(title) + '.';
}

export const IMAGE_UNREADABLE = 'This picture couldn’t be read. Choose a JPEG or PNG photo.';

// Change cover: what the preview shows, read by screen readers. ('🦉', 'blue') -> "Preview: 🦉 on
// blue background"; without emoji -> "Preview: blue background"; photo -> "Preview: photo".
export function previewLabel(symbol, colorName, isPhoto) {
  if (isPhoto) return 'Preview: photo';
  return symbol ? `Preview: ${symbol} on ${colorName} background` : `Preview: ${colorName} background`;
}

export const PHOTO_CHOSEN = 'Photo selected.';

export function deleteQuestion(title) {
  return 'Delete ' + quoted(title) + ' from the box?';
}

// After a rename, the announcement still says the old title: say how to redo it. voiceEnabled
// false: there is no built-in voice on any device.
export function renamedMessage(hasAnnouncement, voiceOk, voiceEnabled = true) {
  if (!hasAnnouncement) return 'Title saved.';
  const old = 'Title saved. The announcement still says the old title: ';
  if (voiceOk) return old + 'remake it below.';
  return old + (voiceEnabled
    ? 'replace it with your own recording, or remake it from the computer.'
    : 'replace it with your own recording.');
}

// "With the box on": asleep, the box is first woken by pressing ●.
export const ASLEEP_BANNER = `The box’s WiFi is off. With the box on, ${WIFI_GESTURE}.`;

// Refusal from the box without its own message: the problem and the fix (not "Error 500").
export function boxErrorMessage(status) {
  return `The box couldn’t do that (error ${status}). Try again in a moment.`;
}

// How long a message stays at the bottom of the screen: 5 s, plus 0.3 s per word beyond 8 (12 s at
// most); an error stays at least 9 s. A "word" holds a letter or a digit (not ":" or "●").
export function messageDuration(text, kind = 'info') {
  const words = String(text).split(/\s+/).filter((w) => /[\p{L}\p{N}]/u.test(w)).length;
  const ms = Math.min(12000, 5000 + 300 * Math.max(0, words - 8));
  return kind === 'error' ? Math.max(9000, ms) : ms;
}

// Upload stopped by the browser (page sent to the background, connection cut on this side).
export const UPLOAD_ABORTED = 'Sending was interrupted. Try again.';

// Upload that died while the page was hidden (locked iPhone, sleeping Mac), with the box still
// answering: it is not its WiFi that turned off.
export const SCREEN_OFF = 'Sending stopped when the screen turned off. Keep the screen on, then send again.';

// Banner, empty list and reason for the disabled "Add stories" button when /api/info says
// sdOk: false.
export const NO_CARD_BANNER = 'SD card not found in the box.';

// ---------- Settings and info (gear button) ----------
// Battery: "76%", or "unknown" when the box does not measure it (negative value).
export function batteryLabel(battery) {
  return Number.isFinite(battery) && battery >= 0 ? `${battery}%` : 'unknown';
}

// Free space: "12 GB of 15 GB"; without an SD card, the line says so (no silent dash).
export const NO_CARD_SPACE = 'SD card not found in the box';
export function spaceLabel(info) {
  if (info.sdOk === false) return NO_CARD_SPACE;
  return `${formatBytes(info.freeBytes)} of ${formatBytes(info.totalBytes)}`;
}

// Maximum volume: "60%" (shown and read by screen readers).
export function volumeLabel(pct) {
  return `${pct}%`;
}

// The volume could not be read: said in the panel, under the greyed-out slider. It is asked for
// again every time the settings open.
export function volumeUnavailable(asleep, message) {
  return asleep
    ? `Volume unavailable: the box’s WiFi is off. With the box on, ${WIFI_GESTURE}. Then open the settings again.`
    : 'Volume unavailable. ' + message;
}

// End of the update: the new version, and the old one if it changed.
export function updatedMessage(version, before) {
  return `The box restarted (version ${version}${before && before !== version ? `, was ${before}` : ''}).`;
}
