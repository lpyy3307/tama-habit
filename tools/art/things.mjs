// Everything that is not a monster or a room: clothes, food, toys and icons.
import { Px, any, both, ell, flip, hex, mix, not, poly, ramp, rect, stroke } from './pixel.mjs';
import { speciesIds } from './monsters.mjs';

const K = 0x2a1c3a, W = 0xffffff, INK = 0x22384f;
const RED = ramp('#ef5350', '#5e1624'), GOLD = ramp('#ffc93c', '#7a4a12', '#fff3a6', '#e89a22'), BLUE = ramp('#4aa8ee', '#173f73'),
  GREEN = ramp('#5cc46a', '#17502c'), VIOLET = ramp('#7d5fd0', '#2c1a5e'), DARK = ramp('#3a4254', '#141824', '#626d86', '#262c3a'),
  WHITE = ramp('#ffffff', '#6a7088', '#ffffff', '#d3daea'), PINK = ramp('#ff8fb4', '#8a2f56'), STRAW = ramp('#f6d47a', '#7a5420', '#fff0b4', '#d8a94c'), BROWN = ramp('#a86a42', '#432214');
const make = (w, h, f) => { const p = new Px(w, h); f(p); return p; };
const m = 19.5;                                             // the middle of a 40 wide canvas

// ---- clothes: the anchor (top of the head, the eyes, the chin) is row 20 of a 40 x 40 canvas
const lens = (f) => (p) => { for (const x of [12.5, 26.5]) f(p, x); };
const heart = (x, y, r) => any(ell(x - r * 0.48, y - r * 0.3, r * 0.56), ell(x + r * 0.48, y - r * 0.3, r * 0.56), poly([x - r, y - r * 0.05], [x + r, y - r * 0.05], [x, y + r]));
const starry = (x, y, r) => poly(...Array.from({ length: 10 }, (_, i) => { const a = -Math.PI / 2 + (i * Math.PI) / 5, q = i % 2 ? r * 0.5 : r; return [x + q * Math.cos(a), y + q * Math.sin(a)]; }));
const collar = (w, y, d) => (x, yy) => { const t = Math.abs(x - m) / w, c = y + d * (1 - t * t); return t <= 1 && Math.abs(yy - c) <= 1.6; };
const WEAR = [
  (p) => { const c = poly([12, 23], [m, 5], [27, 23]); p.part(c, RED); p.fill(both(c, (x, y) => (x + y * 1) % 8 < 3), GOLD.b); p.part(ell(m, 5, 2.4), WHITE, { shade: 1 }); },
  (p) => { p.part(poly([12, 20], [17, 7], [24, 1], [22, 8], [27, 20]), VIOLET); p.part(ell(m, 20.5, 11, 2.4), VIOLET, { shade: 1 }); p.fill(rect(13, 17, 14, 2), GOLD.b); for (const [x, y] of [[18, 12], [22, 14], [20, 7]]) p.put(['.S.', 'SSS', '.S.'], { S: GOLD.b }, x - 1, y - 1); },
  (p) => { p.part(rect(13, 6, 14, 15, 1), DARK); p.fill(rect(13, 16, 14, 3), RED.b); p.part(rect(9, 20, 22, 3, 1), DARK, { shade: 1 }); },
  (p) => { p.part(ell(m, 16, 7.5, 6), STRAW); p.fill(rect(12, 16, 16, 3), RED.b); p.part(ell(m, 20.5, 12, 2.6), STRAW, { shade: 1 }); for (let x = 10; x < 30; x += 4) p.set(x, 20, STRAW.d); },
  (p) => { const d = both(ell(m, 20, 11, 11), (x, y) => y < 19); p.part(d, BLUE); p.fill(both(d, (x, y) => y === 12 || y === 13), W); p.part(rect(8, 18, 24, 4, 1), WHITE, { shade: 1 }); for (let x = 10; x < 31; x += 3) p.fill(rect(x, 19, 1, 2), WHITE.d); p.part(ell(m, 8, 3), WHITE, { shade: 1 }); },
  (p) => { p.part(any(poly([7, 22], [9, 14], [15, 10], [m, 8], [24, 10], [30, 14], [32, 22]), ell(m, 15, 8, 6)), DARK); p.fill(stroke([[8, 21], [m, 20], [31, 21]], 0.7), GOLD.b); p.put(['.WWWW.', 'WKWWKW', 'WWWWWW', '.WKKW.'], { W, K }, 17, 13); },
  (p) => { p.part(any(ell(13.5, 11, 5), ell(25.5, 11, 5), ell(m, 9, 6), rect(13, 11, 14, 8)), WHITE); p.part(rect(12, 17, 16, 5, 1), WHITE, { shade: 1 }); for (const x of [16, 20, 24]) p.fill(rect(x, 12, 1, 4), WHITE.d); },
  (p) => { p.part(rect(13, 16, 14, 6, 1), DARK); p.part(poly([6, 14], [m, 8], [33, 14], [m, 20.5]), DARK, { shade: 2 }); p.fill(stroke([[m, 14], [30, 15], [30, 20]], 0.5), GOLD.b); p.part(rect(29, 20, 3, 4), GOLD, { shade: 1 }); },
  lens((p, x) => { p.fill(not(ell(x, 20, 5.2), ell(x, 20, 4)), K); p.fill(rect(18, 19, 4, 1), K); }),
  lens((p, x) => { p.part(rect(x - 4.5, 17, 10, 7, 2), DARK, { shade: 0, light: false }); p.fill(rect(18, 18, 4, 2), DARK.o); p.fill(stroke([[x - 2, 21], [x + 1, 18]], 0.6), 0x8fa3c8); }),
  lens((p, x) => { p.fill(rect(18, 19, 4, 1), GOLD.o); const s = starry(x, 20.5, 7.2); p.part(s, GOLD, { shade: 0, light: false }); p.fill(ell(x, 20.5, 2.6), 0x5a3f8a); p.set(x - 1, 19.5, W); }),
  lens((p, x) => { p.fill(rect(18, 19, 4, 1), PINK.o); p.part(heart(x, 20, 5.6), PINK, { shade: 0, light: false }); p.fill(heart(x, 20, 3.4), 0xc2407a); p.set(x - 1.5, 18.5, W); }),
  (p) => { const v = any(ell(12.5, 20, 6.4, 4.6), ell(26.5, 20, 6.4, 4.6), rect(14, 18, 12, 4), poly([6, 17], [3, 13], [11, 17]), poly([33, 17], [36, 13], [28, 17])); const eyes = any(ell(12.5, 20, 2.9, 3.2), ell(26.5, 20, 2.9, 3.2)); p.part(not(v, eyes), RED, { shade: 1 }); },
  (p) => { p.fill(rect(4, 18, 32, 4), BROWN.b); lens((q, x) => { q.part(ell(x, 20, 5.8), GOLD, { shade: 1 }); q.fill(ell(x, 20, 3.9), 0x9adcf5); q.fill(stroke([[x - 2, 21], [x + 1, 18]], 0.7), W); q.fill(rect(x - 0.5, 21, 2, 2), K); })(p); p.fill(rect(18, 19, 4, 2), GOLD.o); },
  (p) => { p.part(ell(m, 24.5, 3.1), RED, { shade: 1 }); p.set(18, 23, W); },
  (p) => { p.part(any(ell(16, 25, 3.6, 2), ell(23, 25, 3.6, 2), stroke([[13, 25], [10, 22.5]], 1), stroke([[26, 25], [29, 22.5]], 1)), BROWN, { shade: 1, light: false }); },
  (p) => { const c = collar(11, 19.5, 3); p.part(c, RED, { shade: 1 }); p.fill(both(c, (x) => Math.floor(Math.abs(x - m)) % 6 > 3), W); const t = poly([21, 21], [27, 20], [28, 32], [23, 32]); p.part(t, RED, { shade: 1 }); p.fill(both(t, (x, y) => y % 5 > 2), W); },
  (p) => { p.part(poly([m, 23], [10, 18.5], [10, 28]), BLUE, { shade: 1 }); p.part(poly([m, 23], [29, 18.5], [29, 28]), BLUE, { shade: 1 }); p.part(ell(m, 23, 2.2), BLUE, { shade: 1 }); for (const [x, y] of [[13, 22], [12, 25], [26, 22], [27, 25]]) p.set(x, y, W); },
  (p) => { p.fill(any(stroke([[11, 19], [m, 26]], 1), stroke([[28, 19], [m, 26]], 1)), BLUE.b); p.part(ell(m, 28, 4.4), GOLD); p.put(['..', 'KK', 'KK'].slice(1), { K: GOLD.o }, 19, 27); p.set(20, 29, GOLD.o); },
  (p) => { [0xff8fb4, 0xffc93c, 0xffffff, 0x8f7ce6, 0xffffff, 0xffc93c, 0xff8fb4].forEach((c, i) => { const t = (i - 3) / 3, x = m + t * 10, y = 25 - 4.5 * t * t; p.part(ell(x, y, 2.3), { b: c, o: hex('#5a2f56'), l: c, d: mix(c, 0x6a3a8a, 0.3) }, { shade: 1, light: false }); p.set(x, y, c === 0xffc93c ? 0xe06a20 : 0xffb020); }); },
  (p) => { const c = any(collar(11, 19.5, 2), poly([10, 20], [29, 20], [m, 31])); p.part(c, RED); for (const [x, y] of [[16, 23], [22, 23], [19, 26], [13, 21], [26, 21]]) p.fill(rect(x, y, 2, 1), W); },
  (p) => { for (let i = -4; i <= 4; i++) { const t = i / 4; p.part(ell(m + t * 10, 24.5 - 4.5 * t * t, 1.7), WHITE, { shade: 1 }); } },
  (p) => { p.part(collar(11, 19, 2.5), RED, { shade: 1 }); p.part(any(ell(m, 26, 4), rect(15, 27, 10, 3, 1)), GOLD, { shade: 1 }); p.fill(rect(18, 30, 4, 2), GOLD.o); },
  (p) => { const t = poly([18, 21], [22, 21], [24, 31], [m + 0.5, 34], [16, 31]); p.part(any(rect(17, 19, 6, 4, 1), t), WHITE, { shade: 0 }); const C = [0xef5350, 0xff9a3c, 0xffd84a, 0x5cc46a, 0x4aa8ee, 0x8a6ae0]; p.fill(any(rect(17, 19, 6, 4, 1), t), (x, y) => C[Math.min(5, Math.floor((y - 19) / 2.6))]); },
];
export const wear = WEAR.map((f) => { const p = make(40, 40, f), b = p.box(); return { px: p.crop(b), x: b.x0 - 20, y: b.y0 - 20 }; });

