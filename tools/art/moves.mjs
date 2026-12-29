// Every movement, as lists of key pictures with their own holding times. A step has
//   t: how long it stays, in ticks of 50 ms; hop: dots above the floor; go: dots walked when it appears;
// and what the body does, see REST in body.mjs. MOTION.md explains the rules, check.mjs tests them.
import { paint, pins } from './body.mjs';

const J = { eye: 'joy', mouth: 'open' }, NOD = { eye: 'joy', mouth: 'chew' };
const twice = (f) => [0, 1].flatMap(f), swap = ({ hx = 0, bx = 0, L, R, aL = 12, aR = 12, ...k }) => ({ ...k, hx: -hx, bx: -bx, aL: aR, aR: aL, ...(R && { L: { ...R, x: -(R.x ?? 0) } }), ...(L && { R: { ...L, x: -(L.x ?? 0) } }) });

// Four pictures for each step of two dots: the foot on the floor stays where it is while the body
// passes over it. The body falls first, the head one picture later, ears and tail last.
const FOOT = [{ x: 3 }, { x: 1 }, { x: -1 }, { x: -3 }, { x: -4, y: 1, toe: 1 }, { x: -2, y: 3, toe: 1 }, { x: 1, y: 3 }, { x: 4, y: 1, toe: -1 }], BOB = [0, 1, 0, -1];
const walk = [0, 1, 2, 3, 4, 5, 6, 7].map((k) => {
  const swing = Math.round(Math.cos((k / 8) * 2 * Math.PI) * 38), late = BOB[(k + 2) % 4];
  return { t: 2, go: 2, dir: 1, L: FOOT[k], R: FOOT[(k + 4) % 8], by: BOB[k % 4], hy: BOB[(k + 3) % 4], ear: late, tail: late * 1.4, sq: k % 4 === 1 ? 1 : 0, aL: swing, aR: swing };
});
// A baby is too round to stride, so it hops along.
const hopAlong = [
  { t: 3, dir: 1, sq: 1, hy: 1, aL: 20, aR: 20 }, { t: 1, go: 2, dir: 1, sq: -1, hy: -1, hop: 2, aL: 45, aR: 45, ear: 1, tail: 1 },
  { t: 2, go: 4, dir: 1, hop: 4, aL: 60, aR: 60, L: { y: 1 }, R: { y: 1 } }, { t: 1, go: 3, dir: 1, hop: 2, aL: 60, aR: 60, ear: -1, tail: -1 },
  { t: 2, dir: 1, sq: 2, hy: 2, aL: 30, aR: 30, ear: 1, tail: 1 },
];
const CROUCH = { by: 1, sq: 3, hy: 4, hsq: 1, aL: 48, aR: 48, ear: 1, tail: 2, eye: 'shut', mouth: 'small' };
const UP = { sq: -2, hy: -2, hsq: -1, aL: 80, aR: 80, ear: 1, tail: 3, L: { toe: 1 }, R: { toe: 1 }, ...J };
const RISE = { sq: -1, hy: -1, aL: 112, aR: 112, tail: 2, L: { y: 1, toe: 1 }, R: { y: 1, toe: 1 }, ...J };
const TOP = { aL: 124, aR: 124, L: { y: 2, x: -1 }, R: { y: 2, x: 1 }, ...J };
const FALL = { aL: 130, aR: 130, ear: -1, tail: -2, L: { y: 1 }, R: { y: 1 }, ...J };
const TOUCH = { sq: -1, hy: -1, aL: 118, aR: 118, ear: -1, tail: -3, ...J };
const LAND = { by: 1, sq: 3, hy: 4, hsq: 1, aL: 70, aR: 70, ...J }, SETTLE = { aL: 35, aR: 35, ear: 1, tail: 2, ...J };
// A small hop: a crouch, then up to `peak` dots and down again.
const hop = (peak, crouch, air, land) => [{ t: crouch, ...CROUCH }, { t: 1, hop: peak >> 1, ...UP }, { t: air, hop: peak, ...TOP }, { t: 1, hop: peak >> 1, ...FALL }, { t: land, ...LAND }];

const DOWN = { sq: 1, hy: 1, tail: 1, aL: 17, aR: 17 }, IN = { sq: 1, aL: 15, aR: 15 }, OUT = { hy: 1, ear: 1, tail: 1.5 };
const SLEEP = { sit: true, eye: 'sleep', mouth: 'small', aL: -28, aR: -28, la: 0.7 };
const EAT = (form, py = 2) => ({ aL: 22, aR: 22, la: 0.55, hold: 'bitten', py, ...NOD });
const WAVE = { hx: 1, aR: 20, aL: 114, mouth: 'open' };
const BOOK = (form) => ({ sit: true, hold: 'reader', py: [-1, 3, 3][form], aL: 42, aR: 42, la: [1.5, 1.05, 1][form], mouth: 'small' });
const BRUSH = (form, a, px, k = {}) => ({ hold: 'brush', px: 10 + px, py: form ? -4 : -3, aL: 14, aR: a, la: form ? 1 : 1.15, eye: 'joy', mouth: 'open', ...k });
const STIR = (form, a, px, k = {}) => ({ hold: 'ladle', px: 13 + px, py: -6, aL: 26, aR: a, mouth: 'smile', ...k });

