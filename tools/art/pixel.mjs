// A tiny pixel-art studio: every shape lands on whole pixels, gets a one-pixel outline and three
// tones. Nothing here is anti-aliased. Colours are 0xRRGGBB, null is transparent.
import zlib from 'zlib';

export const hex = (c) => (c == null ? null : typeof c === 'number' ? c : parseInt(c.slice(1), 16));
const split = (c) => [c >> 16, (c >> 8) & 255, c & 255];
const join = (r, g, b) => [r, g, b].reduce((n, v) => (n << 8) | Math.max(0, Math.min(255, Math.round(v))), 0);
export const mix = (a, b, t) => { const p = split(hex(a)), q = split(hex(b)); return join(...p.map((v, i) => v + (q[i] - v) * t)); };
// outline, shadow, body, light. Shadows lean to purple and lights to warm yellow.
export const ramp = (base, outline, light, dark) => ({
  b: hex(base), o: hex(outline ?? mix(base, '#1c1236', 0.72)), l: hex(light ?? mix(base, '#fffbe0', 0.45)), d: hex(dark ?? mix(base, '#4a2a6a', 0.3)),
});

// ---- masks: (x, y) => is it inside? Pixel centres are whole numbers.
export const ell = (cx, cy, rx, ry = rx) => (x, y) => ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1;
export const rect = (x0, y0, w, h, r = 0) => (x, y) => {
  if (x < x0 || y < y0 || x >= x0 + w || y >= y0 + h) return false;
  const dx = Math.min(x - x0, x0 + w - 1 - x), dy = Math.min(y - y0, y0 + h - 1 - y);
  return dx + dy >= r;
};
export const poly = (...pts) => (x, y) => {
  let inside = false;
  for (let i = 0, j = pts.length - 1; i < pts.length; j = i++) {
    const [ax, ay] = pts[i], [bx, by] = pts[j];
    if (ay > y !== by > y && x < ((bx - ax) * (y - ay)) / (by - ay) + ax) inside = !inside;
  }
  return inside;
};
// A stroke through the points; the width may change from w to w2 along the way.
export const stroke = (pts, w, w2 = w) => (x, y) => pts.slice(1).some(([bx, by], i) => {
  const [ax, ay] = pts[i], dx = bx - ax, dy = by - ay, n = pts.length - 1;
  const t = Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy || 1)));
  const r = w + (w2 - w) * ((i + t) / n);
  return (x - ax - t * dx) ** 2 + (y - ay - t * dy) ** 2 <= r * r;
});
export const any = (...m) => (x, y) => m.some((f) => f(x, y));
export const both = (a, b) => (x, y) => a(x, y) && b(x, y);
export const not = (a, b) => (x, y) => a(x, y) && !b(x, y);
export const flip = (m, cx) => (x, y) => m(2 * cx - x, y);

export class Px {
  constructor(w, h) { this.w = w; this.h = h; this.d = new Array(w * h).fill(null); }
  in(x, y) { return x >= 0 && y >= 0 && x < this.w && y < this.h; }
  get(x, y) { return this.in(x, y) ? this.d[y * this.w + x] : null; }
  set(x, y, c) { x = Math.round(x); y = Math.round(y); if (this.in(x, y)) this.d[y * this.w + x] = hex(c); return this; }
  each(f) { for (let y = 0; y < this.h; y++) for (let x = 0; x < this.w; x++) f(x, y); return this; }
  fill(mask, c) { return this.each((x, y) => { if (mask(x, y)) this.set(x, y, typeof c === 'function' ? c(x, y) : c); }); }
  // Only where something is painted already: markings that follow a body.
  tint(mask, c, on) { const o = hex(on); return this.fill((x, y) => mask(x, y) && this.get(x, y) != null && this.get(x, y) !== o, c); }
  // A body part: outline around it, light from the top left.
  part(mask, r, { shade = 2, light = true, outline = true } = {}) {
    if (outline) this.fill((x, y) => !mask(x, y) && (mask(x - 1, y) || mask(x + 1, y) || mask(x, y - 1) || mask(x, y + 1)), r.o);
    return this.fill(mask, (x, y) => {
      if (shade && (!mask(x + Math.ceil(shade / 2), y + shade) || !mask(x, y + shade))) return r.d;
      if (light && !mask(x - 1, y - 2) && mask(x + 3, y + 3) && !(shade && !mask(x + 2, y + 2))) return r.l;
      return r.b;
    });
  }
  // Rows of characters; `.` and space are transparent.
  put(rows, pal, x0, y0) {
    rows.forEach((row, y) => [...row].forEach((ch, x) => {
      if (ch === '.' || ch === ' ') return;
      if (!(ch in pal)) throw new Error(`no colour for "${ch}"`);
      this.set(x0 + x, y0 + y, pal[ch]);
    }));
    return this;
  }
  draw(src, dx, dy) { src.each((x, y) => { const c = src.get(x, y); if (c != null) this.set(x + dx, y + dy, c); }); return this; }
  mirror() { const r = new Px(this.w, this.h); this.each((x, y) => r.set(this.w - 1 - x, y, this.get(x, y))); return r; }
  map(f) { const r = new Px(this.w, this.h); this.each((x, y) => r.set(x, y, f(this.get(x, y), x, y))); return r; }
  box() {
    let x0 = this.w, y0 = this.h, x1 = 0, y1 = 0;
    this.each((x, y) => { if (this.get(x, y) != null) { x0 = Math.min(x0, x); y0 = Math.min(y0, y); x1 = Math.max(x1, x + 1); y1 = Math.max(y1, y + 1); } });
    return { x0, y0, x1, y1 };
  }
  crop({ x0, y0, x1, y1 } = this.box()) { const r = new Px(x1 - x0, y1 - y0); r.each((x, y) => r.set(x, y, this.get(x + x0, y + y0))); return r; }
}

export function png(p, zoom = 1, background = null) {
  const w = p.w * zoom, h = p.h * zoom, raw = Buffer.alloc((w * 4 + 1) * h);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const c = p.get(Math.floor(x / zoom), Math.floor(y / zoom)) ?? background;
    if (c != null) raw.set([...split(hex(c)), 255], y * (w * 4 + 1) + 1 + x * 4);
  }
  const table = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
  const chunk = (type, data) => {
    const body = Buffer.concat([Buffer.from(type), data]), out = Buffer.alloc(body.length + 8);
    let crc = 0xffffffff;
    for (const b of body) crc = table[(crc ^ b) & 255] ^ (crc >>> 8);
    out.writeUInt32BE(data.length, 0); body.copy(out, 4); out.writeUInt32BE((crc ^ 0xffffffff) >>> 0, body.length + 4);
    return out;
  };
  const head = Buffer.alloc(13);
  head.writeUInt32BE(w, 0); head.writeUInt32BE(h, 4); head.set([8, 6, 0, 0, 0], 8);
  return Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw, { level: 9 })), chunk('IEND', Buffer.alloc(0))]);
}