// ---- food, eaten from the top right
const SNACKS = {
  hamster: (p) => { p.part(poly([8, 1], [13, 8], [11, 14], [5, 14], [3, 8]), ramp('#5a4632', '#2a1a10')); for (const x of [6, 9]) p.fill(rect(x, 5, 1, 7), 0xfff1d6); },
  cat: (p) => { p.part(any(ell(7, 8, 5.5, 3.8), poly([11, 8], [15, 4], [15, 12])), BLUE); p.set(4, 7, K); p.fill(rect(7, 6, 1, 4), BLUE.d); },
  bunny: (p) => { p.part(poly([5, 5], [12, 5], [9, 15.5]), ramp('#ff8a3c', '#7a2f0c')); p.part(any(stroke([[8, 4], [5, 1]], 1), stroke([[9, 4], [11, 1]], 1)), GREEN, { shade: 0 }); p.fill(rect(7, 8, 3, 1), 0xd86420); },
  dragon: (p) => { p.part(any(ell(8, 9, 4.6, 5), stroke([[8, 5], [11, 1]], 1)), RED); p.fill(stroke([[8, 4], [11, 1]], 0.8), GREEN.b); p.fill(ell(6, 8, 1, 2), 0xffc0b0); },
  otter: (p) => { p.put(['.....KKKKK.....', '...KKPPPPPKK...', '..KPPLPPPPPPK..', '.KPLPPPDPPPDPK.', '.KPPPDPPPDPPPK.', '.KDPPDPPPDPPDK.', '..KDPPDPDPPDK..', '..KPDPDPDPDPK..', '...KPDPDPDPK...', '....KDDDDDK....', '...KPPKKKPPK...', '...KKK...KKK...'], { K: PINK.o, P: PINK.b, D: PINK.d, L: W }, 1, 2); },
  fox: (p) => { p.part(any(ell(6, 9, 3.6), ell(11, 9, 3.6), ell(8.5, 6, 3.6), ell(8.5, 11, 3.4)), VIOLET); p.fill(ell(7, 6, 1), 0xd0c0ff); p.fill(rect(8, 1, 2, 2), GREEN.b); },
  panda: (p) => { p.part(rect(6, 1, 5, 14, 1), GREEN); p.fill(rect(6, 5, 5, 1), GREEN.o).fill(rect(6, 10, 5, 1), GREEN.o); p.part(poly([11, 4], [15, 1], [15, 5]), GREEN, { shade: 0 }); },
  axolotl: (p) => { p.part(any(both(ell(8, 7, 6), (x, y) => y < 8), rect(3, 9, 11, 5, 1)), ramp('#ffb3d0', '#7a3050')); p.part(poly([3, 9], [14, 9], [11, 15], [6, 15]), STRAW, { shade: 1 }); p.set(6, 5, 0x4aa8ee).set(10, 4, 0xffc93c).set(9, 7, 0xffffff); p.part(ell(8, 1.6, 1.4), RED, { shade: 0 }); },
};
const bite = (p) => { const b = any(ell(13, 3, 4.6), ell(8.5, 2, 3)); return p.map((c, x, y) => (b(x, y) ? null : c)); };
const wing = (open) => (p) => { const r = PINK; if (open) { p.part(ell(4, 5, 3.4, 3.6), r); p.part(ell(11, 5, 3.4, 3.6), r); p.part(ell(5, 10, 2.2), GOLD, { shade: 1 }); p.part(ell(10, 10, 2.2), GOLD, { shade: 1 }); } else { p.part(ell(6, 4, 1.8, 3.6), r); p.part(ell(9, 4, 1.8, 3.6), r); } p.fill(rect(7, 4, 2, 8), K); };
const HAND = ramp('#ffd9b8', '#7a4632');
export const props = {
  ...Object.fromEntries(speciesIds.flatMap((id) => { const p = make(17, 17, SNACKS[id]); return [[`snack_${id}`, p], [`bitten_${id}`, bite(p)]]; })),
  fire: make(12, 11, (p) => { p.part(any(ell(5, 6, 3.6), poly([6, 2.5], [11.5, 5], [6, 9])), ramp('#ff7a2a', '#a02a0a')); p.fill(ell(4.5, 6, 1.8), 0xffe070); }),
  poke_l: make(20, 12, (p) => { p.part(any(rect(1, 3, 12, 4, 1), rect(10, 2, 7, 9, 1)), HAND, { shade: 1 }); p.part(rect(16, 1, 4, 11), RED, { shade: 1 }); p.fill(rect(10, 7, 5, 1), HAND.d); }),
  poke_r: null,
  pat: make(22, 12, (p) => { p.part(any(rect(2, 3, 13, 6, 2), stroke([[4, 5], [3, 9]], 1.4), stroke([[8, 6], [8, 9.5]], 1.4), stroke([[12, 6], [12, 9]], 1.4)), HAND, { shade: 1 }); p.part(rect(15, 1, 6, 8), BLUE, { shade: 1 }); }),
  ball: make(16, 16, (p) => { const b = ell(7.5, 7.5, 6.6); p.part(b, WHITE); p.fill(both(b, (x, y) => Math.floor(((Math.atan2(y - 7.5, x - 7.5) + Math.PI) / Math.PI) * 3) % 2 === 0), RED.b); p.fill(ell(7.5, 7.5, 1.8), GOLD.b); p.fill(rect(4, 3, 2, 1), W); }),
  note: make(11, 12, (p) => { p.fill(any(rect(4, 1, 2, 8), rect(4, 1, 6, 2), rect(9, 1, 1, 6), ell(3.5, 9, 2.2, 1.6), ell(8.5, 7.5, 1.8, 1.4)), VIOLET.b); }),
  zzz: make(14, 14, (p) => { p.put(['ZZZZZ', '...Z.', '..Z..', '.Z...', 'ZZZZZ'], { Z: 0x5c6fd8 }, 1, 8); p.put(['ZZZZ', '..Z.', '.Z..', 'ZZZZ'], { Z: 0x7f92f0 }, 6, 3); p.put(['ZZZ', '.Z.', 'ZZZ'], { Z: 0xa9b8ff }, 11, 0); }),
  fly1: make(16, 13, wing(true)), fly2: make(16, 13, wing(false)),
  book: make(26, 17, (p) => { p.part(poly([1, 3], [12.5, 5], [24, 3], [24, 13], [12.5, 15.5], [1, 13]), RED, { shade: 1 }); p.part(poly([3, 1.5], [12.5, 4], [12.5, 13], [3, 11]), WHITE, { shade: 0 }); p.part(poly([12.5, 4], [22.5, 1.5], [22.5, 11], [12.5, 13]), WHITE, { shade: 0 }); for (const y of [5, 7, 9]) { p.fill(rect(5, y, 5, 1), 0xb7bfd4); p.fill(rect(16, y, 5, 1), 0xb7bfd4); } }),
  // held in two paws: a smaller book, and a ladle with its bowl down in the pot
  reader: make(24, 14, (p) => { p.part(poly([1, 2], [11.5, 4], [22, 2], [22, 10.5], [11.5, 13], [1, 10.5]), RED, { shade: 1 }); p.part(poly([3, 0.8], [11.5, 3], [11.5, 11], [3, 8.8]), WHITE, { shade: 0 }); p.part(poly([11.5, 3], [20.5, 0.8], [20.5, 8.8], [11.5, 11]), WHITE, { shade: 0 }); for (const y of [4, 6]) { p.fill(rect(5, y, 5, 1), 0xb7bfd4); p.fill(rect(14, y, 5, 1), 0xb7bfd4); } }),
  ladle: make(9, 22, (p) => { p.part(any(rect(3, 1, 3, 14, 1), ell(4, 17, 3.2, 3.6)), STRAW, { shade: 1 }); }),
  heart: make(11, 10, (p) => { p.part(heart(5, 4.4, 4.6), ramp('#ff6b81', '#8a1f3c'), { shade: 1 }); p.set(3, 3, W); }),
  // new with the four rooms
  tub: make(68, 28, (p) => { p.part(poly([2, 7], [65, 7], [61, 25], [6, 25]), WHITE, { shade: 3 }); p.part(rect(0.5, 4, 66, 5, 2), WHITE, { shade: 1 }); for (const x of [10, 54]) p.part(rect(x, 25, 5, 2), GOLD, { shade: 0 }); for (const [x, r] of [[7, 3.5], [13, 4.4], [20, 3.4], [47, 3.4], [54, 4.4], [60, 3.4]]) p.part(ell(x, 4, r, Math.min(r, 3.4)), ramp('#ffffff', '#9ac7e6', '#ffffff', '#d6ecfb'), { shade: 1 }); p.part(any(ell(33.5, 17, 4, 3), ell(36, 14, 2.4)), GOLD, { shade: 1 }); p.set(37, 14, K).set(39, 14, 0xe8602a); }),
  bubble: make(11, 11, (p) => { p.fill(not(ell(5, 5, 4.8), ell(5, 5, 3.7)), 0x7cc4ee); p.fill(ell(5, 5, 3.7), 0xe4f6ff); p.fill(rect(3, 3, 2, 1), W).set(3, 4, W); }),
  pop: make(13, 13, (p) => { p.put(['.....B.....', '.B.......B.', '...........', 'B.........B', '...........', '.B.......B.', '.....B.....'], { B: 0x5aa8dc }, 1, 3); }),
  brush: make(24, 8, (p) => { p.part(rect(1, 4, 21, 3, 1), BLUE, { shade: 1 }); p.part(rect(1, 1, 7, 3), WHITE, { shade: 0 }); p.fill(rect(1, 1, 7, 1), 0x9be8d8); }),
  pot: make(38, 26, (p) => { p.part(rect(4, 9, 30, 15, 3), RED, { shade: 3 }); p.part(any(rect(1, 11, 4, 4, 1), rect(33, 11, 4, 4, 1)), DARK, { shade: 0 }); p.part(ell(18.5, 9, 15.5, 3), RED, { shade: 0 }); p.fill(ell(18.5, 9, 13.5, 2), 0xffb347); p.fill(ell(13, 9, 2, 1), 0xff7a3c).fill(ell(23, 9, 2, 1), 0x7ac74f); }),
  spoon: make(9, 22, (p) => { p.part(any(rect(3, 7, 3, 14, 1), ell(4, 4, 3.2, 3.6)), STRAW, { shade: 1 }); }),
  steam: make(9, 13, (p) => { p.fill(stroke([[2, 12], [5, 9], [2, 5], [5, 1]], 0.9), 0xffffff); }),
  quilt: make(62, 32, (p) => { const q = any(rect(1, 6, 60, 25, 2), ell(30.5, 7, 29, 5)); p.part(q, ramp('#6a7fe0', '#232c6a', '#93a5f4', '#4c5cb8'), { shade: 3 }); p.fill(both(q, (x, y) => y < 9), W); p.fill(both(q, (x, y) => y === 9), 0xcfd8f8); for (const [x, y] of [[10, 15], [25, 20], [40, 15], [53, 21], [14, 25], [38, 25]]) p.put(['.S.', 'SSS', '.S.'], { S: 0xffe27a }, x, y); }),
};
props.poke_r = props.poke_l.mirror();

