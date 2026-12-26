// Parents' page of the story box: start-up, link with the box, status line.
// All text coming from the box is inserted with textContent (el(…, { text })).
// The views (stories, action sheet, adding, settings) receive link, reload,
// getInfo and refreshInfo.
import { $, icon } from './lib/dom.js';
import { createBoxLink, createHiddenLog, BoxUnreachable } from './lib/box.js';
import { statusText, pageTitle, NO_CARD_BANNER } from './lib/labels.js';
import { createKeepAwake } from './lib/awake.js';
import { ttsAvailable, isComputer } from './lib/tts.js';
import { showMessage, setAsleepBanner, setNoCardBanner } from './ui/messages.js';
import { mountStories } from './ui/stories.js';
import { mountSheet } from './ui/sheet.js';
import { mountAdd } from './ui/add.js';
import { mountSettings } from './ui/settings.js';
import { mountHelp } from './ui/help.js';
import { mountBulk } from './ui/bulk.js';

const STATE_CHECK_MS = 60 * 1000;  // reads the time of the last exchange again, without asking the box

let stories = [];
let info = null;
let loaded = false;   // the list has been received at least once
let voiceOk = false;  // voice made in this page (computer only)
let title = pageTitle('');  // heading and tab title
let nameLoaded = false;

// Page hidden (locked iPhone, sleeping Mac, other tab): an upload that dies during that time does
// not blame the box as long as it answers (the link checks).
const hidden = createHiddenLog();
hidden.change(document.visibilityState === 'hidden', Date.now());

const link = createBoxLink({
  fetchFn: (url, options) => fetch(url, options),
  now: () => Date.now(),
  setTimer: (fn, ms) => setTimeout(fn, ms),
  clearTimer: (id) => clearTimeout(id),
  hiddenSince: hidden.since,
  onState: renderState,
  onWake: () => {
    reload().then(() => showMessage('The box is connected again.'), report);
  },
});

function renderState() {
  // As long as the list has not arrived, "connected · No stories" would be wrong.
  const state = link.state === 'awake' && !loaded ? 'connecting' : link.state;
  const status = $('status');
  status.dataset.state = state;
  status.querySelector('.status-text').textContent = statusText(state, stories.length);
  setAsleepBanner(state === 'asleep');
}

// The banner already says the box's WiFi is off; the other failures have their message.
function report(err) {
  if (!(err instanceof BoxUnreachable)) showMessage(err.message, 'error');
}

function cardMissing() {
  return Boolean(info) && info.sdOk === false;
}

// New info. Without an SD card, the banner says so and "Add stories" is disabled (reason read by
// screen readers); everything comes back as soon as the box finds its card. True if it changed.
function applyInfo(next) {
  const wasMissing = cardMissing();
  info = next;
  const missing = cardMissing();
  setNoCardBanner(missing);
  const add = $('add');
  add.disabled = missing;
  if (missing) add.setAttribute('aria-describedby', 'add-reason');
  else add.removeAttribute('aria-describedby');
  return missing !== wasMissing;
}

// The name from the settings, as heading and tab title. Plain text only, never markup.
function applyName(name) {
  nameLoaded = true;
  title = pageTitle(name);
  document.title = title;
  $('page-title').textContent = title;
}

// Info first: without a card, the empty list must not invite to add stories.
async function reload() {
  applyInfo(await link.request('/api/info'));
  const list = await link.request('/api/stories');
  stories = Array.isArray(list) ? list : [];
  loaded = true;
  renderStories();
  renderState();
  // Once per visit; the settings sheet keeps it up to date afterwards. A failure leaves "Story Box".
  if (!nameLoaded) await link.request('/api/settings').then((s) => applyName(s?.name), () => {});
}

function getInfo() {
  return info;
}

async function refreshInfo() {
  if (applyInfo(await link.request('/api/info')) && loaded) renderStories();
  return info;
}

function renderStories() {
  shelf.render(stories);
  sheet.sync(stories);
}

for (const node of document.querySelectorAll('[data-icon]')) node.prepend(icon(node.dataset.icon));
// Safari on iPhone only applies :active (touch feedback) if the page listens to touch.
document.addEventListener('touchstart', () => {}, { passive: true });
$('add-reason').textContent = NO_CARD_BANNER;

const sheet = mountSheet({
  link,
  voiceOk: () => voiceOk,
  reload,
  showMessage,
  cover: (story) => shelf.cover(story),
  forgetCover: (id) => shelf.forgetCover(id),
});

const awake = createKeepAwake();  // no falling asleep during an upload

const bulk = mountBulk({ link, voiceOk: () => voiceOk, reload, showMessage, awake, shelf: () => shelf });

const shelf = mountStories({
  link,
  computer: isComputer(navigator.userAgent, navigator.maxTouchPoints || 0),
  reload,
  showMessage,
  cardMissing,
  onSelection: (state) => bulk.update(state),
  locked: () => bulk.running(),
  openSheet: (story, index, triggerEl) => sheet.open(story, index, triggerEl),
});

// "Add stories", "To send" and the upload. Waiting files survive the box's WiFi turning off: they
// are sent again when it is connected again.
mountAdd({ link, voiceOk: () => voiceOk, reload, getInfo, refreshInfo, showMessage, awake, getTitle: () => title });

// Gear: maximum volume, box settings, info, update.
const settings = mountSettings({ link, getInfo, refreshInfo, showMessage, applyName });
$('open-settings').addEventListener('click', () => settings.open());
mountHelp();

// Never poll: each exchange keeps the box's WiFi on for 25 more minutes. On return, the status
// line first catches up ("may have turned off" after 25 min), then we check.
document.addEventListener('visibilitychange', () => {
  const isHidden = document.visibilityState === 'hidden';
  hidden.change(isHidden, Date.now());
  if (isHidden) return;
  link.refreshState();
  link.check();
});
setInterval(() => link.refreshState(), STATE_CHECK_MS);

async function start() {
  renderState();
  voiceOk = await ttsAvailable().catch(() => false);
  await reload().catch(report);
}
start();
