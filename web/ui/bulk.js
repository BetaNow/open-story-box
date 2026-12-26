// Several selected stories ("Select"): the bottom bar and its sheet. Delete (confirmed), move
// first or last and, on the computer, make the announcements. Stories go one by one; the bar shows
// progress and "Stop" lets the current one finish. Titles are inserted with textContent
// (el(…, { text })).
import { $, el, icon } from '../lib/dom.js';
import { storyCount, percent, announcementFailureMessage, ASLEEP_BANNER } from '../lib/labels.js';
import { runEach, bulkSummary, bulkDeleteQuestion, voiceTargets } from '../lib/bulk.js';
import { BoxUnreachable } from '../lib/box.js';
import { prepareAndSend } from '../lib/announcement.js';
import { makeAnnouncement, VOICE_DOWNLOAD_LABEL } from '../lib/tts.js';

// The sheet opens under the finger: a double tap on "Delete" must not confirm. Nothing in it
// responds during this time.
const SETTLE_MS = 700;

const storyPath = (id) => '/api/stories/' + encodeURIComponent(id);

// shelf(): the list, { selectAll, place(ids, toStart), endSelection }, mounted after this bar.
export function mountBulk({ link, voiceOk, reload, showMessage, awake, shelf }) {
  const bar = $('bulk');
  const count = $('bulk-count');
  const all = $('bulk-all');
  const more = $('bulk-more');
  const remove = $('bulk-delete');
  const choices = $('bulk-choices');
  const stop = $('bulk-stop');
  const dialog = $('bulk-sheet');
  const live = $('bulk-live');
  const select = $('select');

  let selecting = false;
  let chosen = [];
  let total = 0;
  let running = false;
  let stopping = false;
  let openedAt = 0;

  // Read by screen readers: the number selected, then each story (not each percent).
  function say(text) {
    if (live.textContent !== text) live.textContent = text;
  }

  function draw() {
    select.disabled = running;  // no leaving the selection during an action: nothing overlaps
    bar.hidden = !selecting && !running;
    choices.hidden = running;
    all.hidden = running;
    stop.hidden = !running;
    if (running) return;
    count.textContent = chosen.length ? storyCount(chosen.length) + ' selected' : 'Tap the stories to select them.';
    say(selecting ? count.textContent : '');
    all.textContent = chosen.length === total ? 'None' : 'All';
    more.disabled = remove.disabled = !chosen.length;
  }

  // ---------- Sheet ----------
  function openSheet(title, ...content) {
    const close = el('button', { type: 'button', class: 'sheet-close', 'aria-label': 'Close', onclick: () => dialog.close() }, icon('close'));
    dialog.replaceChildren(
      el('div', { class: 'sheet-bar' }, close),
      el('div', { class: 'sheet-head settings-head' }, el('h2', { id: 'bulk-title', class: 'title', tabindex: '-1', text: title })),
      ...content.filter(Boolean));
    openedAt = performance.now();
    if (!dialog.open) dialog.showModal();
    dialog.scrollTop = 0;
    $('bulk-title').focus();
  }

  const settled = (fn) => () => {
    if (performance.now() - openedAt >= SETTLE_MS) fn();
  };

  dialog.addEventListener('click', (e) => {
    if (e.target !== dialog || performance.now() - openedAt < SETTLE_MS) return;
    const r = dialog.getBoundingClientRect();
    if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom) dialog.close();
  });

  function action(name, label, hint, onclick) {
    return el('li', {}, el('button', { type: 'button', class: 'sheet-action', onclick: settled(onclick) }, icon(name),
      el('span', { class: 'action-text' }, el('span', { class: 'action-label', text: label }),
        hint && el('span', { class: 'action-hint', text: hint }))));
  }

  more.addEventListener('click', () => {
    const list = chosen.slice();
    const targets = voiceTargets(list);
    const redo = targets.every((s) => s.hasAnnouncement);
    openSheet(storyCount(list.length), el('ul', { class: 'sheet-actions', role: 'list' },
      action('up', 'Move to first', null, () => place(list, true)),
      action('down', 'Move to last', null, () => place(list, false)),
      voiceOk() && action('wave', redo ? 'Remake announcements' : 'Make announcements',
        (redo ? 'Replaces the current announcements, your own recordings included. ' : `For ${storyCount(targets.length)} without one. `) +
        `The voice downloads once per visit (${VOICE_DOWNLOAD_LABEL}).`, () => (redo ? confirmRedo(targets) : makeVoices(targets)))));
  });

  function confirmRedo(list) {
    openSheet(list.length === 1 ? 'Remake the announcement?' : `Remake these ${list.length} announcements?`,
      el('p', { class: 'note', text: 'The current announcements are replaced, your own recordings included.' }),
      buttons('Yes, remake', 'primary', () => makeVoices(list)));
  }

  const buttons = (label, kind, onclick) => el('div', { class: 'sheet-buttons' },
    el('button', { type: 'button', class: 'secondary', text: 'Cancel', onclick: () => dialog.close() }),
    el('button', { type: 'button', class: kind, text: label, onclick: settled(onclick) }));

  remove.addEventListener('click', () => {
    const list = chosen.slice();
    openSheet(bulkDeleteQuestion(list),
      list.length > 1 && el('ul', { class: 'bulk-titles' }, ...list.map((s) => el('li', { text: s.title }))),
      el('p', { class: 'note', text: 'A deleted story can’t be recovered from the box.' }),
      buttons('Yes, delete', 'danger-button', () => removeAll(list)));
  });

  // ---------- Actions ----------
  function place(list, toStart) {
    dialog.close();
    shelf().place(new Set(list.map((s) => s.id)), toStart);
    shelf().endSelection();
  }

  const removeAll = (list) => run('delete', list, (s) => link.request(storyPath(s.id), { method: 'DELETE' }),
    (i) => `Deleting: ${i + 1} of ${list.length}…`);

  function makeVoices(list) {
    const step = (i) => `Announcement ${i + 1} of ${list.length}`;
    let index = 0;
    const show = (text) => { count.textContent = `${step(index)}: ${text}`; };
    return run('voice', list, (s) => prepareAndSend({
      prepare: () => makeAnnouncement(s.title, (p) => show('preparing the voice, ' + percent(p))),
      prepareFailed: (err) => announcementFailureMessage('voice', err),
      send: (wav) => {
        const form = new FormData();
        form.append('announcement', wav, 'announcement.wav');
        return link.upload(storyPath(s.id) + '/announcement', form, (p) => show('sending, ' + percent(p)));
      },
    }), (i) => { index = i; return step(i) + '…'; });
  }

  async function run(kind, list, act, label) {
    if (running) return;
    running = true;
    awake.start();
    stopping = false;
    stop.disabled = false;
    stop.textContent = 'Stop';
    count.textContent = label(0);
    say(count.textContent);
    dialog.close();
    draw();
    stop.focus();
    let result = null;
    try {
      // The box is checked first: no point downloading the voice if its WiFi is off.
      if (await link.check()) {
        result = await runEach(list, act, {
          onStep: (i) => { count.textContent = label(i); say(count.textContent); },
          stopped: () => stopping,
        });
      }
      stop.disabled = true;
      showMessage(result ? bulkSummary(kind, result, list.length) : ASLEEP_BANNER, result && !result.failed ? 'info' : 'error');
      // The selection stays locked until the list is up to date. WiFi off: it follows on return.
      if (result && !(result.error instanceof BoxUnreachable)) await reload().catch(() => {});
    } finally {
      awake.stop();
      running = false;
    }
    // All done: the selection closes. Otherwise what is left stays selected.
    if (result && result.done.length === list.length) shelf().endSelection();
    draw();
  }

  all.addEventListener('click', () => shelf().selectAll(chosen.length !== total));
  stop.addEventListener('click', () => {
    stopping = true;
    stop.disabled = true;
    stop.textContent = 'Stopping after this one…';
  });
  draw();

  return {
    // Called by the list on each draw.
    update(state) {
      ({ selecting, chosen, total } = state);
      draw();
    },
    running: () => running,
  };
}
