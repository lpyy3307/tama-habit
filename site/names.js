// site/names.js - names typed on this website. They travel inside the app file, in the place that main/main.c keeps
// free for them (s_inbox), so nothing on the device is written that an ordinary update would not write.
// Layout: main/bd_own.h. Checked by sim/names_test.mjs.
const MARK = new TextEncoder().encode('TAMA-NAMES-HERE\0'), MONSTERS = 8, CHARS = 8, BYTES = 24, ROWS = 13, NAME = 26 + CHARS * 30;
export const SIZE = 8 + MONSTERS * NAME, WIDEST = 60;

// fonts/names.bin, made by tools/lang/words.py: count, codes, then for each one its width and 13 rows of dots.
export function readFont(bytes) {
  const v = new DataView(bytes.buffer, bytes.byteOffset, bytes.length), n = v.getUint32(0, true), at = new Map();
  for (let i = 0; i < n; i++) at.set(v.getUint16(4 + 2 * i, true), 4 + 2 * n + 27 * i);
  return (code) => { const p = at.get(code); return p === undefined ? undefined : { code, advance: bytes[p], rows: Array.from({ length: ROWS }, (_, r) => v.getUint16(p + 1 + 2 * r, true)) }; };
}
let font;
export const loadFont = () => font ??= fetch(new URL('fonts/names.bin', import.meta.url)).then(async (r) => { if (!r.ok) throw new Error('The letters could not be loaded.'); return readFont(new Uint8Array(await r.arrayBuffer())); }).catch((e) => { font = undefined; throw e; });

export const tidy = (text) => text.normalize('NFC').replace(/[\uFF01-\uFF5E]/g, (c) => String.fromCharCode(c.charCodeAt(0) - 0xFEE0)).replace(/[\u2018\u2019]/g, "'").replace(/[\u201C\u201D]/g, '"').replace(/\s+/g, ' ').trim();

// { text, glyphs, width, problem }: problem is a sentence for the person who types, or empty.
export function look(typed, glyph) {
  const text = tidy(typed), all = [...text], glyphs = all.map((c) => glyph(c.codePointAt(0))), missing = all.filter((_, i) => !glyphs[i]);
  const width = glyphs.reduce((w, g) => w + (g?.advance ?? 0), 0);
  const problem = missing.length ? `The little screen cannot show ${missing[0]}` : all.length > CHARS || width > WIDEST ? 'Too long. Up to 8 letters, or 5 Chinese or Japanese characters.' : '';
  return { text, glyphs, width, problem };
}

const table = Uint32Array.from({ length: 256 }, (_, n) => { for (let i = 0; i < 8; i++) n = n >>> 1 ^ (n & 1 ? 0xEDB88320 : 0); return n; });
const crc = (bytes) => { let c = ~0; for (const b of bytes) c = c >>> 8 ^ table[(c ^ b) & 255]; return ~c >>> 0; };

// names[species] is a text or empty. Empty ones leave the name on the device as it is.
export function pack(names, glyph) {
  const out = new Uint8Array(SIZE), v = new DataView(out.buffer);
  names.forEach((typed, i) => {
    const { text, glyphs, problem } = look(typed ?? '', glyph), utf8 = new TextEncoder().encode(text), at = 8 + i * NAME;
    if (problem || utf8.length > BYTES) throw new Error(problem || 'That name is too long.');
    out[at] = utf8.length; out.set(utf8, at + 1);
    glyphs.filter((g) => g.code > 126).forEach((g, k) => {
      const p = at + 26 + 30 * k;
      v.setUint16(p, g.code, true); out[p + 2] = g.advance; g.rows.forEach((r, y) => v.setUint16(p + 4 + 2 * y, r, true));
    });
  });
  v.setUint32(4, crypto.getRandomValues(new Uint32Array(1))[0] || 1, true);
  v.setUint32(0, crc(out.subarray(4)), true);
  return out;
}

// Returns a copy of the app file with the names inside. The device refuses a file whose checksum or SHA-256 is wrong.
export async function intoApp(app, block) {
  const v = new DataView(app.buffer, app.byteOffset, app.length), wrong = () => new Error('This app file has no place for names.');
  if (app.length < 64 || app[0] !== 0xE9 || app[23] !== 1) throw wrong();
  let end = 24;
  for (let s = 0; s < app[1]; s++) { if (end + 8 > app.length) throw wrong(); end += 8 + v.getUint32(end + 4, true); }
  const check = end | 15;                                     // the last byte of a block of 16
  const found = [];
  for (let i = app.indexOf(MARK[0]); i >= 0; i = app.indexOf(MARK[0], i + 1)) if (MARK.every((b, k) => app[i + k] === b)) found.push(i + MARK.length);
  if (check + 33 !== app.length || found.length !== 1 || found[0] + block.length > end) throw wrong();
  const out = app.slice(), at = found[0];
  let sum = out[check];
  for (let i = 0; i < block.length; i++) sum ^= out[at + i] ^ block[i];
  out.set(block, at); out[check] = sum;
  out.set(new Uint8Array(await crypto.subtle.digest('SHA-256', out.subarray(0, check + 1))), check + 1);
  return out;
}