// ---- signs
const tick = (n) => make(n, n, (p) => { const u = n / 48, line = stroke([[7 * u, 26 * u], [19 * u, 38 * u], [41 * u, 10 * u]], Math.max(1.05, 5.2 * u)); if (n > 14) p.part(line, ramp('#2ea84f', '#0f4d24', '#86e07a', '#1f7f3c'), { shade: Math.max(1, Math.round(2.4 * u)) }); else p.fill(line, 0x239c45); });
const arrow = (d) => make(7, 5, (p) => p.put(d === 'up' ? ['...K...', '..KKK..', '.KKKKK.', 'KKKKKKK'] : ['KKKKKKK', '.KKKKK.', '..KKK..', '...K...'], { K: INK }, 0, d === 'up' ? 0 : 1));
const jarStar = (p) => { p.part(ell(5, 5, 4.6), GOLD, { shade: 1 }); p.put(['..W..', 'WWWWW', '.WWW.', '.W.W.'], { W }, 3, 3); };
const BALLS = { hamster: '#f2a65a', cat: '#7468d4', bunny: '#ff9ab4', dragon: '#4ccba6', otter: '#4aa8ee', fox: '#f4602e', panda: '#62c15a', axolotl: '#e8559a' };
// The garden: one pot for every week. It grows from soil to sprout, leaves, bud, flower, large flower and,
// for a week without a gap, a golden one. The colour of the flower follows the season.
const BLOOMS = [ramp('#6ab7ee', '#1c4a78'), ramp('#ff8fb4', '#8a2f56'), ramp('#ffc93c', '#7a4a12'), ramp('#f4803a', '#7a2f0c')], LEAF = ramp('#5cc46a', '#17502c');
const plant = (stage, b) => make(22, 22, (p) => {
  const top = [0, 11, 8, 6, 6, 6, 6][stage], c = 10.5;
  if (stage) p.fill(rect(10, top, 2, 16 - top), 0x2f8f48);
  const leaf = (s, y, l) => p.part(ell(c + s * (l * 0.75 + 0.8), y, l, l * 0.55), LEAF, { shade: 0 });
  if (stage === 1) { leaf(-1, 11, 2.2); leaf(1, 11, 2.2); }
  if (stage > 1) { leaf(-1, 12.5, 3); leaf(1, 12.5, 3); }
  if (stage === 2) { leaf(-1, 8, 2.4); leaf(1, 8, 2.4); }
  if (stage === 3) { p.part(ell(c, 5.5, 2.6, 3.4), b, { shade: 1 }); p.fill(rect(9, 8, 4, 1), LEAF.d); }
  if (stage > 3) {
    const f = stage === 6 ? ramp('#ffc93c', '#7a4a12', '#fff3a6', '#e89a22') : b, eye = stage === 6 ? 0xffffff : b === BLOOMS[2] ? 0x8a4a1c : 0xffe27a;
    if (stage === 4) p.put(['...OO...', '.OOBBOO.', 'OBOBBOBO', 'OBBEEBBO', '.OBEEBO.', 'OBBBBBBO', 'OBDOODBO', '.OO..OO.'], { O: f.o, B: f.b, D: f.d, E: eye }, 7, 2);
    else p.put(['....OOOO....', '...OLBBBO...', '.OOOBBBBOOO.', 'OLBBOBBOBBBO', 'OBBBBEEBBBBO', '.OBBEEEEBBO.', '.OOBEEEEBOO.', 'OBBBBEEBBBBO', 'OBBBOBBOBBDO', '.OOOBBBBOOO.', '...OBBDDO...', '....OOOO....'], { O: f.o, B: f.b, L: f.l, D: f.d, E: eye }, 5, 0);
    if (stage === 6) for (const [x, y] of [[1, 2], [20, 3], [2, 11], [19, 11]]) p.fill(rect(x - 1, y, 3, 1), 0xffffff).fill(rect(x, y - 1, 1, 3), 0xffffff);
  }
  p.part(poly([4, 16], [17, 16], [15.5, 20.5], [5.5, 20.5]), ramp('#d0774a', '#5a2414'), { shade: 1 }); p.part(rect(3, 14, 16, 3, 1), ramp('#dd8a5c', '#5a2414'), { shade: 0 });
  if (!stage) p.fill(rect(5, 14, 12, 1), 0x5a3a28);
});
export const plants = Object.fromEntries([0, 1, 2].map((s) => [`plant_${s}`, plant(s)]).concat([3, 4, 5].flatMap((s) => BLOOMS.map((b, i) => [`plant_${s}${i}`, plant(s, b)])), [['plant_6', plant(6)]]));
export const signs = {
  ...plants,
  tick48: tick(48), tick30: tick(30), tick19: tick(19), tick11: tick(11),
  star: make(9, 9, (p) => p.part(starry(4, 4.4, 4.2), GOLD, { shade: 0, light: false })),
  lock: make(15, 17, (p) => { p.fill(not(ell(7, 6, 4.8, 5), ell(7, 6, 2.6, 3)), INK); p.part(rect(2, 7, 11, 8, 1), GOLD); p.fill(rect(6, 9, 3, 4), INK); }),
  up: arrow('up'), down: arrow('down'),
  sun: make(15, 15, (p) => { for (let i = 0; i < 8; i++) { const a = (i * Math.PI) / 4; p.fill(stroke([[7, 7], [7 + 6.5 * Math.cos(a), 7 + 6.5 * Math.sin(a)]], 0.6), GOLD.d); } p.part(ell(7, 7, 3.8), GOLD, { shade: 1 }); }),
  moon: make(15, 15, (p) => p.part(not(ell(7, 7, 6), ell(10, 5, 5)), GOLD, { shade: 1 })),
  check: make(9, 9, (p) => { p.fill(ell(4, 4, 4.4), 0x239c45); p.put(['.....W', '....W.', 'W..W..', '.WW...'], { W }, 1, 2); }),
  gift: make(56, 56, (p) => { const x = 27.5; p.part(rect(9, 24, 38, 28, 1), ramp('#6a7fe0', '#232c6a'), { shade: 4 }); p.part(rect(6, 16, 44, 11, 1), ramp('#8598f2', '#232c6a'), { shade: 2 }); p.fill(rect(24, 16, 8, 36), GOLD.b).fill(rect(30, 16, 2, 36), GOLD.d); const loop = not(ell(18, 10, 8.4, 5.6), ell(18, 10, 4.2, 2.2)); p.part(loop, GOLD, { shade: 1 }); p.part(flip(loop, x), GOLD, { shade: 1 }); p.part(ell(x, 12, 3.6), GOLD, { shade: 1 }); for (const [a, b] of [[14, 34], [18, 44], [38, 32], [41, 43], [13, 20], [42, 21]]) p.put(['.S.', 'SSS', '.S.'], { S: W }, a, b); }),
  flame: make(7, 8, (p) => { p.put(['...R...', '..RR...', '..RRR..', '.RROR.R', 'RROORRR', 'ROYYORR', 'ROYYOR.', '.RYYR..'], { R: 0xe8542a, O: 0xff9a3c, Y: 0xffe070 }, 0, 0); }),
  // the four rooms in the top bar
  room0: make(9, 7, (p) => p.put(['.KKKKKKK.', '.KKKKKKK.', 'KK.....KK', 'KKKKKKKKK', 'KKKKKKKKK', '.K.....K.'], { K }, 0, 1)),
  room1: make(9, 7, (p) => p.put(['....K....', '.KKKKKKK.', '.........', 'KKKKKKKKK', '.KKKKKKK.', '.KKKKKKK.', '..KKKKK..'], { K }, 0, 0)),
  room2: make(9, 7, (p) => p.put(['.KK......', '.K.K.....', '.K.......', 'KKKKKKKKK', 'KKKKKKKKK', '.KKKKKKK.', '.K.....K.'], { K }, 0, 0)),
  room3: make(9, 7, (p) => p.put(['K........', 'K........', 'K.KK.....', 'K.KKKKKKK', 'KKKKKKKKK', 'K.......K', 'K.......K'], { K }, 0, 0)),
  ...Object.fromEntries(speciesIds.map((id) => [`marble_${id}`, make(11, 11, (p) => { p.part(ell(5, 5, 4.6), ramp(BALLS[id]), { shade: 1 }); p.fill(rect(3, 3, 2, 1), W).set(3, 4, W); })])),
  marble_star: make(11, 11, jarStar),
};

export function sheet() {
  const all = [...wear.map((w) => w.px), ...Object.values(props), ...Object.values(signs)], p = new Px(12 * 40, Math.ceil(all.length / 12) * 40).fill(() => true, 0xbfe8dd);
  all.forEach((c, i) => p.draw(c, (i % 12) * 40 + ((40 - c.w) >> 1), Math.floor(i / 12) * 40 + ((40 - c.h) >> 1)));
  return p;
}
