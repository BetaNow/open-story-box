// The link with the box: the only place where the page talks to it.
// Nothing touches window/document at load time; everything that deals with time
// and network is injected, so the tests run under Node.
import { ASLEEP_BANNER, SCREEN_OFF, UPLOAD_ABORTED, boxErrorMessage } from './labels.js';

export class BoxUnreachable extends Error {
  constructor() {
    super(ASLEEP_BANNER);
    this.name = 'BoxUnreachable';
  }
}

// An upload died while the page was hidden (locked iPhone, sleeping Mac) and the box still
// answers: the message says to keep the screen on, not that its WiFi is off.
export class ScreenOff extends Error {
  constructor() {
    super(SCREEN_OFF);
    this.name = 'ScreenOff';
  }
}

// Times the page was hidden (screen off, other tab, sleeping Mac). app.js keeps it up to date
// from visibilitychange; since(t): the page is hidden, or has been since time t.
export function createHiddenLog() {
  let hidden = false;
  let hiddenAt = -Infinity;  // last change from visible to hidden
  return {
    change(isHidden, t) {
      if (isHidden && !hidden) hiddenAt = t;
      hidden = isHidden;
    },
    since(t) {
      return hidden || hiddenAt >= t;
    },
  };
}

// hiddenSince(t) (optional, given by the page): has the page been hidden since time t?
// stallMs: upload without progress before 100%; replyMs: answer expected after 100%.
// A refusal from the box: its message, and the HTTP status for callers that need it.
function refusal(message, status) {
  return Object.assign(new Error(message), { status });
}

