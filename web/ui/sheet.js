// A story's action sheet: it rises from the bottom on a phone and opens in the center on a
// computer. Play the announcement, rename, change the cover, make or replace the announcement,
// delete (confirmed in the sheet). Escape, "Close" or a tap beside it closes it; focus then goes
// back to the story.
// All text coming from the box is inserted with textContent (el(…, { text })).
import { $, el, icon, titleField, fitField } from '../lib/dom.js';
import {
  storyMeta, storyActions, quoted, deleteQuestion, renamedMessage, announcementFailureMessage, titleTooLong,
  cleanTitle, percent, coverSavedMessage, ASLEEP_BANNER, TITLE_TOO_LONG, TITLE_MAX_BYTES,
} from '../lib/labels.js';
import { prepareAndSend } from '../lib/announcement.js';
import { audioFileToWav, makeAnnouncement, VOICE_DOWNLOAD_LABEL, VOICE_ENABLED } from '../lib/tts.js';
import { coverEditor } from './cover-editor.js';

const MEMO_SECONDS = 20;
const VOICE_NOTE = `The voice downloads once per visit (${VOICE_DOWNLOAD_LABEL}).`;
const MEMO_UNREADABLE = 'This audio file couldn’t be read. Choose a voice memo or an MP3 file.';
const LISTEN_FAILED = 'The announcement couldn’t be played.';
const EMPTY_TITLE = 'Type a title.';

const ICONS = { listen: 'play', rename: 'pencil', cover: 'image', voice: 'wave', memo: 'mic', delete: 'trash' };
const HINTS = {
  voice: 'A voice reads the title',
  memo: `Record yourself saying the title, then choose the file. ${MEMO_SECONDS} seconds at most.`,
};

const storyPath = (id) => '/api/stories/' + encodeURIComponent(id);

// Text changed only if different: role=alert announces it once, not on each keystroke.
function showFieldError(input, error, text) {
  input.setAttribute('aria-invalid', 'true');
  if (error.textContent !== text) error.textContent = text;
}

