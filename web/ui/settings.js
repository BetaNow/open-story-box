// Settings and info behind the gear button: same sheet as a story's actions (modal <dialog>,
// rising from the bottom on a phone, centered on a computer). Maximum volume, headphone warning,
// box model, name, knob direction, box info, folded update.
// Escape, the "Close" cross or a tap beside it closes it; focus goes back to the gear.
// All text coming from the box is inserted with textContent (el(…, { text })).
import { $, el, icon } from '../lib/dom.js';
import { BoxUnreachable } from '../lib/box.js';
import { runUpdate } from '../lib/update.js';
import { batteryLabel, spaceLabel, volumeLabel, volumeUnavailable, cleanTitle } from '../lib/labels.js';
import {
  MODELS, NAME_MAX_BYTES, NAME_TOO_LONG, nameTooLong, supportedSettings, settingSavedMessage,
} from '../lib/settings.js';
import { VOICE_ENABLED } from '../lib/tts.js';

const SAVE_DELAY_MS = 400;     // keyboard arrows send one "change" per step: a single save
const REBOOT_POLL_MS = 2000;   // the box reboots in 10 to 30 s; we give it 60 s in all
const REBOOT_WAIT_MS = 60000;
const REBOOT_FETCH_MS = 4000;

const UPDATE_SENT = 'Update sent: the box is restarting.';
const REBOOTING = 'The box is restarting… This takes 10 to 30 seconds.';
// A story upload is running: the update leaves right after it (the link sends them one by one);
// the next stories wait for the box to have rebooted.
const UPDATE_WAITING = 'The update will start after the current upload.';

const sleep = (ms) => new Promise((done) => setTimeout(done, ms));

// A request to the box that does not go through the link: during the reboot its failures are
// expected and must neither show the "WiFi off" banner nor start the page's retries.
async function fetchInfo() {
  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), REBOOT_FETCH_MS);
  try {
    const res = await fetch('/api/info', { cache: 'no-store', signal: controller.signal });
    return res.ok ? await res.json() : null;
  } finally {
    clearTimeout(timer);
  }
}