export function createBoxLink(opts) {
  const {
    fetchFn, now, setTimer, clearTimer, onState, onWake, hiddenSince,
    timeoutMs = 20000, retryMs = 5000, idleMs = 1500000, stallMs = 30000, replyMs = 60000,
  } = opts;

  let state = 'connecting';
  let lastContact = null;
  let retryTimer = null;
  let retryInFlight = false;
  let rebooting = false;  // update sent: the box is rebooting, its silence is expected
  let uploading = false;  // an upload is running (only one at a time)
  const turns = [];       // uploads waiting for their turn (start functions)
  let held = [];          // requests waiting for the uploads and the reboot to end

  function setState(next) {
    if (next === state) return;
    state = next;
    if (onState) onState(state);
  }

  // The box answered (even with an error): it is awake.
  function markContact() {
    const wasAsleep = state === 'asleep';
    lastContact = now();
    setState('awake');
    if (wasAsleep) {
      stopRetry();
      if (onWake) onWake();
    }
  }

  // Network failure or timeout: its WiFi has probably turned off.
  function markUnreachable() {
    if (rebooting) return;  // expected silence: no banner, no retries, no wake-up message
    setState('asleep');
    startRetry();
  }

  function stopRetry() {
    if (retryTimer !== null) { clearTimer(retryTimer); retryTimer = null; }
  }

  function startRetry() {
    if (rebooting || retryTimer !== null || retryInFlight) return;
    retryTimer = setTimer(retryTick, retryMs);
  }

  async function retryTick() {
    retryTimer = null;
    if (state !== 'asleep' || rebooting) return;
    retryInFlight = true;
    try {
      await fetchWithTimeout('/api/info', {});
      retryInFlight = false;
      if (state === 'asleep') markContact();
    } catch {
      retryInFlight = false;
      if (state === 'asleep') startRetry();  // except during a reboot (startRetry)
    }
  }

  async function fetchWithTimeout(path, options) {
    const controller = new AbortController();
    const timer = setTimer(() => controller.abort(), timeoutMs);
    try {
      const res = await fetchFn(path, { cache: 'no-store', ...options, signal: controller.signal });
      // The body counts in the timeout. Cut on the way (or truncated): the box did not answer.
      let data = null;
      try {
        data = await res.json();
      } catch (err) {
        if (res.ok || !(err instanceof SyntaxError)) throw err;  // a refusal without JSON keeps its code
      }
      return { res, data };
    } finally {
      clearTimer(timer);
    }
  }

  // The box serves one request at a time: a request made during an upload would wait behind it,
  // and a long upload would push it past its timeout (a false "WiFi off"). So it leaves when the
  // uploads are done (and, after an update, when the box is back); its timeout only counts from
  // then. Otherwise it leaves right away.
  const busy = () => uploading || turns.length > 0 || rebooting;

  function request(path, options = {}) {
    if (!busy()) return send(path, options);
    return new Promise((resolve) => held.push(resolve)).then(() => send(path, options));
  }

  // An upload or the reboot is over: the next upload, else the held requests.
  function proceed() {
    if (uploading || rebooting) return;
    if (turns.length) {
      turns.shift()();
      return;
    }
    const waiting = held;
    held = [];
    for (const go of waiting) go();
  }

  async function send(path, options) {
    let res;
    let data;
    try {
      ({ res, data } = await fetchWithTimeout(path, options));
    } catch {
      markUnreachable();
      throw new BoxUnreachable();
    }
    markContact();
    if (!res.ok) throw refusal((data && data.error) || boxErrorMessage(res.status), res.status);
    return data;
  }

  async function check() {
    try {
      await request('/api/info');
      return true;
    } catch (e) {
      return !(e instanceof BoxUnreachable);
    }
  }

  function refreshState() {
    if (state === 'awake' && now() - lastContact >= idleMs) setState('maybe-asleep');
  }

  // Upload with progress. One at a time: a second one ("Make announcement" or "Update the box"
  // while stories are being added) waits its turn; in the box's queue it would make no
  // progress. onStart() is called when it really leaves.
  // Watchdog (the running upload only): without progress for stallMs before 100%, the box has
  // turned off or lost WiFi (it drops a dead connection itself in 10 to 15 s): the upload is
  // stopped and counts as unreachable. After 100% the box files the story and then answers:
  // replyMs, much wider (cutting a slow answer would send the story twice).
  // Every outcome (answer, network failure, stop) settles the promise: it never waits forever.
  function upload(url, form, onProgress, onStart) {
    return new Promise((resolve, reject) => {
      const go = () => transfer(url, form, onProgress, onStart, resolve, reject);
      if (busy()) turns.push(go);
      else go();
    });
  }

  function transfer(url, form, onProgress, onStart, resolve, reject) {
    uploading = true;
    const startedAt = now();
    let open = true;  // a single outcome per upload
    let watchdog = null;
    const xhr = new XMLHttpRequest();

    const disarm = () => {
      if (watchdog !== null) { clearTimer(watchdog); watchdog = null; }
    };
    const arm = (ms) => {
      disarm();
      watchdog = setTimer(stalled, ms);
    };
    // End of the upload: the next upload or the held requests leave just before the outcome.
    const settle = (fn, value) => {
      uploading = false;
      proceed();
      fn(value);
    };
    const close = () => {
      if (!open) return false;
      open = false;
      disarm();
      return true;
    };
    const succeed = (data) => { if (close()) settle(resolve, data); };
    const fail = (err) => { if (close()) settle(reject, err); };

    // Network failure, timeout or stalled upload. If the page was hidden during the upload (locked
    // iPhone: iOS suspends the page and the upload dies), the box may not be asleep: a check
    // decides before the banner is shown. During an update, silence is expected: no check.
    const lost = () => {
      if (!close()) return;
      if (rebooting || !hiddenSince || !hiddenSince(startedAt)) {
        markUnreachable();
        settle(reject, new BoxUnreachable());
        return;
      }
      // The upload keeps its place during the check: nothing gets ahead of it.
      send('/api/info', {}).then(
        () => settle(reject, new ScreenOff()),
        (err) => settle(reject, err instanceof BoxUnreachable ? err : new ScreenOff()));
    };

    function stalled() {
      watchdog = null;
      lost();
      xhr.abort();  // its onabort changes nothing now: the outcome is already chosen
    }

    xhr.open('POST', url);
    xhr.upload.onprogress = (e) => {
      if (!open) return;
      if (e.lengthComputable && onProgress) onProgress(e.loaded / e.total);
      arm(e.lengthComputable && e.loaded >= e.total ? replyMs : stallMs);
    };
    xhr.onload = () => {
      if (!open) return;
      markContact();
      let data = null;
      try { data = JSON.parse(xhr.responseText); } catch { /* no JSON */ }
      if (xhr.status >= 200 && xhr.status < 300) succeed(data);
      else fail(refusal((data && data.error) || (xhr.status === 507 ? 'Card full' : boxErrorMessage(xhr.status)), xhr.status));
    };
    xhr.onerror = lost;
    xhr.ontimeout = lost;
    // Stopped by the browser: nothing is learned about the box, its state does not change.
    xhr.onabort = () => fail(new Error(UPLOAD_ABORTED));
    arm(stallMs);
    try {
      if (onStart) onStart();
      xhr.send(form);
    } catch (err) {
      fail(err);  // never left: what follows (uploads, requests) does not stay stuck
    }
  }

  // Box update: while it reboots, its failures do not make it count as asleep (upload cut at
  // 100%), and the page's requests and uploads wait for its return (tab coming back to the front,
  // next story of an upload). Whoever started the update decides with endReboot(returned):
  // true -> awake, without a wake-up message; false -> asleep, with the usual banner and retries;
  // null (nothing learned: upload stopped by the browser, or refused) -> the previous state stays,
  // retries included if it was asleep.
  function beginReboot() {
    rebooting = true;
    stopRetry();
  }

  function endReboot(returned) {
    rebooting = false;
    if (returned === true) {
      lastContact = now();
      setState('awake');
    } else if (returned === false) {
      markUnreachable();
    } else if (state === 'asleep') {
      startRetry();
    }
    proceed();
  }

  return {
    get state() { return state; },
    request, check, refreshState, upload, beginReboot, endReboot,
  };
}

// Queue: never more than `concurrency` tasks running; a task that fails
// does not block the next one.
export function createQueue(concurrency = 1) {
  let running = 0;
  const waiting = [];

  function next() {
    while (running < concurrency && waiting.length) {
      const { task, resolve, reject } = waiting.shift();
      running++;
      Promise.resolve().then(task).then(resolve, reject).finally(() => { running--; next(); });
    }
  }

  return {
    run(task) {
      return new Promise((resolve, reject) => {
        waiting.push({ task, resolve, reject });
        next();
      });
    },
  };
}
