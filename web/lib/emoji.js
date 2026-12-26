// Emojis offered for a cover, and picking a single grapheme from free input.

export const STORY_EMOJIS = [
  '🐺', '🐷', '🦊', '🐢', '🐻', '🐰', '🦁', '🐘',
  '🐭', '🐱', '🐶', '🦆', '🐸', '🦉', '🐉', '🦄',
  '🏰', '👑', '🚀', '🌙', '⭐', '🌳', '⛵', '🎈',
];

// Non-blank graphemes of an input: a composed emoji stays whole.
function graphemes(text) {
  const segmenter = new Intl.Segmenter(undefined, { granularity: 'grapheme' });
  return [...segmenter.segment(String(text))].map((s) => s.segment).filter((s) => s.trim() !== '');
}

// The first one (pasted text), '' if there is none.
export function firstGrapheme(text) {
  return graphemes(text)[0] || '';
}

// The last one (keyboard input: what was just typed replaces the previous choice).
export function lastGrapheme(text) {
  return graphemes(text).at(-1) || '';
}
