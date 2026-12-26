// Tracking an upload of several stories: progress, time left, resuming after a cut.
// Pure functions, tested under Node.

// Share of the batch sent, in bytes: the finished stories, plus the share of the current one.
export function batchRatio(sizes, index, fraction) {
  const total = sizes.reduce((a, b) => a + b, 0);
  if (!total) return 0;
  const done = sizes.slice(0, index).reduce((a, b) => a + b, 0) + (sizes[index] || 0) * fraction;
  return Math.min(1, done / total);
}

// Seconds left at the pace held so far (pauses not counted); null as long as it is too early to
// say honestly.
export function remainingSeconds(activeSeconds, ratio) {
  if (activeSeconds < 15 || ratio < 0.005) return null;
  return activeSeconds * (1 - ratio) / ratio;
}

// 40 -> "less than a minute left"; 200 -> "about 4 min left"; 4000 -> "about 1 h 10 min left".
export function remainingLabel(seconds) {
  if (seconds === null) return '';
  if (seconds < 55) return 'less than a minute left';
  const minutes = Math.ceil(seconds / 60);
  if (minutes < 60) return `about ${minutes} min left`;
  const rounded = Math.ceil(minutes / 5) * 5;
  const rest = rounded % 60;
  return `about ${Math.floor(rounded / 60)} h` + (rest ? ` ${rest} min` : '') + ' left';
}

// Cut right after the upload: the box may have kept the story without being able to say so. An
// unknown story (known: ids from before the attempt) with the same number of bytes is that one:
// sending it again would make a duplicate.
export function alreadySent(stories, known, size) {
  return stories.find((s) => !known.has(s.id) && s.audioBytes === size) || null;
}

// One story, until it is on the box. Cut (isCut): pause() waits for the box to come back (and
// rejects on stop), then we start over, unless the list shows it is already there. Any other error
// is passed on as is. A story that keeps being cut is given up after maxTries attempts, with the
// cut error.
// known.ids: the box's stories at the start of the batch, then those it adds. known.mine: all
// those added during the visit. trace.before (kept with the story): what the box had before the
// cut attempt; sent again later, after "Stop", it is still recognized.
export async function deliver({ send, list, pause, isCut, known, trace, size, maxTries = 6 }) {
  for (let tries = 1; ; tries++) {
    try {
      let id = null;
      if (!known.ids) known.ids = new Set((await list()).map((s) => s.id));
      if (trace.before) id = alreadySent(await list(), new Set([...trace.before, ...known.mine]), size)?.id || null;
      if (!id) id = (await send()).id;
      trace.before = null;
      known.ids.add(id);
      known.mine.add(id);
      return id;
    } catch (err) {
      if (!isCut(err)) throw err;
      if (known.ids && !trace.before) trace.before = new Set(known.ids);
      if (tries >= maxTries) throw err;
      await pause();
    }
  }
}

// Body of a direct upload (POST /api/stories/raw): one JSON line with the title and the size of
// each file, then the files end to end. The box reads it much faster than a form.
export function storyBody({ title, audio, announcement = null, cover = null }) {
  const wav = announcement || new Blob([]);
  const image = new Blob(cover ? [cover] : []);
  const head = JSON.stringify({ title, audio: audio.size, announcement: wav.size, cover: image.size });
  return new Blob([head, '\n', audio, wav, image], { type: 'application/octet-stream' });
}
