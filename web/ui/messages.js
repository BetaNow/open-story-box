// Messages at the bottom of the screen and top banner ("WiFi off", no SD card).
// The live regions (#message-info, #message-error, #asleep) stay in the page, empty at rest: a
// live region must exist before we write in it. Two fixed regions rather than one that would
// change role (WebKit and VoiceOver do not follow that change): polite for a success, immediate
// for an error.
import { $, el } from '../lib/dom.js';
import { ASLEEP_BANNER, NO_CARD_BANNER, messageDuration } from '../lib/labels.js';

let zone = null;      // #message (both regions), kept here: a redrawn sheet may have detached it
let hideTimer = 0;
let writeTimer = 0;
let watching = false;
let asleep = false;
let noCard = false;

// While a sheet (modal <dialog>) is open, the rest of the page is inert and hidden behind it: the
// message regions move into the sheet, then come back to the page (with the current message) when
// the sheet closes.
function watchSheets() {
  if (watching) return;
  watching = true;
  document.addEventListener('close', (e) => {
    if (e.target.contains(zone)) document.body.append(zone);
  }, true);
}

function clear() {
  for (const region of zone.children) region.replaceChildren();
}

// kind: 'info' (polite) or 'error' (immediate). Duration depends on the length.
export function showMessage(text, kind = 'info') {
  zone ??= $('message');
  const error = kind === 'error';
  watchSheets();
  clearTimeout(hideTimer);
  clearTimeout(writeTimer);
  const write = () => {
    clear();
    $(error ? 'message-error' : 'message-info').append(el('p', { class: error ? 'toast error' : 'toast', text }));
    hideTimer = setTimeout(clear, messageDuration(text, kind));
  };
  const host = document.querySelector('dialog[open]') || document.body;
  if (zone.parentNode === host) {
    write();
  } else {
    clear();
    host.append(zone);
    writeTimer = setTimeout(write, 100);  // let VoiceOver discover the moved regions
  }
}

// A single banner: "WiFi off" wins over the missing SD card.
function renderBand() {
  const band = $('asleep');
  const text = asleep ? ASLEEP_BANNER : noCard ? NO_CARD_BANNER : '';
  if (band.textContent === text) return;
  if (text) band.replaceChildren(el('p', { class: 'band', text }));
  else band.replaceChildren();
}

export function setAsleepBanner(visible) {
  asleep = visible;
  renderBand();
}

export function setNoCardBanner(visible) {
  noCard = visible;
  renderBand();
}
