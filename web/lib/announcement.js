// An announcement for a story already on the box: a WAV is prepared (voice or your own
// recording), then sent. Two steps, two failure messages: an upload refused by the box does not
// blame the Internet connection. No display, tested under Node.
import { BoxUnreachable, ScreenOff } from './box.js';
import { announcementFailureMessage } from './labels.js';

// prepare() -> Promise<Blob>; send(wav) -> Promise; prepareFailed(err) -> text to show.
// On failure, the rejected error carries a message ready to show; BoxUnreachable is passed on as
// is (sleep message, and the banner the link has already shown), and so is ScreenOff (the screen
// turned off during the upload).
export async function prepareAndSend({ prepare, send, prepareFailed }) {
  let wav;
  try {
    wav = await prepare();
  } catch (err) {
    throw new Error(prepareFailed(err), { cause: err });
  }
  try {
    return await send(wav);
  } catch (err) {
    if (err instanceof BoxUnreachable || err instanceof ScreenOff) throw err;
    throw new Error(announcementFailureMessage('upload', err), { cause: err });
  }
}
