// The stories: grid or list (choice remembered by the device), "Reorder" (↑ ↓ arrows) and
// "Select" (a checkbox per story; the actions are in the bar, bulk.js).
// All text coming from the box is inserted with textContent (el(…, { text })).
import { $, el, icon } from '../lib/dom.js';
import { createQueue, BoxUnreachable } from '../lib/box.js';
import { storyMeta, initialView, moveId, mergeOrder, quoted, NO_CARD_BANNER } from '../lib/labels.js';
import { colorForId } from '../lib/names.js';
import { coverToCanvas, COVER_BYTES } from '../lib/cover.js';
import { sendOrder } from '../lib/order.js';
import { placeGroup } from '../lib/bulk.js';

const VIEW_KEY = 'storybox.view';
const COVER_TIMEOUT_MS = 20000;
const EMPTY_TEXT = 'No stories yet. Tap “Add stories” to put some on the box.';

function readView() {
  try { return localStorage.getItem(VIEW_KEY); } catch { return null; }
}

function saveView(view) {
  try { localStorage.setItem(VIEW_KEY, view); } catch { /* storage refused: choice kept for the visit */ }
}

// ---------- Covers ----------
// The box serves one request at a time: covers go one by one (queue), and each is kept for the
// visit (blob: address, redrawn without flicker). A cover that fails is not a sleeping box: the
// color dot stays. Only "no cover" (404) and a cover of the wrong size are remembered; an error
// from the box (5xx) or the network makes the cover be asked for again with the next list.
function createCovers() {
  const queue = createQueue(1);
  const pending = new Map();  // id -> Promise<address | null>
  const ready = new Map();    // id -> address | null (final answer from the box)
  const failed = new Set();   // box or network error: dot until the next list
  let paused = false;         // no answer: no more requests until the next list

  async function fetchCover(id) {
    if (paused) throw new Error('covers paused');
    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), COVER_TIMEOUT_MS);
    let res;
    let bytes = null;
    try {
      res = await fetch(`/api/stories/${encodeURIComponent(id)}/cover`,
        { cache: 'no-store', signal: controller.signal });
      if (res.ok) bytes = new Uint8Array(await res.arrayBuffer());
    } catch (err) {
      paused = true;
      throw err;
    } finally {
      clearTimeout(timer);
    }
    if (!res.ok && res.status !== 404) throw new Error(`cover: error ${res.status}`);
    if (!bytes || bytes.length !== COVER_BYTES) return null;
    const blob = await new Promise((resolve) => coverToCanvas(bytes).toBlob(resolve));
    return blob ? URL.createObjectURL(blob) : null;
  }

  // A failed cover is not asked for again on each draw (Reorder, Grid/List, sheet).
  // An answer arriving after forget(id) (old cover) is not kept.
  function load(id) {
    if (failed.has(id)) return Promise.resolve(null);
    if (!pending.has(id)) {
      const job = queue.run(() => fetchCover(id)).then(
        (url) => { if (pending.get(id) === job) ready.set(id, url); return url; },
        () => {
          if (pending.get(id) !== job) return null;
          pending.delete(id);
          failed.add(id);  // asked again with the next list
          return null;
        });
      pending.set(id, job);
    }
    return pending.get(id);
  }

  // New cover sent: the old one is forgotten, the next draw asks for it again.
  function forget(id) {
    const url = ready.get(id);
    if (url) URL.revokeObjectURL(url);
    ready.delete(id);
    pending.delete(id);
    failed.delete(id);
  }

  // A list arrived (the box answers): resume, ask for the failed covers again, forget the stories
  // that are gone.
  function resume(ids) {
    paused = false;
    failed.clear();
    for (const [id, url] of ready) {
      if (ids.has(id)) continue;
      if (url) URL.revokeObjectURL(url);
      ready.delete(id);
      pending.delete(id);
    }
  }

  // Square cover: the box's picture, else plain grey with a dot of the screen's color.
  function element(story) {
    const disc = el('span', { class: 'disc' });
    disc.style.background = colorForId(story.id);
    const cover = el('span', { class: 'cover blank', 'aria-hidden': 'true' }, disc);
    const show = (url) => {
      if (!url) return;
      cover.classList.remove('blank');
      cover.replaceChildren(el('img', { src: url, alt: '' }));
    };
    if (!story.hasCover) return cover;
    if (ready.has(story.id)) show(ready.get(story.id));
    else load(story.id).then(show);
    return cover;
  }

  return { element, resume, forget };
}

