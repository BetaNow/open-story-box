// "Where to find stories": a short sheet (its text is in index.html). Here, open and close it.
import { $ } from '../lib/dom.js';

export function mountHelp() {
  const dialog = $('help');
  const opener = $('open-help');

  $('help-close').addEventListener('click', () => dialog.close());
  dialog.addEventListener('click', (e) => {  // a tap beside it closes
    if (e.target !== dialog) return;
    const r = dialog.getBoundingClientRect();
    if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom) dialog.close();
  });

  opener.addEventListener('click', () => {
    dialog.showModal();
    dialog.scrollTop = 0;
    $('help-title').focus({ preventScroll: true });  // screen readers read the title first
  });
  dialog.addEventListener('close', () => opener.focus());
}