export function mountSettings({ link, getInfo, refreshInfo, showMessage, applyName }) {
  const dialog = $('settings');
  const gear = $('open-settings');

  // ---------- Drawing (once: the update's state survives closing) ----------
  const slider = el('input', {
    id: 'volume-max', type: 'range', min: '10', max: '100', step: '5', value: '60',
    'aria-labelledby': 'volume-label', 'aria-describedby': 'volume-error volume-hint volume-warning', disabled: true,
  });
  const volumeValue = el('output', { class: 'volume-value', for: 'volume-max', 'aria-hidden': 'true', text: '…' });
  // Why the slider is greyed out when the volume could not be read (empty otherwise).
  const volumeError = el('p', { id: 'volume-error', class: 'field-error' });

  const versionCell = el('dd', { text: '…' });
  const batteryCell = el('dd', { text: '…' });
  const spaceCell = el('dd', { text: '…' });

  const fileInput = el('input', { type: 'file', accept: '.bin,application/octet-stream', hidden: true });
  const fileButton = el('button', { type: 'button', class: 'secondary', text: 'Choose the file (.bin)' });
  const progress = el('progress', { max: '1', value: '0', 'aria-label': 'Sending the update', hidden: true });
  const status = el('p', { class: 'update-status', role: 'status' });

  // The three settings after the volume. Each is hidden until the box sends it (older boxes).
  const modelSelect = el('select', { id: 'box-model', class: 'title-field', 'aria-describedby': 'box-model-note', disabled: true },
    ...MODELS.map((m) => el('option', { value: m.value, text: m.label })));
  const nameInput = el('input', {
    id: 'box-name', class: 'title-field', type: 'text', maxlength: NAME_MAX_BYTES, autocomplete: 'off',
    enterkeyhint: 'done', 'aria-describedby': 'box-name-error', disabled: true,
  });
  const nameError = el('p', { id: 'box-name-error', class: 'field-error', role: 'alert' });
  const knobBox = el('input', { id: 'knob-reversed', type: 'checkbox', 'aria-describedby': 'knob-note', disabled: true });
  const sections = {
    model: el('div', { class: 'settings-section', hidden: true },
      el('label', { for: 'box-model', class: 'settings-heading', text: 'Box model' }),
      modelSelect,
      el('p', { id: 'box-model-note', class: 'note', text: 'Changes the colors on the box’s screen.' })),
    name: el('div', { class: 'settings-section', hidden: true },
      el('label', { for: 'box-name', class: 'settings-heading', text: 'Name on this page (optional)' }),
      nameInput,
      nameError),
    volumeReversed: el('div', { class: 'settings-section', hidden: true },
      el('label', { class: 'check-row' }, knobBox, el('span', { class: 'settings-heading', text: 'Reverse the volume knob' })),
      el('p', { id: 'knob-note', class: 'note', text: 'Tick this if turning the knob clockwise makes the sound quieter.' })),
  };

  // "Close" in a bar stuck to the top, like a story's sheet (large text).
  // <div> rather than named <section>: no extra landmarks for screen readers.
  const body = el('div', { class: 'sheet-body' },
    el('div', { class: 'sheet-bar' },
      el('button', {
        type: 'button', class: 'sheet-close', 'aria-label': 'Close', onclick: () => dialog.close(),
      }, icon('close'))),
    el('div', { class: 'sheet-head settings-head' },
      el('h2', { id: 'settings-title', class: 'title', text: 'Settings' })),

    el('div', { class: 'settings-section' },
      el('div', { class: 'volume-row' },
        el('label', { id: 'volume-label', for: 'volume-max', class: 'settings-heading', text: 'Maximum volume' }),
        volumeValue),
      slider,
      volumeError,
      el('p', { id: 'volume-hint', class: 'note', text: 'The box’s volume knob never goes above this.' }),
      el('p', { id: 'volume-warning', class: 'note caution', text: 'With headphones, use children’s headphones limited to 85 dB.' })),

    sections.model,
    sections.name,
    sections.volumeReversed,

    el('div', { class: 'settings-section' },
      el('h3', { id: 'infos-title', class: 'settings-heading', text: 'Info' }),
      el('dl', { class: 'infos' },
        el('dt', { text: 'Version' }), versionCell,
        el('dt', { text: 'Battery' }), batteryCell,
        el('dt', { text: 'Free space' }), spaceCell,
        // Credit required by the voice model's license (CC BY 4.0); "Estelle" voice: CC0.
        VOICE_ENABLED && el('dt', { text: 'Announcement voice' }),
        VOICE_ENABLED && el('dd', { text: 'Pocket TTS by Kyutai (CC BY 4.0)' }))),

    el('details', { class: 'settings-section settings-update fold' },
      el('summary', { text: 'Update the box' }),
      el('div', { class: 'update-body' },
        el('p', { class: 'note', text: 'Don’t unplug or turn off the box during the update.' }),
        fileButton, progress, status)));

  dialog.append(body, fileInput);

  // ---------- Info ----------
  function renderInfo(info) {
    versionCell.textContent = info ? String(info.version) : '…';
    batteryCell.textContent = info ? batteryLabel(info.battery) : '…';
    spaceCell.textContent = info ? spaceLabel(info) : '…';
  }

  // ---------- Settings ----------
  let saved = null;    // last volume confirmed by the box
  let saveTimer = 0;
  let updating = false;

  function showVolume(pct) {
    const text = volumeLabel(pct);
    volumeValue.textContent = text;
    slider.setAttribute('aria-valuetext', text);
  }

  function setVolume(pct) {
    slider.value = String(pct);
    showVolume(Number(slider.value));
  }

  // The other three: how each control is read and written, its last confirmed value and its timer.
  const extra = [
    { key: 'model', control: modelSelect, delay: SAVE_DELAY_MS,
      read: () => modelSelect.value, write: (v) => { modelSelect.value = v; } },
    { key: 'name', control: nameInput, delay: 0,
      read: () => cleanTitle(nameInput.value), write: (v) => { nameInput.value = v; } },
    { key: 'volumeReversed', control: knobBox, delay: SAVE_DELAY_MS,
      read: () => knobBox.checked, write: (v) => { knobBox.checked = v; } },
  ].map((s) => ({ ...s, saved: null, sending: null, timer: 0 }));

  const putSettings = (body) => link.request('/api/settings', {
    method: 'PUT', headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(body),
  });

  function showName(text) {
    nameError.textContent = text;
    if (text) nameInput.setAttribute('aria-invalid', 'true');
    else nameInput.removeAttribute('aria-invalid');
  }

  // Asked again every time the sheet opens: a failure is said in the panel, under the greyed-out
  // slider.
  async function loadSettings() {
    try {
      const settings = await link.request('/api/settings');
      saved = settings.volumeMaxPct;
      setVolume(saved);
      slider.disabled = updating;
      volumeError.textContent = '';
      const supported = supportedSettings(settings);
      for (const s of extra) {
        const known = supported.includes(s.key);
        sections[s.key].hidden = !known;
        if (!known) {
          s.saved = null;
          continue;
        }
        // A name being typed is not overwritten.
        const typing = document.activeElement === s.control && s.key === 'name' && s.saved !== null && s.read() !== s.saved;
        s.saved = settings[s.key];
        if (!typing) s.write(s.saved);
        s.control.disabled = updating;
      }
      showName('');
      if (supported.includes('name')) applyName(settings.name);
    } catch (err) {
      if (saved === null) volumeError.textContent = volumeUnavailable(err instanceof BoxUnreachable, err.message);
      showMessage(err.message, 'error');  // sleeping box: the sleep message, and the banner
    }
  }

  async function saveVolume() {
    saveTimer = 0;
    const wanted = Number(slider.value);
    if (wanted === saved) return;
    try {
      const settings = await putSettings({ volumeMaxPct: wanted });
      saved = settings.volumeMaxPct;
      if (Number(slider.value) === wanted) setVolume(saved);
      showMessage(`Maximum volume: ${volumeLabel(saved)}.`);
    } catch (err) {
      // "Invalid setting" or sleeping box: the slider takes the box's value back.
      if (Number(slider.value) === wanted) setVolume(saved);
      showMessage(err.message, 'error');
    }
  }

  async function saveSetting(s) {
    s.timer = 0;
    if (s.saved === null) return;  // never read: nothing to compare with
    const wanted = s.read();
    if (wanted === s.saved || wanted === s.sending) return;
    if (s.key === 'name' && nameTooLong(wanted)) {
      showName(NAME_TOO_LONG);
      return;
    }
    s.sending = wanted;
    try {
      const settings = await putSettings({ [s.key]: wanted });
      s.saved = settings[s.key] ?? wanted;
      if (s.read() === wanted) s.write(s.saved);
      if (s.key === 'name') applyName(s.saved);
      showMessage(settingSavedMessage(s.key, s.saved));
    } catch (err) {
      // The control takes the box's value back; a typed name stays, to be tried again.
      if (s.key !== 'name' && s.read() === wanted) s.write(s.saved);
      showMessage(err.message, 'error');
    } finally {
      s.sending = null;
    }
  }

  function scheduleSave(s) {
    clearTimeout(s.timer);
    s.timer = setTimeout(() => saveSetting(s), s.delay);
  }

  slider.addEventListener('input', () => showVolume(Number(slider.value)));
  slider.addEventListener('change', () => {
    clearTimeout(saveTimer);
    saveTimer = setTimeout(saveVolume, SAVE_DELAY_MS);
  });
  // "change" covers leaving the name field; Enter is handled too.
  for (const s of extra) s.control.addEventListener('change', () => scheduleSave(s));
  nameInput.addEventListener('keydown', (e) => {
    if (e.key !== 'Enter' || e.isComposing) return;
    e.preventDefault();
    scheduleSave(extra.find((s) => s.key === 'name'));
  });
  nameInput.addEventListener('input', () => showName(nameTooLong(cleanTitle(nameInput.value)) ? NAME_TOO_LONG : ''));

  // ---------- Update ----------
  function setStatus(text) {
    if (status.textContent !== text) status.textContent = text;
  }

  function setUpdating(on) {
    updating = on;
    if (on) fileButton.setAttribute('aria-disabled', 'true');
    else fileButton.removeAttribute('aria-disabled');
    slider.disabled = on || saved === null;
    for (const s of extra) s.control.disabled = on || s.saved === null;
    progress.hidden = !on;
  }

  async function update(file) {
    const before = getInfo() && getInfo().version;
    setUpdating(true);
    progress.value = 0;
    setStatus(UPDATE_WAITING);  // replaced right away if nothing is being sent
    const form = new FormData();
    form.append('file', file, file.name);
    let result;
    try {
      result = await runUpdate({
        link, form, before, fetchInfo, sleep, now: () => Date.now(),
        pollMs: REBOOT_POLL_MS, waitMs: REBOOT_WAIT_MS,
        onStart: () => setStatus('Sending the update: 0%'),
        onProgress: (p) => {
          progress.value = p;
          setStatus(`Sending the update: ${Math.round(p * 100)}%`);
        },
        onSent: (reply) => {
          showMessage((reply && reply.message) || UPDATE_SENT);
          progress.hidden = true;
          setStatus(REBOOTING);
        },
      });
    } catch (err) {
      setUpdating(false);
      setStatus('');
      showMessage(err.message, 'error');
      return;
    }
    setUpdating(false);
    setStatus(result.message);
    if (!result.ok) {
      showMessage(result.message, 'error');
      return;
    }
    showMessage(result.message);
    refreshInfo().then(renderInfo, () => {});
    loadSettings();
  }

  fileButton.addEventListener('click', () => {
    if (updating) return;
    fileInput.value = '';
    fileInput.click();
  });
  fileInput.addEventListener('change', () => {
    const file = fileInput.files && fileInput.files[0];
    fileInput.value = '';
    if (file && !updating) update(file);
  });

  // ---------- Open, close ----------
  // A tap beside the sheet closes it.
  dialog.addEventListener('click', (e) => {
    if (e.target !== dialog) return;
    const r = dialog.getBoundingClientRect();
    const inside = e.clientX >= r.left && e.clientX <= r.right && e.clientY >= r.top && e.clientY <= r.bottom;
    if (!inside) dialog.close();
  });

  dialog.addEventListener('close', () => {
    if (saveTimer) {  // a volume just chosen is not lost
      clearTimeout(saveTimer);
      saveVolume();
    }
    for (const s of extra) {  // nor a name typed just before closing
      clearTimeout(s.timer);
      saveSetting(s);
    }
    gear.focus();
  });

  function open() {
    renderInfo(getInfo());
    if (!dialog.open) dialog.showModal();
    dialog.scrollTop = 0;
    // During the reboot the box does not answer: ask nothing, the panel keeps its state.
    if (updating) return;
    refreshInfo().then(renderInfo, () => {});
    loadSettings();
  }

  return { open };
}