// ---------- Section ----------
export function mountStories({ link, computer, openSheet, reload, showMessage, cardMissing = () => false, onSelection = () => {}, locked = () => false }) {
  const list = $('stories');
  const gridButton = $('view-grid');
  const listButton = $('view-list');
  const reorderButton = $('reorder');
  const selectButton = $('select');
  const views = gridButton.parentElement;
  const tools = reorderButton.parentElement;
  const covers = createCovers();

  let stories = [];      // on screen; while reordering, the order is ahead of the box
  let confirmed = [];    // order the box gave or accepted
  let loaded = false;
  let view = initialView(readView(), computer);
  let reordering = false;
  let selecting = false;
  let selected = new Set();  // selected ids
  let focusNext = null;  // { id, key } to give back on the next draw
  let saving = false;
  let unsaved = false;   // an order is waiting to be sent to the box
  let putting = false;   // an order is on its way to the box

  gridButton.addEventListener('click', () => setView('grid'));
  listButton.addEventListener('click', () => setView('list'));
  reorderButton.addEventListener('click', () => {
    reordering = !reordering;
    draw();
  });
  selectButton.addEventListener('click', () => {
    selecting = !selecting;
    selected = new Set();
    draw();
  });
  draw();

  function setView(next) {
    view = next;
    saveView(next);
    draw();
  }

  function draw() {
    if (reordering && stories.length < 2) reordering = false;
    if (selecting && !stories.length) selecting = false;
    selected = new Set(stories.filter((s) => selecting && selected.has(s.id)).map((s) => s.id));
    onSelection({ selecting, chosen: stories.filter((s) => selected.has(s.id)), total: stories.length });
    selectButton.textContent = selecting ? 'Done' : 'Select';
    selectButton.classList.toggle('done', selecting);
    selectButton.hidden = reordering || !stories.length;
    gridButton.setAttribute('aria-pressed', String(view === 'grid'));
    listButton.setAttribute('aria-pressed', String(view === 'list'));
    views.classList.toggle('away', reordering);  // keeps its place: "Done" does not move
    reorderButton.textContent = reordering ? 'Done' : 'Reorder';
    reorderButton.classList.toggle('done', reordering);
    // Grid/List and Reorder only show with the first list (before it, Reorder would do nothing).
    tools.hidden = !loaded || stories.length === 0;
    if (!loaded) return;
    reorderButton.hidden = selecting || stories.length < 2;
    if (!stories.length) {
      list.className = 'stories';
      list.replaceChildren(el('li', { class: 'empty', text: cardMissing() ? NO_CARD_BANNER : EMPTY_TEXT }));
      return;
    }
    const keep = focusNext || focusInList();
    focusNext = null;
    const item = reordering ? reorderRow : view === 'grid' ? gridItem : listRow;
    list.className = 'stories ' + (reordering ? 'reordering' : view === 'grid' ? 'as-grid' : 'as-list') +
      (selecting ? ' selecting' : '');
    list.replaceChildren(...stories.map(item));
    if (keep) restoreFocus(keep);
  }

  // Focus follows the story when the list is redrawn (reordering, list reloaded).
  function focusInList() {
    const active = document.activeElement;
    const row = active && list.contains(active) ? active.closest('li[data-id]') : null;
    return row && active.dataset.focus ? { id: row.dataset.id, key: active.dataset.focus } : null;
  }

  // Same button of the same story (or its first one, if the view changed).
  function restoreFocus({ id, key }) {
    const row = [...list.children].find((li) => li.dataset.id === id);
    const target = row && (row.querySelector(`[data-focus="${key}"]`) || row.querySelector('[data-focus]'));
    if (target) target.focus();
  }

  // A single target per story (cover, title and "…"): it opens the action sheet, or selects the
  // story during "Select".
  function storyButton(story, ...children) {
    if (selecting) {
      return el('button', {
        type: 'button', class: 'story', 'data-focus': 'open', 'aria-pressed': String(selected.has(story.id)),
        'aria-label': 'Select ' + quoted(story.title), 'aria-describedby': 'meta-' + story.id,
        onclick: () => {
          if (locked()) return;  // an action is running on the selected stories
          if (!selected.delete(story.id)) selected.add(story.id);
          draw();
        },
      }, ...children);
    }
    const button = el('button', {
      type: 'button', class: 'story', 'data-focus': 'open',
      'aria-label': 'Actions for ' + quoted(story.title), 'aria-describedby': 'meta-' + story.id,
    }, ...children);
    button.addEventListener('click', () => openSheet(story, stories.indexOf(story), button));
    return button;
  }

  const tick = () => el('span', { class: 'tick', 'aria-hidden': 'true' }, icon('check'));

  const metaLine = (story, index) => el('span', {
    id: 'meta-' + story.id, class: story.hasAnnouncement ? 'meta' : 'meta warn', text: storyMeta(story, index),
  });

  // Grid: cover, then number in grey and title; "No announcement" below.
  function gridItem(story, index) {
    return el('li', { 'data-id': story.id }, storyButton(story,
      covers.element(story),
      selecting && tick(),
      el('span', { class: 'cap' },
        el('span', { class: 'num', text: String(index + 1) }),
        el('span', { class: 'title', text: story.title }),
        !story.hasAnnouncement && el('span', { class: 'flag', text: 'No announcement' })),
      el('span', { id: 'meta-' + story.id, hidden: true, text: storyMeta(story, index) })));
  }

  // List: 64 px cover, title, "#2 · announcement ready", "…".
  function listRow(story, index) {
    return el('li', { 'data-id': story.id }, storyButton(story,
      covers.element(story),
      el('span', { class: 'text' }, el('span', { class: 'title', text: story.title }), metaLine(story, index)),
      selecting ? tick() : icon('more')));
  }

  // Reorder: the list, without the action sheet, with ↑ ↓. At the ends the arrow is disabled with
  // aria-disabled, not disabled: it keeps the focus of the story that just got there (otherwise it
  // would jump to the other arrow, and one more press would send it back).
  function reorderRow(story, index) {
    return el('li', { 'data-id': story.id },
      el('div', { class: 'story' },
        covers.element(story),
        el('span', { class: 'text' }, el('span', { class: 'title', text: story.title }), metaLine(story, index))),
      el('div', { class: 'arrows' },
        arrow(story, 'up', -1, 'Move up ', index === 0),
        arrow(story, 'down', 1, 'Move down ', index === stories.length - 1)));
  }

  function arrow(story, key, delta, verb, atEnd) {
    return el('button', {
      type: 'button', class: 'arrow', 'data-focus': key, 'aria-disabled': atEnd && 'true',
      'aria-label': verb + quoted(story.title), 'aria-describedby': 'meta-' + story.id,
      onclick: () => move(story.id, delta, key),
    }, icon(key));
  }

  // The story moves on screen right away; the order is then sent to the box.
  function move(id, delta, key) {
    const ids = stories.map((s) => s.id);
    const next = moveId(ids, ids.indexOf(id), delta);
    if (!next) return;
    const byId = new Map(stories.map((s) => [s.id, s]));
    stories = next.map((x) => byId.get(x));
    focusNext = { id, key };
    draw();
    save();
  }

  // One send at a time; quick presses go together (the last order), then the list is reloaded.
  // During a story upload the order waits for its end (the link holds the request); if it is
  // refused because a story arrived, the list is reloaded, merged and the order resent without a
  // message (sendOrder). On failure the screen goes back to the box's order and the message says
  // why, in the page's words.
  const putOrder = (list) => link.request('/api/order', {
    method: 'PUT', headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(list.map((s) => s.id)),
  });

  async function save() {
    unsaved = true;
    if (saving) return;
    saving = true;
    while (unsaved) {
      unsaved = false;
      putting = true;  // until the attempts end: a reloaded list is merged, not taken as is
      try {
        const accepted = await sendOrder({ order: () => stories.slice(), put: putOrder, refresh: reload });
        confirmed = mergeOrder(accepted, confirmed);  // + a story that arrived meanwhile
      } catch (err) {
        putting = false;
        unsaved = false;
        stories = confirmed;
        draw();
        showMessage(err.message, 'error');
        if (!(err instanceof BoxUnreachable)) reload().catch(() => {});
        break;
      }
      putting = false;
      // The "WiFi off" banner or the page's message say what is missing.
      if (!unsaved) await reload().catch(() => {});
    }
    saving = false;
  }

  return {
    // A story's cover, for the action sheet (same queue, same cache).
    cover: covers.element,
    // Forget a story's cover (a new one was just sent).
    forgetCover: covers.forget,
    selectAll(on) {
      selected = new Set(on ? stories.map((s) => s.id) : []);
      draw();
    },
    endSelection() {
      const active = document.activeElement;
      const lost = !active || active === document.body || $('bulk').contains(active);
      selecting = false;
      draw();
      // Typing in progress elsewhere ("To send") keeps the focus.
      if (lost) (selectButton.hidden || tools.hidden ? $('add') : selectButton).focus();
    },
    // The selected stories move to the start or the end; the order is sent as with Reorder.
    place(ids, toStart) {
      stories = placeGroup(stories, ids, toStart);
      draw();
      save();
    },
    // A list arriving during a reorder (order not sent yet, or on its way) does not undo the order
    // on screen; stories added or deleted meanwhile are merged, so the next order sent is valid.
    render(next) {
      confirmed = next;
      stories = unsaved || putting ? mergeOrder(stories, next) : next;
      loaded = true;
      covers.resume(new Set(next.map((s) => s.id)));
      draw();
    },
  };
}