// voiceOk(): the voice is made in this page (computer), known after start-up. cover(story): the
// list's cover (same cache); forgetCover(id) drops it from there.
export function mountSheet({ link, voiceOk, reload, showMessage, cover, forgetCover }) {
  const dialog = $('sheet');
  // The message region moves into the open sheet: only this container is redrawn.
  const body = el('div', { class: 'sheet-body' });
  // Outside the redrawn content: a picked file arrives even if the sheet changed meanwhile.
  const memoInput = el('input', { type: 'file', accept: 'audio/*', hidden: true });
  dialog.append(body, memoInput);
  // "Close": outside the redrawn header, in a bar stuck to the top of the sheet (it stays within
  // reach when the sheet scrolls, with large text or a long title).
  const bar = el('div', { class: 'sheet-bar' }, el('button', {
    type: 'button', class: 'sheet-close', 'data-key': 'close', 'aria-label': 'Close',
    onclick: () => dialog.close(),
  }, icon('close')));

  let current = null;      // { story, index, triggerEl, mode: 'actions' | 'rename' | 'cover' | 'confirm' }
  let session = 0;         // a late answer does not touch a sheet reopened since
  let head = null;
  let view = null;
  const jobs = new Map();  // id -> { key, label, hint }: announcement being prepared (goes on with the sheet closed)
  let audio = null;        // announcement being played
  let playing = null;      // id of its story
  let memoFor = null;      // story whose recording is being picked

  const showing = (id) => dialog.open && current && current.story.id === id && current.mode === 'actions';

  // ---------- Drawing ----------
  function focusedKey() {
    const active = document.activeElement;
    return active && dialog.contains(active) ? active.dataset.key || null : null;
  }

  // The `key` element, else the first possible action, else "Close".
  function focusKey(key) {
    const target = (key && body.querySelector(`[data-key="${key}"]`)) ||
      body.querySelector('.sheet-action:enabled') || body.querySelector('.sheet-close');
    if (target.disabled) body.querySelector('.sheet-close').focus();
    else target.focus();
  }

  function renderHead() {
    const key = focusedKey();
    const next = header();
    if (head) head.replaceWith(next);
    else bar.after(next);
    head = next;
    if (key && !dialog.contains(document.activeElement)) focusKey(key);
  }

  function renderView(key = focusedKey()) {
    const { mode } = current;
    const next = mode === 'rename' ? renameView() : mode === 'confirm' ? confirmView()
      : mode === 'cover' ? coverView() : actionsView();
    if (view) view.replaceWith(next);
    else body.append(next);
    view = next;
    if (key) focusKey(key);
  }

  function setMode(mode, key) {
    current.mode = mode;
    renderView(mode === 'rename' ? 'rename-input' : mode === 'confirm' ? 'confirm-question'
      : mode === 'cover' ? 'cover-emoji' : key);
    if (mode === 'rename') {
      const input = view.querySelector('textarea');
      fitField(input);
      input.setSelectionRange(input.value.length, input.value.length);
    }
  }

  function refreshActions() {
    if (dialog.open && current.mode === 'actions') renderView();
  }

  // Reminder of the cover and title; the sheet is named after the story (aria-labelledby).
  // A <div>: a <header> would make a second "banner" landmark for screen readers here.
  function header() {
    const { story, index } = current;
    return el('div', { class: 'sheet-head' },
      cover(story),
      el('div', { class: 'sheet-heading' },
        el('h2', { id: 'sheet-title', class: 'title', text: story.title }),
        el('p', { id: 'sheet-meta', class: story.hasAnnouncement ? 'meta' : 'meta warn', text: storyMeta(story, index) })));
  }

  // While an announcement is being prepared, its row shows progress (and keeps focus); other
  // changes wait, "Play" stays possible.
  function actionsView() {
    const { story } = current;
    const job = jobs.get(story.id);
    return el('ul', { class: 'sheet-actions', role: 'list' }, ...storyActions(story, voiceOk()).map((action) => {
      const busy = Boolean(job) && job.key === action.key;
      const listening = action.key === 'listen' && playing === story.id;
      const hint = busy ? job.hint || HINTS[action.key] : HINTS[action.key];
      const id = 'sheet-action-' + action.key;
      // Name = the label alone; the hint is read as the description.
      return el('li', {}, el('button', {
        type: 'button', class: 'sheet-action' + (action.danger ? ' danger' : '') + (listening ? ' playing' : ''),
        'data-key': action.key, 'aria-labelledby': id, 'aria-describedby': hint && id + '-hint',
        disabled: action.disabled || (Boolean(job) && !busy && action.key !== 'listen'),
        'aria-disabled': busy && 'true',
        onclick: () => run(action.key),
      },
      icon(listening ? 'stop' : ICONS[action.key]),
      el('span', { class: 'action-text' },
        el('span', { id, class: 'action-label', text: busy ? job.label : listening ? 'Stop announcement' : action.label }),
        hint && el('span', { id: id + '-hint', class: 'action-hint', text: hint }))));
    }));
  }

  // A long title wraps in the field (as in "To send"); Enter saves.
  function renameView() {
    const { story } = current;
    const input = titleField(el('textarea', {
      id: 'sheet-title-field', class: 'title-field', rows: '1', maxlength: TITLE_MAX_BYTES, autocomplete: 'off',
      autocapitalize: 'sentences', enterkeyhint: 'done', 'aria-describedby': 'sheet-rename-error',
      'data-key': 'rename-input',
    }), () => saveTitle(input, save, error));
    input.value = story.title;
    const error = el('p', { id: 'sheet-rename-error', class: 'field-error', role: 'alert' });
    const save = el('button', { type: 'submit', class: 'primary', 'data-key': 'rename-save', text: 'Save' });
    // Too long (the box keeps 120 bytes): said right away, cleared as soon as the title fits.
    input.addEventListener('input', () => {
      if (titleTooLong(cleanTitle(input.value))) {
        showFieldError(input, error, TITLE_TOO_LONG);
      } else {
        input.removeAttribute('aria-invalid');
        error.textContent = '';
      }
    });
    return el('form', {
      class: 'sheet-form', novalidate: true,
      onsubmit: (e) => { e.preventDefault(); saveTitle(input, save, error); },
    },
    el('label', { for: 'sheet-title-field', class: 'field-label', text: 'Story title' }),
    input,
    error,
    el('div', { class: 'sheet-buttons' },
      el('button', {
        type: 'button', class: 'secondary', 'data-key': 'rename-cancel', text: 'Cancel',
        onclick: () => setMode('actions', 'rename'),
      }),
      save));
  }

  function coverView() {
    const { story } = current;
    return coverEditor({
      story,
      onCancel: () => setMode('actions', 'cover'),
      onSave: (bytes, button) => saveCover(story, bytes, button),
    });
  }

  function confirmView() {
    const { story } = current;
    const yes = el('button', {
      type: 'button', class: 'danger-button', 'data-key': 'confirm-yes', text: 'Yes, delete',
      onclick: () => remove(story, yes),
    });
    return el('div', { class: 'sheet-confirm' },
      el('p', { class: 'sheet-question', tabindex: '-1', 'data-key': 'confirm-question', text: deleteQuestion(story.title) }),
      el('div', { class: 'sheet-buttons' },
        el('button', {
          type: 'button', class: 'secondary', 'data-key': 'confirm-no', text: 'Cancel',
          onclick: () => setMode('actions', 'delete'),
        }),
        yes));
  }

  // ---------- Actions ----------
  function run(key) {
    const { story } = current;
    if (jobs.has(story.id) && key !== 'listen') return;
    if (key === 'listen') listen(story);
    else if (key === 'rename') setMode('rename');
    else if (key === 'cover') setMode('cover');
    else if (key === 'voice') makeVoice(story);
    else if (key === 'memo') pickMemo(story);
    else if (key === 'delete') setMode('confirm');
  }

  // The button becomes "Stop announcement" while playing.
  function listen(story) {
    if (playing === story.id) {
      stopAudio();
      refreshActions();
      return;
    }
    stopAudio();
    const sound = new Audio(storyPath(story.id) + '/announcement?t=' + Date.now());
    audio = sound;
    playing = story.id;
    const finish = () => {
      if (audio !== sound) return false;  // stopped on purpose, or already reported
      audio = null;
      playing = null;
      refreshActions();
      return true;
    };
    // Sleeping box or unreadable file: the check shows the banner if needed.
    const fail = () => {
      if (!finish()) return;
      const remedy = voiceOk() ? ' Remake it, or replace it with your own recording.'
        : VOICE_ENABLED ? ' Replace it with your own recording, or remake it from the computer.'
          : ' Replace it with your own recording.';
      link.check().then((awake) => showMessage(awake ? LISTEN_FAILED + remedy : ASLEEP_BANNER, 'error'));
    };
    sound.addEventListener('ended', finish);
    sound.addEventListener('error', fail);
    sound.play().catch(fail);
    refreshActions();
  }

  // Stopping also frees the connection: the box serves one request at a time.
  function stopAudio() {
    const sound = audio;
    audio = null;
    playing = null;
    if (!sound) return;
    sound.pause();
    sound.removeAttribute('src');
    sound.load();
  }

  function setBusy(button, label) {
    button.setAttribute('aria-disabled', 'true');
    button.textContent = label;
  }

  function setIdle(button, label) {
    button.removeAttribute('aria-disabled');
    button.textContent = label;
  }

  async function saveTitle(input, save, error) {
    if (save.hasAttribute('aria-disabled')) return;
    const { story } = current;
    const title = cleanTitle(input.value);
    if (!title || titleTooLong(title)) {
      showFieldError(input, error, title ? TITLE_TOO_LONG : EMPTY_TITLE);
      input.focus();
      return;
    }
    if (title === story.title) {
      setMode('actions', 'rename');
      return;
    }
    const mine = session;
    const form = view;
    setBusy(save, 'Saving…');
    try {
      await link.request(storyPath(story.id) + '/title', {
        method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ title }),
      });
    } catch (err) {
      showMessage(err.message, 'error');  // sleeping box: the sleep message, and the banner
      setIdle(save, 'Save');
      return;
    }
    showMessage(renamedMessage(story.hasAnnouncement, voiceOk(), VOICE_ENABLED));
    await reload().catch(() => {});  // the list follows; the sheet too (sync)
    // Back to the actions only if the sheet still shows this field (not a delete confirmation
    // opened meanwhile, nor another story).
    if (mine === session && dialog.open && current.mode === 'rename' && view === form) setMode('actions', 'rename');
  }

  // Failure (sleeping box included): the view stays with the choice, "Save" is possible again.
  async function saveCover(story, bytes, button) {
    if (button.hasAttribute('aria-disabled')) return;
    const { id } = story;
    const mine = session;
    const editor = view;
    setBusy(button, 'Sending…');
    const form = new FormData();
    form.append('cover', new Blob([bytes], { type: 'application/octet-stream' }), 'cover.rgb');
    try {
      await link.upload(storyPath(id) + '/cover', form);
    } catch (err) {
      showMessage(err.message, 'error');
      setIdle(button, 'Save');
      return;
    }
    forgetCover(id);
    showMessage(coverSavedMessage(story.title));
    // The list first (one request at a time): the new cover is only asked for once the list has
    // arrived, through the cover queue, for the list and the header alike.
    await reload().catch(() => {});
    // The sheet still shows this story (even reopened): its header takes the new cover (redrawn
    // here: sync does not if the story already had one); it only goes back to the actions if this
    // choice is still the open one.
    if (dialog.open && current.story.id === id) {
      current.story = { ...current.story, hasCover: true };
      renderHead();
      if (mine === session && current.mode === 'cover' && view === editor) setMode('actions', 'cover');
    }
  }

  async function remove(story, button) {
    if (button.hasAttribute('aria-disabled')) return;
    setBusy(button, 'Deleting…');
    try {
      await link.request(storyPath(story.id), { method: 'DELETE' });
    } catch (err) {
      showMessage(err.message, 'error');
      setIdle(button, 'Yes, delete');
      return;
    }
    showMessage('Story deleted: ' + quoted(story.title) + '.');
    // The reloaded list no longer has the story: the sheet closes (sync), focus goes to the neighbor.
    await reload().catch(() => {});
    if (dialog.open && current.story.id === story.id) dialog.close();
  }

  // ---------- Announcements (voice or recording): prepare, then send ----------
  function setJob(id, job) {
    const fresh = !jobs.has(id);
    jobs.set(id, job);
    if (!showing(id)) return;
    if (fresh) {
      renderView();
      return;
    }
    const row = view.querySelector(`[data-key="${job.key}"]`);
    if (!row) return;
    row.querySelector('.action-label').textContent = job.label;
    const hint = row.querySelector('.action-hint');
    if (hint) hint.textContent = job.hint || HINTS[job.key];
  }

  function endJob(id) {
    jobs.delete(id);
    if (showing(id)) renderView();
  }

  function sendWav(id, key, wav) {
    setJob(id, { key, label: 'Sending to the box…' });
    const form = new FormData();
    form.append('announcement', wav, 'announcement.wav');
    return link.upload(storyPath(id) + '/announcement', form,
      (p) => setJob(id, { key, label: 'Sending to the box: ' + percent(p) }));
  }

  // Announcement received: the sheet shows it right away ("Play" active), the list follows.
  function saved(id, message) {
    jobs.delete(id);
    if (current && current.story.id === id) {
      current.story = { ...current.story, hasAnnouncement: true };
      if (dialog.open) {
        renderHead();
        if (current.mode === 'actions') renderView();
      }
    }
    showMessage(message);
    reload().catch(() => {});
  }

  // Voice and upload are two steps; only a voice failure talks about the Internet.
  async function makeVoice(story) {
    const id = story.id;
    setJob(id, { key: 'voice', label: 'Preparing the voice…' });
    // No point downloading the voice if the box does not answer (the check shows the banner).
    if (!(await link.check())) {
      endJob(id);
      showMessage(ASLEEP_BANNER, 'error');
      return;
    }
    try {
      await prepareAndSend({
        prepare: () => makeAnnouncement(story.title, (p) => setJob(id, {
          key: 'voice', label: 'Preparing the voice: ' + percent(p), hint: VOICE_NOTE,
        })),
        prepareFailed: (err) => announcementFailureMessage('voice', err),
        send: (wav) => sendWav(id, 'voice', wav),
      });
    } catch (err) {
      endJob(id);
      showMessage(err.message, 'error');
      return;
    }
    saved(id, 'Announcement made for ' + quoted(story.title) + '.');
  }

  // The file picker opens during the tap (iOS requires it); the box is checked at the same time.
  function pickMemo(story) {
    memoFor = story;
    memoInput.value = '';
    memoInput.click();
    link.check();
  }

  memoInput.addEventListener('change', () => {
    const file = memoInput.files && memoInput.files[0];
    const story = memoFor;
    memoInput.value = '';
    memoFor = null;
    if (file && story) sendMemo(story, file);
  });

  async function sendMemo(story, file) {
    const id = story.id;
    setJob(id, { key: 'memo', label: 'Preparing your recording…' });
    try {
      await prepareAndSend({
        prepare: () => audioFileToWav(file, MEMO_SECONDS),
        prepareFailed: () => MEMO_UNREADABLE,
        send: (wav) => sendWav(id, 'memo', wav),
      });
    } catch (err) {
      endJob(id);
      showMessage(err.message, 'error');
      return;
    }
    saved(id, 'New announcement saved for ' + quoted(story.title) + '.');
  }

  // ---------- Open, close ----------
  // A tap beside the sheet closes it, except while typing or confirming.
  dialog.addEventListener('click', (e) => {
    if (e.target !== dialog || !current || current.mode !== 'actions') return;
    const r = dialog.getBoundingClientRect();
    const inside = e.clientX >= r.left && e.clientX <= r.right && e.clientY >= r.top && e.clientY <= r.bottom;
    if (!inside) dialog.close();
  });

  // Focus goes back to the story. Its button may have been redrawn (list reloaded): find it again
  // by its row; if deleted, its neighbor; no story left, "Add stories".
  dialog.addEventListener('close', () => {
    stopAudio();
    if (!current) return;
    const { story, index, triggerEl } = current;
    const buttons = [...document.querySelectorAll('#stories > li[data-id] > button.story')];
    const target = buttons.find((b) => b.parentElement.dataset.id === story.id) ||
      (triggerEl && triggerEl.isConnected ? triggerEl : null) ||
      buttons[Math.min(index, buttons.length - 1)] || $('add');
    if (target && !target.disabled) target.focus();
  });

  function open(story, index, triggerEl) {
    session++;
    stopAudio();
    current = { story, index, triggerEl, mode: 'actions' };
    body.replaceChildren(bar);
    head = null;
    view = null;
    renderHead();
    renderView(null);
    if (!dialog.open) dialog.showModal();
    dialog.scrollTop = 0;
    focusKey(null);  // first possible action, rather than the close cross
  }

  // New list from the box: the sheet follows its story (title, number, announcement), and closes
  // if it is no longer there.
  function sync(list) {
    if (!dialog.open || !current) return;
    const index = list.findIndex((s) => s.id === current.story.id);
    if (index < 0) {
      dialog.close();
      return;
    }
    const story = list[index];
    const old = current.story;
    const same = index === current.index && story.title === old.title &&
      story.hasAnnouncement === old.hasAnnouncement && story.hasCover === old.hasCover;
    current.story = story;
    current.index = index;
    if (same) return;
    renderHead();
    if (current.mode === 'actions') renderView();
    // Confirmation open during a rename: the question shows the current title.
    else if (current.mode === 'confirm') view.querySelector('.sheet-question').textContent = deleteQuestion(story.title);
  }

  // Another width (rotation, window) changes the number of lines of the title being typed.
  window.addEventListener('resize', () => {
    if (dialog.open && current && current.mode === 'rename') fitField(view.querySelector('textarea'));
  });

  return { open, sync };
}
