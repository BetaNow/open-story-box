// Covers: 240 × 240 pixels in big-endian RGB565 (115,200 bytes), the format the box's screen
// draws directly, line by line, without a JPEG decoder.

export const COVER_SIZE = 240;
export const COVER_BYTES = COVER_SIZE * COVER_SIZE * 2;

export function rgb565FromRgba(rgba) {
  const out = new Uint8Array(COVER_BYTES);
  for (let p = 0, o = 0; o < COVER_BYTES; p += 4, o += 2) {
    const v = ((rgba[p] >> 3) << 11) | ((rgba[p + 1] >> 2) << 5) | (rgba[p + 2] >> 3);
    out[o] = v >> 8;
    out[o + 1] = v & 0xff;
  }
  return out;
}

export function rgbaFromRgb565(bytes) {
  const n = Math.floor(bytes.length / 2);
  const out = new Uint8ClampedArray(n * 4);
  for (let i = 0; i < n; i++) {
    const v = (bytes[2 * i] << 8) | bytes[2 * i + 1];
    out[4 * i] = Math.round(((v >> 11) & 0x1f) * 255 / 31);
    out[4 * i + 1] = Math.round(((v >> 5) & 0x3f) * 255 / 63);
    out[4 * i + 2] = Math.round((v & 0x1f) * 255 / 31);
    out[4 * i + 3] = 255;
  }
  return out;
}

// Picture (JPEG, PNG...) -> cover: the square at the center, scaled to 240 × 240 (browser only).
// Read through an <img>: WebKit and Chromium apply the EXIF orientation there (portrait iPhone
// photo), dimensions and drawing included. Unreadable file: the promise is rejected.
export async function coverFromImage(blob) {
  const url = URL.createObjectURL(blob);
  try {
    const img = new Image();
    img.src = url;
    await img.decode();
    const w = img.naturalWidth;
    const h = img.naturalHeight;
    if (!w || !h) throw new Error('empty image');
    const side = Math.min(w, h);
    const canvas = document.createElement('canvas');
    canvas.width = canvas.height = COVER_SIZE;
    const ctx = canvas.getContext('2d');
    ctx.imageSmoothingQuality = 'high';
    ctx.drawImage(img, (w - side) / 2, (h - side) / 2, side, side, 0, 0, COVER_SIZE, COVER_SIZE);
    return rgb565FromRgba(ctx.getImageData(0, 0, COVER_SIZE, COVER_SIZE).data);
  } finally {
    URL.revokeObjectURL(url);
  }
}

// Cover -> picture the page can show (preview).
export function coverToCanvas(bytes) {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = COVER_SIZE;
  const ctx = canvas.getContext('2d');
  ctx.putImageData(new ImageData(rgbaFromRgb565(bytes), COVER_SIZE, COVER_SIZE), 0, 0);
  return canvas;
}

// Black or white, from the WCAG relative luminance of the background. Threshold 0.3: on any
// chosen color, the letter keeps a contrast of at least 3:1 (large text).
export function textColorFor(hex) {
  const lin = (i) => {
    const v = parseInt(hex.slice(1 + 2 * i, 3 + 2 * i), 16) / 255;
    return v <= 0.03928 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4;
  };
  const luminance = 0.2126 * lin(0) + 0.7152 * lin(1) + 0.0722 * lin(2);
  return luminance > 0.3 ? '#000000' : '#ffffff';
}

// Emoji (or letter) centered on a color -> cover (browser only).
export function coverFromEmoji(symbol, hex) {
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = COVER_SIZE;
  const ctx = canvas.getContext('2d');
  ctx.fillStyle = hex;
  ctx.fillRect(0, 0, COVER_SIZE, COVER_SIZE);
  ctx.font = '144px "Apple Color Emoji", "Segoe UI Emoji", "Noto Color Emoji", system-ui, sans-serif';
  ctx.textAlign = 'center';
  ctx.fillStyle = textColorFor(hex);  // no effect on a color emoji, useful for a letter
  // Centered on the actual drawing: a capital or a descender (g, p) also lands in the middle.
  const { actualBoundingBoxAscent: up, actualBoundingBoxDescent: down } = ctx.measureText(symbol);
  ctx.fillText(symbol, COVER_SIZE / 2, (COVER_SIZE + up - down) / 2);
  return rgb565FromRgba(ctx.getImageData(0, 0, COVER_SIZE, COVER_SIZE).data);
}
