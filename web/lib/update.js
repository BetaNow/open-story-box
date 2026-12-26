// Box update: send the file, then wait for the box to reboot (no display, tested under Node).
// While waiting, the box does not answer: the link is put in "reboot" mode so that its silence
// shows neither the "WiFi off" banner nor "connected again", and the page's requests and uploads
// wait for its return.
import { BoxUnreachable } from './box.js';
import { updatedMessage, WIFI_GESTURE } from './labels.js';

// The box turns its WiFi back on by itself after an update, once; otherwise the gesture does.
export const REBOOT_SILENT = `The box isn’t answering yet after the update. Wait a little. If nothing happens, turn its WiFi on again: ${WIFI_GESTURE}.`;

// Returns { ok: true, info, message, reply } when the box is back (message: the version),
// { ok: false, message } if it stays silent for waitMs. A refused upload is thrown again as is.
// fetchInfo(): a direct request to /api/info (outside the link), null or failing as long as the
// box is not back. onStart(): the upload leaves (a story upload in progress goes first).
// Reboot mode only starts when the upload leaves: it does not hide the failure of a story sent
// before; it always ends, even on an unexpected error (finally).
export async function runUpdate({
  link, form, before, fetchInfo, sleep, now, onProgress, onStart, onSent,
  pollMs = 2000, waitMs = 60000,
}) {
  let sent = 0;
  let reply = null;
  let returned = null;  // for endReboot: true back, false silent, null nothing learned
  try {
    try {
      reply = await link.upload('/api/update', form,
        (p) => { sent = p; if (onProgress) onProgress(p); },
        () => { link.beginReboot(); if (onStart) onStart(); });
    } catch (err) {
      // Everything left and then the box went silent: it is already rebooting. Otherwise the upload
      // failed: unreachable -> asleep; stopped by the browser or refused -> the previous state.
      if (!(err instanceof BoxUnreachable) || sent < 1) {
        if (err instanceof BoxUnreachable) returned = false;
        throw err;
      }
    }
    if (onSent) onSent(reply);
    const end = now() + waitMs;
    while (now() < end) {
      await sleep(pollMs);
      try {
        const info = await fetchInfo();
        if (info) {
          returned = true;
          return { ok: true, info, message: updatedMessage(info.version, before), reply };
        }
      } catch { /* not back yet */ }
    }
    returned = false;
    return { ok: false, message: REBOOT_SILENT };
  } finally {
    link.endReboot(returned);
  }
}
