// "Change cover": the view a story's sheet puts in place of the actions. Emoji or letter on a
// color (the box's 8, or any), or a photo. The preview is drawn from the bytes that will be sent.
// The editor does not talk to the box: "Save" calls onSave(bytes, button), the sheet sends. While
// sending, the choice is frozen (inert): the preview always shows what is being sent; it can be
// changed again if the upload fails.
import { el, icon } from '../lib/dom.js';
import { BOX_COLORS, colorForId } from '../lib/names.js';
import { STORY_EMOJIS, firstGrapheme, lastGrapheme } from '../lib/emoji.js';
import { coverFromEmoji, coverFromImage, coverToCanvas, textColorFor } from '../lib/cover.js';
import { IMAGE_UNREADABLE, PHOTO_CHOSEN, previewLabel } from '../lib/labels.js';

const EMOJI_NOTE = 'Any emoji or a letter. To see all the emojis: the 😀 key on iPhone, ' +
  'Ctrl + Cmd + Space on a Mac.';
const PHOTO_NOTE = 'The page keeps the center square of the photo.';

export function coverEditor({ story, onCancel, onSave }) {
  let mode = 'emoji';
  let symbol = '';
  let color = colorForId(story.id);  // '#rrggbb'; at first, the story's color on the box
  let colorPicked = false;           // picking a color is enough: plain cover, without emoji
  let photo = null;                  // Uint8Array, cover made from a photo
  let sending = false;               // "Sending…": tabs and panels inert

  // ---------- Preview ----------
  const preview = el('div', { class: 'cover cover-preview' });

  function bytes() {
    if (mode === 'photo' && photo) return photo;
    return coverFromEmoji(mode === 'emoji' ? symbol : '', color);
  }

  // ---------- Tabs ----------
  const tab = (key, label) => el('button', {
    type: 'button', class: 'cover-tab', 'data-key': 'cover-' + key, text: label,
    onclick: () => setTab(key),
  });
  const emojiTab = tab('emoji', 'Emoji');
  const photoTab = tab('photo', 'Photo');

  // ---------- Emoji ----------
  const emojiButtons = STORY_EMOJIS.map((e) => el('button', {
    type: 'button', class: 'emoji-choice', 'aria-label': e, text: e,
    onclick: () => {
      symbol = e;
      other.value = '';  // the field does not contradict the choice made in the grid
      update();
    },
  }));
  const other = el('input', {
    id: 'cover-other', class: 'title-field emoji-field', type: 'text', autocomplete: 'off',
    autocapitalize: 'off', spellcheck: 'false', enterkeyhint: 'done', 'aria-describedby': 'cover-other-note',
  });
  // A single grapheme (whole composed emoji, or letter): the last typed replaces the previous one,
  // the first of a pasted text. Spaces alone pick nothing.
  other.addEventListener('input', (e) => {
    const g = e.inputType === 'insertFromPaste' ? firstGrapheme(other.value) : lastGrapheme(other.value);
    if (!g) return;
    symbol = g;
    if (!e.isComposing && other.value !== g) other.value = g;  // not during a two-key accent
    update();
  });
  other.addEventListener('keydown', (e) => {
    if (e.key === 'Enter' && !e.isComposing) {
      e.preventDefault();
      other.blur();  // keyboard "Done": the keyboard goes away
    }
  });
  const swatches = BOX_COLORS.map((c) => {
    const swatch = el('button', {
      type: 'button', class: 'swatch', 'aria-label': c.name + ' background',
      onclick: () => {
        color = c.hex;
        colorPicked = true;
        update();
      },
    }, icon('check'));
    swatch.style.background = c.hex;
    swatch.style.color = textColorFor(c.hex);  // tick readable on the color
    return swatch;
  });
  // Exact color: the iPhone or Mac color picker, starting from the current color.
  const exact = el('input', { id: 'cover-color', class: 'color-well', type: 'color' });
  const exactValue = el('span', { class: 'color-value' });
  exact.addEventListener('input', () => {
    color = exact.value.toLowerCase();
    colorPicked = true;
    update();
  });

  const emojiPanel = el('div', { class: 'cover-panel' },
    el('div', { class: 'emoji-grid', role: 'group', 'aria-label': 'Emojis' }, ...emojiButtons),
    el('label', { for: 'cover-other', class: 'field-label', text: 'Other emoji or letter' }),
    other,
    el('p', { id: 'cover-other-note', class: 'note', text: EMOJI_NOTE }),
    el('p', { id: 'cover-background', class: 'field-label', text: 'Background' }),
    el('div', { class: 'swatches', role: 'group', 'aria-labelledby': 'cover-background' }, ...swatches),
    el('label', { class: 'color-pick' }, exact, el('span', { text: 'Pick an exact color' }), exactValue));

  // ---------- Photo ----------
  const error = el('p', { class: 'field-error', role: 'alert' });
  // Polite region, there as soon as the view opens (a live region must exist before we write in it).
  const status = el('p', { class: 'visually-hidden', role: 'status' });
  const fileInput = el('input', { type: 'file', accept: 'image/*', hidden: true });
  fileInput.addEventListener('change', async () => {
    const file = fileInput.files && fileInput.files[0];
    fileInput.value = '';
    if (!file || sending) return;
    error.textContent = '';  // emptied first: a second failure is announced again (role=alert)
    status.textContent = '';  // same: a second photo is announced again
    let next;
    try {
      next = await coverFromImage(file);
    } catch {
      error.textContent = IMAGE_UNREADABLE;  // the previous choice stays
      return;
    }
    if (sending) return;  // "Save" tapped while reading: what is being sent no longer changes
    photo = next;
    update();
    requestAnimationFrame(() => { status.textContent = PHOTO_CHOSEN; });
  });
  const photoPanel = el('div', { class: 'cover-panel' },
    el('button', {
      type: 'button', class: 'secondary cover-pick', 'data-key': 'cover-pick', text: 'Choose a photo',
      onclick: () => fileInput.click(),
    }),
    el('p', { class: 'note', text: PHOTO_NOTE }),
    error,
    status,
    fileInput);

  // ---------- Buttons ----------
  const save = el('button', {
    type: 'button', class: 'primary', 'data-key': 'cover-save', text: 'Save',
    onclick: async () => {
      if (!hasChoice() || sending) return;
      setSending(true);
      try {
        await onSave(bytes(), save);
      } finally {
        setSending(false);  // failure: the choice is open again (success: the view is already gone)
      }
    },
  });

  const tabs = el('div', { class: 'cover-tabs' }, emojiTab, photoTab);

  function setSending(on) {
    sending = on;
    for (const part of [tabs, emojiPanel, photoPanel]) part.inert = on;
  }

  function hasChoice() {
    return mode === 'emoji' ? Boolean(symbol) || colorPicked : Boolean(photo);
  }

  function setTab(key) {
    if (mode === key) return;
    mode = key;
    error.textContent = '';
    update();
  }

  // Puts the state on screen without redrawing the view: focus and input stay in place.
  function update() {
    emojiTab.setAttribute('aria-pressed', String(mode === 'emoji'));
    photoTab.setAttribute('aria-pressed', String(mode === 'photo'));
    emojiPanel.hidden = mode !== 'emoji';
    photoPanel.hidden = mode !== 'photo';
    emojiButtons.forEach((b, i) => b.setAttribute('aria-pressed', String(STORY_EMOJIS[i] === symbol)));
    const box = BOX_COLORS.find((c) => c.hex === color);
    swatches.forEach((b, i) => b.setAttribute('aria-pressed', String(BOX_COLORS[i] === box)));
    if (exact.value !== color) exact.value = color;
    exact.classList.toggle('chosen', !box);
    exactValue.textContent = box ? '' : color;
    save.disabled = !hasChoice();
    const canvas = coverToCanvas(bytes());
    canvas.setAttribute('role', 'img');
    canvas.setAttribute('aria-label',
      previewLabel(mode === 'emoji' ? symbol : '', box ? box.name : color, mode === 'photo' && Boolean(photo)));
    preview.replaceChildren(canvas);
  }

  update();
  return el('div', { class: 'sheet-form cover-editor' },
    preview,
    tabs,
    emojiPanel,
    photoPanel,
    el('div', { class: 'sheet-buttons' },
      el('button', {
        type: 'button', class: 'secondary', 'data-key': 'cover-cancel', text: 'Cancel',
        onclick: onCancel,
      }),
      save));
}
