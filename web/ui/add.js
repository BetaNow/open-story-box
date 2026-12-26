// Adding stories. "Add stories" opens the MP3 picker; the files wait in "To send" (cover,
// suggested title you can edit, "Remove"); "Send to box (N)" sends them one by one, a bar each;
// each says at the end "Added to the box" or why it is not. A tracker stuck to the bottom of the
// screen says how many are done, which one is being sent and the time left. Cut (WiFi, computer or
// phone asleep): sending pauses and resumes by itself, without duplicates; "Stop" lets the current
// one finish, the others stay ready.
// Titles read from the MP3s: in fields (value) or through textContent, never as HTML.
import { $, el, icon, titleField, fitField } from '../lib/dom.js';
import { BoxUnreachable, ScreenOff } from '../lib/box.js';
import {
  formatBytes, quoted, titleTooLong, sendSummary, cleanTitle, percent, storyCount,
  NO_CARD_BANNER, TITLE_TOO_LONG, TITLE_MAX_BYTES,
} from '../lib/labels.js';
import { readId3 } from '../lib/id3.js';
import { titleFromFilename, isMp3 } from '../lib/names.js';
import { coverFromImage, coverToCanvas } from '../lib/cover.js';
import { makeAnnouncement, VOICE_DOWNLOAD_LABEL, VOICE_ENABLED } from '../lib/tts.js';
import { batchRatio, remainingSeconds, remainingLabel, deliver, storyBody } from '../lib/sending.js';

const SPARE_BYTES = 1024 * 1024;  // the box always keeps 1 MB free
const RECHECK_MS = 4000;   // paused: is the box back?
const NOTE_COMPUTER = 'A voice reads the title of each story, and the announcement is sent with it. ' +
  `The voice downloads once per visit (${VOICE_DOWNLOAD_LABEL}): allow a minute or more for the first story, ` +
  'depending on your connection.';
const NOTE_PHONE = 'For spoken announcements, open this page on a computer. Stories sent from this phone ' +
  'have no announcement (the box just beeps); you can make it later from the computer. Keep this page on ' +
  'screen while sending: if you leave it, sending pauses and resumes when you come back.';
const NOTE_NO_VOICE = 'Stories arrive without a spoken title (the box just beeps). To add one, tap the story ' +
  'and choose “Add your own announcement”. Keep this page on screen while sending.';
const CARD_FULL = 'Card full: delete some stories to make room.';
const NOT_MP3 = 'Only MP3 files can go on the box.';
const ADDED = 'Added to the box';
const NO_ANNOUNCEMENT = 'No announcement';  // as in the list
const NO_VOICE = 'Added to the box, without an announcement: the voice couldn’t be prepared.';

const sizeLabel = (bytes) => (bytes < 500000 ? 'under 1 MB' : formatBytes(bytes));

// No SD card: stops the upload (the next stories would fail the same way).
class StopSending extends Error {}
// "Stop" during a pause.
class Stopped extends Error {}

// Only reads the ID3 tag at the start of the file (it may hold a cover of several MB).
async function readTag(file) {
  const head = new Uint8Array(await file.slice(0, 10).arrayBuffer());
  if (head.length < 10 || head[0] !== 0x49 || head[1] !== 0x44 || head[2] !== 0x33) return { title: null, picture: null };
  const size = ((head[6] & 0x7f) << 21) | ((head[7] & 0x7f) << 14) | ((head[8] & 0x7f) << 7) | (head[9] & 0x7f);
  return readId3(await file.slice(0, Math.min(file.size, 10 + size + 10)).arrayBuffer());
}

let seq = 0;

// Title: the tag's, else the file name; cover: the tag's picture, cropped square and scaled to
// 240 × 240 (the format of the box's screen).
async function prepare(file) {
  const item = {
    n: ++seq, file, title: titleFromFilename(file.name), cover: null, coverUrl: null,
    state: 'ready', progress: 0, step: '', reason: '', ui: null,
    announced: false, voiceFailed: false,  // after sending: left with its announcement; voice failed
    again: false, removed: false, trace: { before: null },  // stopped before leaving; removed; see deliver
    voice: null,                           // announcement already made { title, wav }
  };
  try {
    const tag = await readTag(file);
    if (tag.title) item.title = cleanTitle(tag.title.normalize('NFC')) || item.title;
    if (tag.picture) {
      item.cover = await coverFromImage(new Blob([tag.picture.data], { type: tag.picture.mime }));
      item.coverUrl = coverToCanvas(item.cover).toDataURL();
    }
  } catch { /* no readable tag: title taken from the file name, no cover */ }
  return item;
}

