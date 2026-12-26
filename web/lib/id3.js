// Reads the title (TIT2) and the cover (APIC) from the ID3v2.3 / v2.4 tag of an MP3.
// Only reads the start of the file: passing `await file.slice(0, n).arrayBuffer()` is enough.

const synchsafe = (b, i) => ((b[i] & 0x7f) << 21) | ((b[i + 1] & 0x7f) << 14) | ((b[i + 2] & 0x7f) << 7) | (b[i + 3] & 0x7f);
const be32 = (b, i) => ((b[i] << 24) | (b[i + 1] << 16) | (b[i + 2] << 8) | b[i + 3]) >>> 0;

const ENCODINGS = ['iso-8859-1', 'utf-16', 'utf-16be', 'utf-8'];

function decodeText(enc, bytes) {
  let end = bytes.length;
  // Drop the trailing zeros (1 byte in ISO/UTF-8, 2 in UTF-16).
  const wide = enc === 1 || enc === 2;
  while (end >= (wide ? 2 : 1) && bytes[end - 1] === 0 && (!wide || bytes[end - 2] === 0)) end -= wide ? 2 : 1;
  const text = new TextDecoder(ENCODINGS[enc] || 'iso-8859-1').decode(bytes.subarray(0, end));
  return text.replace(/^﻿/, '').replace(/\0.*$/s, '').trim();
}

// Position just after a zero-terminated string (1 or 2 bytes depending on the encoding).
function skipTerminated(b, i, enc) {
  if (enc === 1 || enc === 2) {
    while (i + 1 < b.length && !(b[i] === 0 && b[i + 1] === 0)) i += 2;
    return i + 2;
  }
  while (i < b.length && b[i] !== 0) i++;
  return i + 1;
}

export function readId3(arrayBuffer) {
  const none = { title: null, picture: null };
  const b = new Uint8Array(arrayBuffer);
  if (b.length < 10 || b[0] !== 0x49 || b[1] !== 0x44 || b[2] !== 0x33) return none;  // "ID3"
  const version = b[3];
  if (version !== 3 && version !== 4) return none;
  const flags = b[5];
  const end = Math.min(b.length, 10 + synchsafe(b, 6));
  let i = 10;
  if (flags & 0x40) i += version === 4 ? synchsafe(b, 10) : 4 + be32(b, 10);  // extended header
  const result = { title: null, picture: null };
  while (i + 10 <= end) {
    if (b[i] === 0) break;  // padding
    const id = String.fromCharCode(b[i], b[i + 1], b[i + 2], b[i + 3]);
    const size = version === 4 ? synchsafe(b, i + 4) : be32(b, i + 4);
    const formatFlags = b[i + 9];
    let start = i + 10;
    const stop = start + size;
    if (size <= 0 || stop > end) break;
    if (version === 4 && (formatFlags & 0x01)) start += 4;  // data length indicator
    const compressedOrEncrypted = version === 4 ? (formatFlags & 0x0c) : (formatFlags & 0xc0);
    if (!compressedOrEncrypted) {
      const data = b.subarray(start, stop);
      if (id === 'TIT2' && result.title === null && data.length > 1) {
        const t = decodeText(data[0], data.subarray(1));
        if (t) result.title = t;
      } else if (id === 'APIC' && result.picture === null && data.length > 4) {
        const enc = data[0];
        let j = skipTerminated(data, 1, 0);  // MIME type, always ISO-8859-1
        const mime = new TextDecoder('iso-8859-1').decode(data.subarray(1, j - 1)).toLowerCase() || 'image/jpeg';
        j += 1;  // picture type
        j = skipTerminated(data, j, enc);  // description
        if (j < data.length) result.picture = { mime: mime.includes('/') ? mime : 'image/' + mime, data: data.slice(j) };
      }
    }
    i = stop;
  }
  return result;
}
