// Story titles and colors (same rules as the box and tools/seed_sd.py).

// "03 - The fox story.mp3" -> "The fox story"
export function titleFromFilename(name) {
  let base = String(name).normalize('NFC').trim().replace(/\.[^.]*$/, '');
  base = base.replace(/^\s*\d{1,3}\s*[-._]\s*/, '').replace(/_/g, ' ');
  return base.replace(/\s+/g, ' ').trim();
}

// The box's RGB565 palette (firmware/lib/storybox_core/src/text.cpp).
const PALETTE = [0xF800, 0xFD20, 0xFFE0, 0x07E0, 0x07FF, 0x001F, 0x781F, 0xF81F];
const COLOR_NAMES = ['red', 'orange', 'yellow', 'green', 'cyan', 'blue', 'purple', 'magenta'];

function hexFrom565(c) {
  const r = Math.floor(((c >> 11) & 0x1f) * 255 / 31);
  const g = Math.floor(((c >> 5) & 0x3f) * 255 / 63);
  const b = Math.floor((c & 0x1f) * 255 / 31);
  return '#' + [r, g, b].map((v) => v.toString(16).padStart(2, '0')).join('');
}

// The box's 8 colors, named, in palette order.
export const BOX_COLORS = PALETTE.map((c, i) => ({ name: COLOR_NAMES[i], hex: hexFrom565(c) }));

// 32-bit FNV-1a of the id, modulo 8: same color as the box's screen.
export function colorIndexForId(id) {
  let h = 0x811c9dc5;
  for (const byte of new TextEncoder().encode(String(id))) {
    h ^= byte;
    h = Math.imul(h, 0x01000193) >>> 0;
  }
  return h % 8;
}

export function colorForId(id) {
  return BOX_COLORS[colorIndexForId(id)].hex;
}

// An MP3 file: .mp3 extension or audio/mpeg type.
export function isMp3(file) {
  return /\.mp3$/i.test(file.name) || file.type === 'audio/mpeg';
}