// voiceOk(): the voice is made in this page (computer), known after start-up.
export function mountAdd({ link, voiceOk, reload, getInfo, refreshInfo, showMessage, awake, getTitle }) {
  const addButton = $('add');
  const input = $('add-files');
  const zone = $('pending-zone');
  const heading = $('pending-title');
  const closeButton = $('pending-close');
  const list = $('pending');
  const sendButton = $('send');
  const sendNote = $('send-note');
  const ttsNote = $('tts-note');
  const live = $('add-live');
  const track = $('sending');
  const trackCount = $('sending-count');
  const trackBar = $('sending-bar');
  const trackDetail = $('sending-detail');
  const stopButton = $('sending-stop');

  let items = [];
  let sending = false;
  let run = null;  // current upload: { batch, index, item, activeMs, since, paused, stopping, wakeUp }
  const mine = new Set();  // ids added during the visit (deliver)

  const titleOf = (item) => cleanTitle(item.title) || titleFromFilename(item.file.name);
  const waiting = (item) => item.state === 'ready' || item.state === 'error';
  const sendable = (item) => waiting(item) && !titleTooLong(cleanTitle(item.title));

  function say(text) {
    live.textContent = text;
  }

  // ---------- Choosing the files ----------
  // The picker opens during the tap (iOS requires it); the box is checked at the same time, so the
  // banner shows right away if it is asleep.
  addButton.addEventListener('click', () => {
    input.click();
    link.check();
  });

  // Files picked (button) or dropped on the page: same path.
  async function addFiles(chosen) {
    const files = chosen.filter(isMp3);
    if (files.length < chosen.length) showMessage(NOT_MP3, 'error');
    if (!files.length) return;
    const prepared = await Promise.all(files.map(prepare));
    items = items.filter((item) => item.state !== 'done').concat(prepared);
    renderList();
    say(`${storyCount(prepared.length)} to send: check the titles, then tap “Send to box”.`);
  }

  input.addEventListener('change', () => {
    const chosen = [...(input.files || [])];
    input.value = '';  // the same file can be picked again
    return addFiles(chosen);
  });

  // ---------- Dropping MP3s on the page (computer) ----------
  // No effect when "Add stories" is disabled (no card). A drag that carries no files (text, link)
  // is left to the browser.
  const dropZone = addButton.parentElement;
  const dropHint = $('drop-hint');
  const carriesFiles = (e) => !!e.dataTransfer && [...(e.dataTransfer.types || [])].includes('Files');
  let dragTimer = 0;
  const showDrop = (on) => {
    clearTimeout(dragTimer);
    dropZone.classList.toggle('dropping', on);
    dropHint.hidden = !on;
    // A cancelled drag (Escape) sends neither dragleave nor drop: without a new dragover, close.
    // With a still cursor, dragover only comes back about every 350 ms (± 200): wait 800 ms.
    if (on) dragTimer = setTimeout(() => showDrop(false), 800);
  };
  // A sheet is open (settings and software update, story, help): the page is behind.
  const blocked = () => addButton.disabled || !!document.querySelector('dialog[open]');

  function onDrag(e) {
    if (!carriesFiles(e)) return;
    e.preventDefault();  // otherwise the browser would open the file instead of the page
    if (blocked()) {
      e.dataTransfer.dropEffect = 'none';
      showDrop(false);
      return;
    }
    e.dataTransfer.dropEffect = 'copy';
    showDrop(true);
  }
  document.addEventListener('dragenter', onDrag);
  document.addEventListener('dragover', onDrag);
  document.addEventListener('dragleave', (e) => {
    if (e.relatedTarget === null) showDrop(false);  // the drag leaves the window
  });
  document.addEventListener('drop', (e) => {
    showDrop(false);
    if (!carriesFiles(e)) return;
    e.preventDefault();
    if (blocked()) return;
    const dropped = [...e.dataTransfer.files];
    if (dropped.length) addFiles(dropped);
  });

  // ---------- Drawing ----------
  // Each row is created once then updated: typing in progress is not lost when another story moves
  // forward.
  function row(item) {
    const id = 'pending-' + item.n;
    const cover = item.coverUrl
      ? el('span', { class: 'cover', 'aria-hidden': 'true' }, el('img', { src: item.coverUrl, alt: '' }))
      : el('span', { class: 'cover blank', 'aria-hidden': 'true' }, el('span', { class: 'disc unset' }));
    // A long title wraps: a text area that grows, with no line break possible.
    const field = titleField(el('textarea', {
      id: id + '-title', class: 'title-field', rows: '1', maxlength: TITLE_MAX_BYTES, autocomplete: 'off',
      autocapitalize: 'sentences', enterkeyhint: 'done', 'aria-label': 'Story title',
      'aria-describedby': `${id}-error ${id}-status`,
    }), () => field.blur());
    field.value = item.title;
    field.addEventListener('input', () => {
      item.title = field.value;
      update(item);
      renderControls();
    });
    const error = el('p', { id: id + '-error', class: 'field-error', role: 'alert' });
    const status = el('p', { id: id + '-status', class: 'pending-status' });
    const bar = el('progress', { class: 'bar', max: '1', value: '0', hidden: true });
    const remove = el('button', { type: 'button', class: 'text-button remove', text: 'Remove', onclick: () => removeItem(item) });
    const li = el('li', { class: 'pending-item' },
      cover,
      el('div', { class: 'pending-text' }, field, bar, el('div', { class: 'pending-line' }, error, status, remove)));
    item.ui = { li, field, error, status, bar, remove };
    return li;
  }

  function update(item) {
    const { li, field, error, status, bar, remove } = item.ui;
    const busy = !waiting(item);
    const title = cleanTitle(item.title) || titleFromFilename(item.file.name);
    li.dataset.state = item.state;
    field.readOnly = busy;
    // Too long: said under the field, in place of the status; text written only once (role=alert).
    const tooLong = !busy && titleTooLong(cleanTitle(item.title));
    if (tooLong) {
      field.setAttribute('aria-invalid', 'true');
      if (error.textContent !== TITLE_TOO_LONG) error.textContent = TITLE_TOO_LONG;
    } else {
      field.removeAttribute('aria-invalid');
      error.textContent = '';
    }
    // Emptied too: hidden text would still be read through aria-describedby.
    status.hidden = tooLong;
    // Added without an announcement because the voice failed: brick color, no success tick.
    const warn = item.state === 'error' || (item.state === 'done' && item.voiceFailed);
    status.className = 'pending-status' + (warn ? ' warn' : item.state === 'done' ? ' ok' : '');
    if (tooLong) status.textContent = '';
    else if (item.state === 'ready') status.textContent = (item.again ? 'Ready to send again · ' : 'Ready · ') + sizeLabel(item.file.size);
    else if (item.state === 'sending') status.textContent = item.step;
    else if (item.state === 'error') status.textContent = 'Not sent. ' + item.reason;
    else if (item.voiceFailed) status.textContent = NO_VOICE;
    else {
      // Without an announcement, "No announcement" stays under the tick, as in the list.
      status.replaceChildren(icon('check'), el('span', {},
        el('span', { text: ADDED }),
        !item.announced && el('span', { class: 'flag', text: NO_ANNOUNCEMENT })));
    }
    bar.hidden = item.state !== 'sending';
    bar.value = item.progress;
    bar.setAttribute('aria-label', 'Sending ' + quoted(title));
    if (busy && document.activeElement === remove) field.focus();  // "Remove" is about to disappear
    remove.hidden = busy;
    remove.setAttribute('aria-label', 'Remove ' + quoted(title));
    fitField(field);
  }

  // A step of the upload: only the text changes (and the bar while sending).
  function step(item, text) {
    item.step = text;
    item.ui.status.textContent = text;
    item.ui.bar.value = item.progress;
    renderTrack();
  }

  // Tracker stuck to the bottom of the screen, and a reminder in the tab ("12/39").
  function renderTrack() {
    track.hidden = !run;
    document.body.classList.toggle('sending', Boolean(run));
    if (!run) {
      document.title = getTitle();
      return;
    }
    const { batch, index, item, paused, stopping } = run;
    // Removed or failed: it does not count in what is sent; removed, not at all.
    const sizes = batch.map((i) => (i.removed || i.state === 'error' ? 0 : i.file.size));
    const present = batch.filter((i) => !i.removed).length;
    const number = batch.slice(0, index + 1).filter((i) => !i.removed).length;
    const place = `${number} of ${present}`;
    const ratio = batchRatio(sizes, index, item ? item.progress : 0);
    const active = run.activeMs + (paused ? 0 : performance.now() - run.since);
    const left = remainingLabel(remainingSeconds(active / 1000, ratio));
    trackCount.textContent = (paused ? 'Paused: ' : 'Sending: ') + place;
    trackBar.value = ratio;
    trackDetail.textContent = paused
      ? 'The box stopped answering. Sending will resume by itself as soon as it’s back.'
      : quoted(item ? titleOf(item) : '…') + (left ? ' · ' + left : '');
    stopButton.disabled = stopping;
    stopButton.textContent = stopping ? 'Stopping after this one…' : 'Stop';
    document.title = `${paused ? 'Paused' : `${number}/${present}`} · ${getTitle()}`;
    document.body.style.setProperty('--track-height', track.offsetHeight + 'px');
  }

  stopButton.addEventListener('click', () => {
    if (!run) return;
    run.stopping = true;
    if (run.wakeUp) run.wakeUp();
    renderTrack();
  });

  // New rows added, removed rows taken out; the others stay in place.
  function renderList() {
    zone.hidden = items.length === 0;
    const rows = items.map((item) => (item.ui ? item.ui.li : row(item)));
    for (const li of [...list.children]) if (!rows.includes(li)) li.remove();
    rows.forEach((li, i) => {
      if (list.children[i] !== li) list.insertBefore(li, list.children[i] || null);
    });
    items.forEach(update);
    renderControls();
  }

  function renderControls() {
    const left = items.filter(waiting);
    const count = left.filter(sendable).length;
    const finished = !sending && left.length === 0;
    zone.hidden = items.length === 0;
    heading.textContent = finished ? 'Sending complete' : 'To send';
    closeButton.hidden = !finished;
    sendButton.hidden = finished;
    if (sending) {
      sendButton.textContent = 'Sending…';
      sendButton.setAttribute('aria-disabled', 'true');
      sendButton.disabled = false;
    } else {
      sendButton.textContent = `Send to box (${count})`;
      sendButton.removeAttribute('aria-disabled');
      sendButton.disabled = count === 0;  // titles too long: the field says why
    }
    sendNote.hidden = !sending;
    ttsNote.textContent = !VOICE_ENABLED ? NOTE_NO_VOICE : voiceOk() ? NOTE_COMPUTER : NOTE_PHONE;
    ttsNote.hidden = finished;
  }

  // Focus goes to the neighboring story, else to "Add stories".
  function removeItem(item) {
    if (!waiting(item)) return;
    const index = items.indexOf(item);
    items = items.filter((x) => x !== item);
    item.removed = true;
    renderList();
    renderTrack();
    const next = items[index] || items[index - 1];
    const target = next ? (next.ui.remove.hidden ? next.ui.field : next.ui.remove) : addButton;
    target.focus();
    say('Removed: ' + quoted(cleanTitle(item.title) || titleFromFilename(item.file.name)) + '.');
  }

  closeButton.addEventListener('click', () => {
    items = items.filter(waiting);
    renderList();
    addButton.focus();
  });

  // ---------- Sending ----------
  // Free space read just before each file (the card banner follows too). A sleeping box stops
  // everything; another read error lets it through with the last info.
  async function freshInfo() {
    try {
      return await refreshInfo();
    } catch (err) {
      if (err instanceof BoxUnreachable) throw err;
      return getInfo();
    }
  }

  async function sendOne(item) {
    const info = await freshInfo();
    if (info && info.sdOk === false) throw new StopSending(NO_CARD_BANNER);
    if (info && Number.isFinite(info.freeBytes) && item.file.size + SPARE_BYTES > info.freeBytes) {
      throw new Error(CARD_FULL);
    }
    const title = titleOf(item);
    item.announced = false;
    item.voiceFailed = false;
    if (voiceOk()) {
      step(item, 'Making the announcement…');
      try {
        if (!item.voice || item.voice.title !== title) {
          item.voice = { title, wav: await makeAnnouncement(title, (p) => step(item, 'Preparing the voice: ' + percent(p))) };
        }
        item.announced = true;
      } catch {
        item.voiceFailed = true;  // the voice could not be prepared (Internet?): send without it
      }
    }
    step(item, 'Sending to the box…');
    const body = storyBody({ title, audio: item.file, announcement: item.announced ? item.voice.wav : null, cover: item.cover });
    return link.upload('/api/stories/raw', body, (p) => {
      item.progress = p;
      step(item, 'Sending to the box: ' + percent(p));
    });
  }

  // Cut: wait for the box to answer again. "Stop" ends the wait.
  async function pause(item) {
    run.activeMs += performance.now() - run.since;
    run.paused = true;
    item.progress = 0;
    step(item, 'Paused: the box stopped answering…');
    say('Sending paused: the box stopped answering. It will resume by itself.');
    const stopped = new Promise((resolve) => { run.wakeUp = () => resolve(true); });
    const later = () => new Promise((resolve) => { setTimeout(resolve, RECHECK_MS); });
    while (!run.stopping && (await Promise.race([link.check(), stopped])) !== true) {
      await Promise.race([later(), stopped]);
    }
    run.wakeUp = null;
    run.paused = false;
    run.since = performance.now();
    if (run.stopping) throw new Stopped();
    step(item, 'Resuming…');
    say('Sending resumed.');
  }

  // The box says the card is full (507) without a fix: the page gives it.
  const reasonFor = (err) => (err.status === 507 ? CARD_FULL : err.message);

  async function sendAll() {
    const batch = items.filter(sendable);
    if (!batch.length) return;
    sending = true;
    awake.start();  // during the click, else the browser refuses it
    run = { batch, index: 0, item: null, activeMs: 0, since: performance.now(),
      paused: false, stopping: false, wakeUp: null };
    renderControls();
    say(`Sending ${storyCount(batch.length)}. Keep this page open.`);
    const known = { ids: null, mine };  // stories already on the box (deliver reads and updates them)
    let added = 0;
    let noVoice = 0;  // added without an announcement because the voice failed
    let focused = false;
    let stop = '';    // 'asked' | 'card': the upload stops, the next ones stay ready
    try {
      for (const [index, item] of batch.entries()) {
        if (run.stopping) { stop = 'asked'; break; }
        run.index = index;
        if (!items.includes(item) || !sendable(item)) continue;  // removed, or title lengthened meanwhile
        run.item = item;
        item.state = 'sending';
        item.again = false;
        item.progress = 0;
        item.step = 'Sending to the box…';
        update(item);
        renderTrack();
        const title = quoted(titleOf(item));
        try {
          await deliver({
            send: () => sendOne(item),
            list: () => link.request('/api/stories'),
            pause: () => pause(item),
            isCut: (err) => err instanceof BoxUnreachable || err instanceof ScreenOff,
            known,
            trace: item.trace,
            size: item.file.size,
          });
          item.state = 'done';
          item.voice = null;
          added++;
          if (item.voiceFailed) noVoice++;
          say(`${title}: added to the box` + (item.voiceFailed ? ', without an announcement: the voice couldn’t be prepared.'
            : item.announced ? '.' : ', without an announcement.'));
        } catch (err) {
          if (err instanceof Stopped) {
            item.state = 'ready';
            item.again = true;
            stop = 'asked';
          } else {
            item.state = 'error';
            item.reason = reasonFor(err);
            if (err instanceof StopSending) stop = 'card';
            say(`${title}: not sent. ${item.reason}`);
          }
        }
        update(item);
        if (stop) break;
      }
    } finally {
      focused = [sendButton, stopButton, document.body].includes(document.activeElement);
      awake.stop();
      sending = false;
      run = null;
      renderTrack();
    }
    renderControls();
    if (focused) (sendButton.hidden ? closeButton : sendButton).focus();
    // Stopped: those that can be sent again (a title too long has its reason under it);
    // otherwise those with a reason under their title.
    const left = items.filter((item) => (stop ? sendable(item) : item.state === 'error' || (waiting(item) && !sendable(item)))).length;
    const text = sendSummary({ added, left, stop, noVoice });
    if (text) showMessage(text, (left && stop !== 'asked') || noVoice ? 'error' : 'info');
    await reload().catch(() => {});  // the list grows
  }

  sendButton.addEventListener('click', () => {
    if (!sending) sendAll();
  });

  // Leaving the page would stop the current upload.
  window.addEventListener('beforeunload', (e) => {
    if (!sending) return;
    e.preventDefault();
    e.returnValue = '';
  });

  // Another width (rotation, window) changes the number of lines of a title.
  window.addEventListener('resize', () => {
    for (const item of items) if (item.ui) fitField(item.ui.field);
  });

}
