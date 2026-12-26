// Reorder: send the order to the box. It refuses an order that does not hold exactly its stories
// (400): that happens when a story arrived during an upload. The page then reloads the list (the
// order on screen is merged into it, new ones at the end) and resends, without saying anything.
// No display, tested under Node.
import { BoxUnreachable } from './box.js';
import { ORDER_NOT_SAVED } from './labels.js';

const sameStories = (a, b) => a.length === b.length && b.every((s) => a.some((x) => x.id === s.id));

// order() -> stories in the order on screen; put(list) -> Promise (the PUT);
// refresh() -> Promise (reloads the list, which is merged into the order on screen).
// Returns the accepted list. One new attempt after the first refusal; more as long as each reload
// brings different stories (an upload of several files), at most maxTries sends in all.
// BoxUnreachable is passed on as is; any other failure gives ORDER_NOT_SAVED.
export async function sendOrder({ order, put, refresh, maxTries = 10 }) {
  let attempt = order();
  for (let tries = 1; ; tries++) {
    let failure;
    try {
      await put(attempt);
      return attempt;
    } catch (err) {
      if (err instanceof BoxUnreachable) throw err;
      failure = err;
    }
    if (tries >= maxTries) throw new Error(ORDER_NOT_SAVED, { cause: failure });
    try {
      await refresh();
    } catch (err) {
      if (err instanceof BoxUnreachable) throw err;
      throw new Error(ORDER_NOT_SAVED, { cause: err });
    }
    const next = order();
    if (tries > 1 && sameStories(next, attempt)) throw new Error(ORDER_NOT_SAVED, { cause: failure });
    attempt = next;
  }
}
