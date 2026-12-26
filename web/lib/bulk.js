// Acting on several selected stories: one by one (the box serves one request at a time),
// stopping at the first error or on request. No display, tested under Node.
import { storyCount, quoted, deleteQuestion } from './labels.js';

// act(item) -> Promise; onStep(index, item) before each; stopped() -> should we stop here?
// Returns what is done, and the story that failed with its error (null otherwise).
export async function runEach(items, act, { onStep = () => {}, stopped = () => false } = {}) {
  const done = [];
  for (const [index, item] of items.entries()) {
    if (stopped()) break;
    onStep(index, item);
    try {
      await act(item);
    } catch (error) {
      return { done, failed: item, error };
    }
    done.push(item);
  }
  return { done, failed: null, error: null };
}

const DONE = {
  delete: (n) => storyCount(n) + ' deleted',
  voice: (n) => (n === 1 ? '1 announcement made' : `${n} announcements made`),
};

// The result in one go. "2 stories deleted."; stopped: "Stopped: 1 story deleted out of 5.";
// on failure: what is done, then the story and the reason.
export function bulkSummary(kind, { done, failed, error }, total) {
  const text = DONE[kind](done.length);
  if (failed) return (done.length ? text + '. ' : '') + `${quoted(failed.title)}: ${error.message}`;
  if (done.length < total) return done.length ? `Stopped: ${text} out of ${total}.` : 'Stopped: nothing changed.';
  return text + '.';
}

export function bulkDeleteQuestion(list) {
  return list.length === 1 ? deleteQuestion(list[0].title) : `Delete these ${list.length} stories from the box?`;
}

// The selected stories move together to the start or the end; each group keeps its order.
export function placeGroup(list, ids, toStart) {
  const chosen = list.filter((s) => ids.has(s.id));
  const others = list.filter((s) => !ids.has(s.id));
  return toStart ? [...chosen, ...others] : [...others, ...chosen];
}

// Announcements to make: the missing ones; if they all have one, they are all remade.
export function voiceTargets(list) {
  const missing = list.filter((s) => !s.hasAnnouncement);
  return missing.length ? missing : list;
}