// The movements of one size, in the order of bd_clip_id_t. `loop` starts over; the others stay on their last picture.
export const moves = (form) => ({
  idle: { loop: true, steps: [{ t: 9 }, { t: 3, ...IN, eye: 'shut' }, { t: 9, ...DOWN }, { t: 3, ...OUT }, { t: 9, tail: 0.5 }, { t: 3, ...IN }, { t: 9, ...DOWN }, { t: 3, ...OUT }] },
  walk: { loop: true, steps: form ? walk : hopAlong },
  turn: { steps: [{ t: 2, dir: 1, sq: 1, hy: 1, aL: 8, aR: 8, eye: 'shut' }, { t: 2, dir: 1, aL: 0, aR: 0, ear: 1, tail: 1 }] },
  jump: { steps: [{ t: 2, by: 1, sq: 1, hy: 2, aL: 25, aR: 25, eye: 'shut', mouth: 'small' }, { t: 4, ...CROUCH }, { t: 1, hop: 5, ...UP }, { t: 2, hop: 11, ...RISE }, { t: 4, hop: 14, ...TOP }, { t: 2, hop: 9, ...FALL }, { t: 1, hop: 3, ...TOUCH }, { t: 3, ...LAND }, { t: 2, ...SETTLE }, { t: 2, hy: -1, sq: -1, aL: 15, aR: 15, eye: 'joy' }, { t: 6 }] },
  joy: { loop: true, steps: [...hop(6, 3, 4, 3), { t: 2, ...SETTLE }] },
  butt: { steps: [...hop(4, 2, 4, 3), { t: 2, ...SETTLE }] },
  pop: { steps: [...hop(9, 3, 4, 3), { t: 2, ...SETTLE }] },
  wave: { steps: [{ t: 4 }, { t: 3, sq: 1, hy: 1, hx: 1, aR: 15, aL: 0 }, { t: 2, aR: 14, aL: 85, mouth: 'open' },
    ...[0, 1, 2].flatMap(() => [{ t: 4, ...WAVE, aL: 130, tail: -1 }, { t: 2, ...WAVE, hy: 1, sq: 1 }, { t: 4, ...WAVE, aL: 98, tail: 1, ear: 1 }, { t: 2, ...WAVE }]), { t: 2, aR: 14, aL: 60 }, { t: 6 }] },
  reach: { loop: true, steps: [{ t: 4, hy: -1, aL: 112, aR: 112, mouth: 'wide', ear: 1 }, { t: 4, sq: 1, aL: 105, aR: 105, mouth: 'wide', tail: 1 }] },
  eat: { steps: [{ t: 6, ...EAT(form), eye: 'open', mouth: 'smile', hold: 'snack' }, { t: 3, hy: -1, aL: 30, aR: 30, la: 0.45, mouth: 'wide', hold: 'snack', py: -2 }, { t: 3, ...EAT(form, -3), hy: 1, sq: 1, aL: 25, aR: 25, la: 0.5, ear: 1 },
    ...twice(() => [{ t: 4, ...EAT(form), hx: -1, tail: 1 }, { t: 4, ...EAT(form), hx: 1, hy: 1, sq: 1, tail: -1 }]), { t: 3, hy: 1, sq: 1, aL: 20, aR: 20, eye: 'joy', mouth: 'small' }, { t: 7, hy: -1, aL: 14, aR: 14, ear: -1, ...J }] },
  sleep: { loop: true, steps: [{ t: 12, ...SLEEP }, { t: 4, ...SLEEP, sq: 1 }, { t: 12, ...SLEEP, sq: 1, hy: 1, ear: 1, tail: 1 }, { t: 4, ...SLEEP, hy: 1, ear: 1 }] },
  oops: { steps: [{ t: 2, hop: 2, sq: -2, hy: -3, hsq: -1, aL: 75, aR: 75, eye: 'ouch', mouth: 'o', ear: -1, tail: -2 }, { t: 3, sq: 2, hy: 3, aL: 55, aR: 55, eye: 'ouch', mouth: 'o', ear: 1, tail: 2 },
    ...twice(() => [{ t: 3, sq: 1, hy: 2, hx: -1, aL: 30, aR: 22, eye: 'ouch', mouth: 'small', ear: 1 }, { t: 3, sq: 1, hy: 2, hx: 1, aL: 22, aR: 30, eye: 'ouch', mouth: 'small', ear: 1 }]), { t: 8, hy: 1, sq: 1, aL: 8, aR: 8, mouth: 'small', ear: 1 }] },
  giggle: { loop: true, steps: [{ t: 2, hx: -1, aL: 38, aR: 28, ...J }, { t: 2, hy: 1, sq: 1, aL: 33, aR: 33, ear: 1, ...J }, { t: 2, hx: 1, aL: 28, aR: 38, ...J }, { t: 2, hy: 1, sq: 1, aL: 33, aR: 33, ear: 1, ...J }] },
  // under a hand that strokes its head
  pat: { loop: true, steps: [{ t: 5, hx: 1, hy: 1, sq: 1, ear: 1, aL: 20, aR: 26, eye: 'shut' }, { t: 5, hy: 2, sq: 2, hsq: 1, ear: 1, tail: 1, aL: 28, aR: 28, eye: 'joy' }, { t: 5, hx: -1, hy: 1, sq: 1, ear: 1, aL: 26, aR: 20, eye: 'shut' }, { t: 5, hy: 2, sq: 2, hsq: 1, ear: 1, tail: -1, aL: 28, aR: 28, eye: 'joy' }] },
  // from foot to foot, the arm on the other side goes up
  dance: { loop: true, steps: ((a, b) => [...a, ...b, ...a, ...b.slice(0, 2), ...hop(6, 2, 3, 1).map((k, i) => (i ? k : { ...k, ...J }))])(...[(k) => k, swap].map((f) => [
    { t: 3, bx: -1, hx: -2, R: { x: 2, y: 3, toe: 1 }, aL: 30, aR: 128, tail: 1, ...J }, { t: 2, bx: -1, hx: -1, hy: 1, sq: 1, R: { x: 2, y: 1, toe: 1 }, aL: 45, aR: 112, ear: 1, ...J }, { t: 2, hy: 2, sq: 2, aL: 60, aR: 60, tail: -1, ...J },
  ].map(f))) },
  fly: { loop: true, steps: form < 2 ? [{ t: 9 }] : [             // only a super one has wings
    { t: 3, hy: -1, aL: 122, aR: 122, L: { y: 1, toe: 1 }, R: { y: 1, toe: 1 }, ear: 1, tail: 1, ...J }, { t: 2, aL: 92, aR: 92, L: { y: 1, toe: 1 }, R: { y: 1, toe: 1 }, ...J }, { t: 3, hop: 1, sq: -1, hy: -1, aL: 58, aR: 58, L: { y: 0, toe: 1 }, R: { y: 0, toe: 1 }, ear: -1, tail: -1, ...J }, { t: 2, hop: 1, aL: 92, aR: 92, L: { y: 1, toe: 1 }, R: { y: 1, toe: 1 }, ...J }] },
  read: { loop: true, steps: [{ t: 14, ...BOOK(form) }, { t: 10, ...BOOK(form), hy: 1, sq: 1, hx: 1 }, { t: 3, ...BOOK(form), hx: 1, eye: 'shut' }, { t: 4, ...BOOK(form), aR: 22, ear: 1 }, { t: 14, ...BOOK(form), hy: 1, sq: 1, hx: -1 }, { t: 10, ...BOOK(form), hy: -1, ear: -1, ...J }] },
  stir: { loop: true, steps: [{ t: 4, ...STIR(form, 104, -1) }, { t: 3, ...STIR(form, 98, 0, { hx: 1, hy: 1, sq: 1 }) }, { t: 4, ...STIR(form, 90, 1, { hx: 1, tail: 1 }) }, { t: 3, ...STIR(form, 98, 0, { eye: 'joy', mouth: 'open', ear: 1 }) }] },
  brush: { loop: true, steps: [{ t: 2, ...BRUSH(form, 128, -1) }, { t: 2, ...BRUSH(form, 122, 1, { hx: 1 }) }, { t: 2, ...BRUSH(form, 128, -1, { hy: 1, sq: 1 }) }, { t: 2, ...BRUSH(form, 122, 1, { hx: 1, ear: 1 }) }] },
  // in the tub: only what is above the edge shows
  bath: { loop: true, steps: [{ t: 4, hx: -1, aL: 126, aR: 70, ...J }, { t: 3, hy: 1, sq: 1, aL: 104, aR: 104, eye: 'shut', ear: 1, mouth: 'open' }, { t: 4, hx: 1, aL: 70, aR: 126, ...J }, { t: 3, hy: 1, sq: 1, aL: 104, aR: 104, eye: 'shut', ear: 1, mouth: 'open' }] },
});
export const clipIds = Object.keys(moves(1));

// The key pictures of one size without doubles, and the movements as numbers of those pictures.
const cache = [];
export function keys(form) {
  if (cache[form]) return cache[form];
  const list = [], index = new Map();
  const clips = Object.entries(moves(form)).map(([name, { loop = false, steps }]) => ({
    name, loop, steps: steps.map(({ t, hop = 0, go = 0, ...key }) => {
      const id = JSON.stringify(Object.entries(key).sort());
      if (!index.has(id)) { index.set(id, list.length); list.push(key); }
      return { pic: index.get(id), t, hop, go };
    }),
  }));
  return cache[form] = { list, clips, pins: list.map((k) => pins(form, k)) };
}
// One picture of a movement, for the website and for contact sheets.
export const still = (id, form, clip, step = 0) => {
  const { t, hop = 0, go, ...key } = moves(form)[clip].steps[step], { px, front } = paint(id, form, key);
  return { px: front ? px.draw(front, 0, 0) : px, pins: pins(form, key), hop, t, go };
};
