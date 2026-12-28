// The eight monsters. Each is built from outlined parts around one skeleton, so that every
// species has the same eyes, the same poses and the same places for hats, glasses and scarves.
import { Px, any, both, ell, flip, hex, mix, not, poly, ramp, rect, stroke } from './pixel.mjs';

export const speciesIds = ['hamster', 'cat', 'bunny', 'dragon', 'otter', 'fox', 'panda', 'axolotl'];
// Same order as bd_pose_t.
export const poseIds = ['idle', 'idle2', 'blink', 'happy', 'walk_r1', 'walk_r2', 'walk_l1', 'walk_l2', 'eat', 'chew', 'wave', 'sleep', 'oops'];
export const CANVAS = 72, GROUND = 69;                      // GROUND: the row below the feet
const CX = 35.5, FEET = GROUND - 1;

const POSE = {
  idle: {}, idle2: { down: 1 }, blink: { eye: 'shut' }, happy: { eye: 'joy', mouth: 'open', arm: 'up', down: -1, ear: -1 },
  walk_r1: { dir: 1, step: 1 }, walk_r2: { dir: 1, step: 2, down: 1 },
  eat: { mouth: 'wide', arm: 'mouth' }, chew: { eye: 'joy', mouth: 'chew', arm: 'mouth', down: 1 },
  wave: { mouth: 'open', arm: 'wave' }, sleep: { eye: 'sleep', mouth: 'small', down: 2, ear: 1 },
  oops: { eye: 'ouch', mouth: 'o', arm: 'up', down: 2, ear: 1 },
};
// Skeleton of baby, big and super: head, body and feet.
const SHAPE = [
  { rx: 13.6, ry: 10.6, head: 18.5, bx: 7.5, by: 5.5, body: 6.5, foot: 4.5, fr: 3 },
  { rx: 14.6, ry: 11.6, head: 26, bx: 9.6, by: 8.5, body: 10.5, foot: 5.5, fr: 3.6 },
  { rx: 15.6, ry: 12.4, head: 29.5, bx: 10.6, by: 10, body: 12, foot: 6.5, fr: 4 },
];
const K = 0x2a1c3a, WHITE = 0xffffff, PINK = 0xff8fa3;

const LOOK = {
  hamster: { fur: ramp('#f2a65a', '#5b3420', '#ffcf94', '#cf7d3e'), pale: ramp('#fff1d6', '#5b3420', '#ffffff', '#ecd0a8'), iris: '#8a4b2a', accent: ramp('#ffffff', '#8a7a9a', '#ffffff', '#d8dcf2') },
  cat: { fur: ramp('#7468d4', '#272058', '#a39bf2', '#5246a6'), pale: ramp('#e2dcff', '#272058', '#ffffff', '#bdb2ee'), iris: '#ffc93c', accent: ramp('#ffc93c', '#7a4a12', '#fff0a0', '#e89a22') },
  bunny: { fur: ramp('#fff3ea', '#7a4a5a', '#ffffff', '#ecc9cd'), pale: ramp('#ffffff', '#7a4a5a', '#ffffff', '#f3dde0'), iris: '#d0486a', accent: ramp('#e8a03a', '#6a3a12', '#ffd070', '#b8701e') },
  dragon: { fur: ramp('#4ccba6', '#12503f', '#95ecd0', '#2c9a86'), pale: ramp('#fff1c4', '#12503f', '#ffffff', '#ecd392'), iris: '#e07a1f', accent: ramp('#ff7f66', '#7a2620', '#ffb39c', '#d2503f') },
  otter: { fur: ramp('#a97555', '#40251a', '#cf9d79', '#7d5140'), pale: ramp('#f8e3c6', '#40251a', '#ffffff', '#dfbf9a'), iris: '#2f7fc4', accent: ramp('#4aa8ee', '#173f73', '#a4e0ff', '#2a76c6') },
  fox: { fur: ramp('#f47c36', '#5a2110', '#ffb06a', '#c8531f'), pale: ramp('#fff3e0', '#5a2110', '#ffffff', '#efd0ac'), iris: '#c04a10', accent: ramp('#ffc93c', '#8a3208', '#fff3a6', '#ff8a2a') },
  panda: { fur: ramp('#fbf9f0', '#26322c', '#ffffff', '#cfd6d0'), pale: ramp('#ffffff', '#26322c', '#ffffff', '#dfe4de'), iris: '#3f9a4a', accent: ramp('#62c15a', '#1d5a2c', '#b4ec90', '#3a9345'), dark: ramp('#46554f', '#1c2622', '#6d7f77', '#333f3a') },
  axolotl: { fur: ramp('#ffb3c7', '#74304b', '#ffdbe5', '#ea8ba8'), pale: ramp('#ffe6ec', '#74304b', '#ffffff', '#f7c0cf'), iris: '#7a3fc0', accent: ramp('#e8559a', '#74204f', '#ff9ccb', '#b93a80'), glow: ramp('#a8ecff', '#2f6f9a', '#f2feff', '#6cc6ea') },
};
const GOLD = LOOK.cat.accent;

const EYES = {
  open: ['.KK.', 'KWWK', 'KWKK', 'KIIK', '.KK.'],
  shut: ['....', '....', '....', 'KKKK', '....'],
  joy: ['....', '.KK.', 'K..K', 'K..K', '....'],
  sleep: ['....', '....', 'K..K', '.KK.', '....'],
  ouch: ['K...', '.KK.', '...K', '.KK.', 'K...'],
};
const MOUTHS = {
  smile: ['K.KK.K', '.K..K.'],
  small: ['......', '..KK..'],
  open: ['KKKKKK', 'KMMMMK', '.KTTK.', '..KK..'],
  wide: ['.KKKK.', 'KMMMMK', 'KMMMMK', 'KMTTMK', '.KKKK.'],
  chew: ['......', '.KKKK.'],
  o: ['..KK..', '.KMMK.', '..KK..'],
};

// Draws one pose. Returns the picture and where a hat, glasses and a scarf go.
function paint(id, form, pose) {
  if (pose.startsWith('walk_l')) {                          // the same step, seen from the other side
    const r = paint(id, form, pose.replace('_l', '_r'));
    return { px: r.px.mirror(), pins: r.pins.map(([x, y]) => [-x, y]) };
  }
  const q = { down: 0, ear: 0, dir: 0, eye: 'open', mouth: 'smile', arm: 'down', step: 0, ...POSE[pose] };
  const s = SHAPE[form], look = LOOK[id], p = new Px(CANVAS, CANVAS);
  const by = FEET - s.body + Math.max(0, q.down - 1), hx = CX + q.dir, hy = FEET - s.head + q.down;
  const u = s.rx / 15, side = q.dir ? -1 : 1;               // the tail trails behind a walk
  const g = {
    p, id, form, look, q, side, s, bodyY: by, faceX: hx + q.dir * 2,
    h: (dx, dy) => [hx + dx * u, hy + dy * u], u,
    b: (dx, dy) => [CX + dx, by + dy],
    // a left and a right copy of a mask given for the left side
    pair: (m, r, o) => { p.part(m, r, o); p.part(flip(m, hx), r, o); },
  };
  const art = SPECIES[id];
  art.back?.(g);
  // feet: one is lifted in a walk
  const limb = art.limb?.(look) ?? look.fur;
  for (const [i, sx] of [[1, -1], [2, 1]]) {
    const lift = q.step === i ? 2 : 0, fwd = q.step === i ? 2 : q.step ? -1 : 0;
    p.part(ell(CX + sx * s.foot + fwd, FEET - 3 - lift, s.fr, 2.1), limb, { shade: 1, light: false });
  }
  p.part(ell(CX, by, s.bx, s.by), look.fur, { shade: 3 });
  const belly = ell(CX + q.dir, by + 1.5, s.bx * 0.62, s.by * 0.72);
  p.fill(belly, (x, y) => (belly(x, y + 2) ? look.pale.b : look.pale.d));
  art.front?.(g);
  art.ears?.(g);
  p.part(ell(hx, hy, s.rx, s.ry), look.fur, { shade: 3 });
  art.face?.(g);
  face(g, hx, hy);
  art.top?.(g);
  for (const sx of [-1, 1]) arm(g, sx, limb);
  // nothing sinks into the floor: what a crouch pushes down is cut off with a clean edge
  for (let x = 0; x < CANVAS; x++) for (let y = GROUND; y < CANVAS; y++) {
    const o = p.get(x, y);
    if (o != null) { p.set(x, y, null); if (y === GROUND) p.set(x, y - 1, look.fur.o); }
  }
  return { px: p, pins: [[Math.round(hx - CX), Math.round(hy - s.ry) - GROUND], [Math.round(g.faceX - CX), Math.round(hy - 0.5) + 1 - GROUND], [Math.round(hx - CX), Math.round(hy + s.ry) - 1 - GROUND]] };
}

// An arm is one smooth stub that flows out of the body: body colour, wide at the shoulder, no line
// where it leaves the body and only a soft shadow where it lies on it. No elbow, no wrist.
const ARM = [
  { S: [5.8, -6], down: [7.6, -4], up: [9.8, -7.8], mouth: [3.8, -6], side: [6.6, -4.6], w: 1.9, w2: 1.4 },
  { S: [7, -11.8], down: [9.8, -7.8], up: [12.4, -14.8], mouth: [4.6, -12], side: [8.4, -9.4], w: 2.8, w2: 1.9 },
  { S: [7.8, -13.8], down: [11, -9], up: [13.8, -17.4], mouth: [5.2, -14.2], side: [9.2, -11], w: 3.2, w2: 2.2 },
];
// Palms: a soft patch at the tip, between the arm colour and the pad colour. The axolotl has smooth
// hands without pads, so it has none.
const PALM = { hamster: ['#ffd9cf', 0.75], cat: ['#ffc4dc', 0.5], bunny: ['#ff9fb4', 0.5], dragon: ['#fff1c4', 0.6], otter: ['#f8e3c6', 0.42], fox: ['#ffe6c8', 0.55], panda: ['#ffb3bd', 0.36] };
function arm({ p, q, form, look, id }, sx, r) {
  const a = ARM[form], s = SHAPE[form], kind = q.arm === 'wave' ? (sx > 0 ? 'up' : 'down') : q.arm, dy = kind === 'down' ? Math.max(0, q.down - 1) : q.down;
  const swing = kind === 'down' && q.step ? ((q.step === 1) === (sx > 0) ? 1 : -1) : 0;
  const P = ([x, y], k = 0) => [CX + sx * x + k, FEET + y + dy], S = P(kind === 'mouth' ? a.side : a.S), T = P(a[kind], swing);
  const c = look.dark ? r : look.fur, m = stroke([S, T], a.w, a.w2);
  const body = ell(CX, FEET - s.body + Math.max(0, q.down - 1), s.bx, s.by), head = ell(CX + q.dir, FEET - s.head + q.down, s.rx + 1, s.ry + 1);
  const near = ell(S[0], S[1], a.w + (kind === 'mouth' ? 0.4 : 1.2)), soft = mix(c.d, c.o, kind === 'mouth' ? 0.55 : 0.25), edge = (x, y) => !m(x, y) && (m(x - 1, y) || m(x + 1, y) || m(x, y - 1) || m(x, y + 1));
  const tip = ell(T[0], T[1], a.w2 + 1.1);
  // the chin stays in front of a resting arm
  const free = (x, y) => kind !== 'down' && tip(x, y) || !head(x, y);
  p.fill((x, y) => edge(x, y) && free(x, y) && (!body(x, y) || !near(x, y)), (x, y) => (body(x, y) ? soft : c.o));
  p.fill((x, y) => m(x, y) && free(x, y), (x, y) => (!m(x, y + 1) && !near(x, y) ? c.d : c.b));
  if (!PALM[id]) return;
  // open and round when the arm is up, a smaller patch when it hangs or rests on the chest
  const L = Math.hypot(T[0] - S[0], T[1] - S[1]), back = kind === 'up' ? 0 : 0.3, open = kind === 'up';
  const C = [T[0] - (T[0] - S[0]) / L * back, T[1] - (T[1] - S[1]) / L * back];
  p.fill(both(ell(C[0], C[1], a.w2 * (open ? 0.86 : 0.7)), (x, y) => m(x, y) && free(x, y)), mix(c.b, PALM[id][0], PALM[id][1]));
}

function face({ p, look, q, faceX }, hx, hy) {
  const y = Math.round(hy - 0.5) - 1, x = Math.round(faceX - 0.5);  // x: left of the middle line
  const pal = { K, W: WHITE, I: look.iris, M: 0x8a2440, T: 0xff7a8a };
  const eye = EYES[q.eye];
  if (look.dark && q.eye !== 'open') pal.K = 0xf4f7f2;      // the panda's eyes sit in dark patches
  p.put(eye, pal, x - 8, y);
  p.put(q.eye === 'open' ? eye : eye.map((r) => [...r].reverse().join('')), pal, x + 6, y);
  pal.K = K;
  const puff = q.mouth === 'chew' ? 1 : 0;
  for (const dx of [-11, 10]) p.fill(rect(x + dx - (dx < 0 ? puff : 0), y + 5 - puff, 3 + puff, 2 + puff), PINK);
  p.put(MOUTHS[q.mouth], pal, x - 2, y + 5);
}

// ---- species. Coordinates of h() are for a head 30 wide and 24 high.
const muzzle = (g, dy, rx, ry) => { const m = both(ell(g.faceX, g.h(0, dy)[1], rx * g.u, ry * g.u), ell(...g.h(0, 0), g.s.rx - 0.6, g.s.ry - 0.6)); g.p.fill(m, (x, y) => (m(x, y + 2) ? g.look.pale.b : g.look.pale.d)); };
const at = (g, pts) => pts.map(([x, y]) => g.h(x, y));
const star = (p, x, y, c, big) => { x = Math.round(x); y = Math.round(y); p.put(big ? ['..S..', '.SSS.', 'SSWSS', '.SSS.', 'S...S'] : ['.S.', 'SWS', '.S.'], { S: c, W: 0xffffff }, x - (big ? 2 : 1), y - (big ? 2 : 1)); };

const SPECIES = {
  hamster: {
    back(g) {
      const { p, b, side, look, form, s } = g;
      p.part(ell(...b(side * (s.bx + 1), 2), 2.4), form === 2 ? look.accent : look.fur, { shade: 1 });
      if (form === 2) for (const sx of [-1, 1]) p.part(any(ell(...b(sx * 15, -7), 5), ell(...b(sx * 20, -3), 4), ell(...b(sx * 15, 0), 4)), look.accent);
    },
    ears(g) {
      const { h, u, look, q, form, p, s } = g, e = q.ear;
      g.pair(ell(...h(-10, -10.5 + e), 4.6 * u), look.fur);
      g.pair(ell(...h(-10, -10 + e), 2.3 * u), ramp('#ffa9a0', '#e07f78'), { outline: false, shade: 0 });
      if (form === 2) for (let i = -2; i <= 2; i++) p.part(ell(CX + i * 5, g.bodyY - s.by + 2 + (Math.abs(i) < 2 ? 2 : 0), 3.4), look.accent, { shade: 1 });
    },
    face(g) { muzzle(g, 6, 12, 7); for (const sx of [-1, 1]) g.p.tint(ell(g.faceX + sx * 9 * g.u, g.h(0, 5)[1], 5 * g.u), g.look.pale.b, g.look.fur.o); },
    top(g) { if (g.form) g.p.part(any(ell(...g.h(-2, -13), 2.2), ell(...g.h(2, -13.5), 2.6)), g.form === 2 ? g.look.accent : g.look.pale, { shade: 1 }); },
  },
  cat: {
    back(g) {
      const { p, b, side, look, form, s } = g;
      const tip = b(side * (s.bx + 7), -s.by - 1);
      p.part(stroke([b(side * (s.bx - 2), 4), b(side * (s.bx + 5), 3), b(side * (s.bx + 7), -3), tip], 2), look.fur, { shade: 1 });
      if (form === 2) { p.part(ell(tip[0], tip[1] - 1, 3.6), GOLD); star(p, tip[0], tip[1] - 1, 0xfff3a6); }
    },
    ears(g) {
      const { h, look, q, form } = g, e = q.ear;
      g.pair(poly(...at(g, [[-15, -3], [-13.5 - e, -18 + e * 2], [-2, -10]])), look.fur, { shade: 1 });
      g.pair(poly(...at(g, [[-12.5, -7], [-12 - e, -14.5 + e * 2], [-6, -10]])), form === 2 ? GOLD : ramp('#ff9fc0', '#ff9fc0'), { outline: false, shade: 0 });
    },
    face(g) { muzzle(g, 7, 7, 4.5); if (g.form) for (const sx of [-1, 1]) g.p.tint(rect(Math.round(g.h(sx * 13, 1)[0]) - 1, Math.round(g.h(0, 1)[1]), 3, 1), g.look.fur.d, g.look.fur.o); },
    top(g) {
      const [x, y] = g.h(0, -7.5), r = g.form === 0 ? 2.2 : 3.4;
      g.p.fill(not(ell(x, y, r), ell(x + r * 0.55, y - r * 0.35, r * 0.85)), g.form === 0 ? g.look.pale.b : GOLD.b);
      if (g.form === 2) for (const [dx, dy] of [[-15, 6], [15, 3]]) star(g.p, ...g.b(dx, dy - 12), 0xffe27a);
    },
  },
  bunny: {
    back(g) { g.p.part(ell(...g.b(g.side * (g.s.bx + 1), 3), 3.4), g.look.pale, { shade: 1 }); },
    ears(g) {
      const { h, u, look, q, form, p } = g, e = q.ear;
      if (form) {
        const big = form === 2, w = big ? 1.5 : 1.2;
        const antler = big ? any(stroke(at(g, [[-10, -8], [-15, -15], [-14, -22]]), w), stroke(at(g, [[-14, -14], [-20, -17]]), w), stroke(at(g, [[-14.5, -18], [-19, -23]]), w))
          : stroke(at(g, [[-11, -8], [-14, -14]]), w);
        g.pair(antler, look.accent, { shade: 1 });
        if (big) for (const [x, y] of [[-20, -17], [20, -17], [-14, -22], [14, -22]]) { const [a, b] = h(x, y); p.part(ell(Math.round(a), Math.round(b), 1.6), ramp('#ff8fb4', '#a83a62'), { shade: 0, light: false }); p.set(a, b, 0xfff0a0); }
      }
      const tall = form === 0 ? 8 : 10;
      const ear = q.ear > 0 ? ell(...h(-7.5, -10 - tall * 0.45), 4 * u, tall * 0.72 * u) : ell(...h(-5.5, -9 - tall * 0.75 + e), 3.5 * u, tall * u);
      g.pair(ear, look.fur, { shade: 1 });
      const inner = q.ear > 0 ? ell(...h(-7.5, -10 - tall * 0.5), 1.8 * u, tall * 0.5 * u) : ell(...h(-5.5, -9 - tall * 0.8 + e), 1.6 * u, tall * 0.72 * u);
      g.pair(inner, ramp('#ffb0c0', '#ffb0c0'), { outline: false, shade: 0, light: false });
    },
    face(g) { muzzle(g, 7, 6.5, 4); const [, y] = g.h(0, 0); g.p.put(['PP'], { P: 0xf0708c }, Math.round(g.faceX - 0.5), Math.round(y) + 3); },
    top(g) { if (g.form === 2) star(g.p, ...g.b(0, 2), 0xffc93c, true); },
  },
  dragon: {
    back(g) {
      const { p, b, side, look, form, s } = g, wing = form === 2 ? GOLD : look.accent;
      p.part(stroke([b(side * (s.bx - 3), 5), b(side * (s.bx + 5), 5), b(side * (s.bx + 8), 0)], 2.8, 1.4), look.fur, { shade: 1 });
      const [tx, ty] = b(side * (s.bx + 8), -1);
      p.part(poly([tx - 3, ty + 1], [tx + side, ty - 5], [tx + 4, ty + 1]), wing, { shade: 1, light: false });
      if (!form) return;
      const k = form === 2 ? 1.5 : 1, up = g.q.arm === 'up' ? -5 : 0;
      for (const sx of [-1, 1]) {
        const W = (x, y) => b(sx * (s.bx - 3 + x * k), -3 + y * k + (x > 3 ? up : 0));
        p.part(poly(W(0, 2), W(6, -8), W(14, -10), W(12, -5), W(13, 0), W(9, -1), W(7, 4)), wing, { shade: 2 });
        p.fill(both(stroke([W(1, 1), W(12, -8)], 0.6), poly(W(0, 2), W(6, -8), W(14, -10), W(12, -5), W(13, 0), W(9, -1), W(7, 4))), wing.d);
      }
    },
    ears(g) {
      const { look, form, q } = g, e = q.ear, horn = form === 2 ? GOLD : ramp('#fff1c4', '#7a5a2a');
      g.pair(poly(...at(g, [[-12, -2], [-21, -7 + e], [-18.5, -1], [-20, 5 + e], [-13, 5]])), look.accent, { shade: 1 });
      const t = form === 0 ? 0 : form === 1 ? 2 : 5;
      g.pair(poly(...at(g, [[-11.5, -7], [-11.5 - t * 0.4, -16 - t], [-4, -10.5]])), horn, { shade: 1 });
      g.p.part(poly(...at(g, [[-3.6, -10], [0, -16.5], [3.6, -10]])), look.accent, { shade: 1, light: false });
    },
    face(g) { muzzle(g, 7.5, 9, 4.6); const y = Math.round(g.h(0, 0)[1]) + 3, x = Math.round(g.faceX - 0.5); g.p.set(x - 2, y, g.look.fur.d).set(x + 3, y, g.look.fur.d); },
  },
  otter: {
    back(g) {
      const { p, b, side, look, form, s } = g;
      p.part(stroke([b(side * (s.bx - 3), 5), b(side * (s.bx + 5), 4), b(side * (s.bx + 9), -1)], 3.2, 2), look.fur, { shade: 1 });
      if (form === 2) {
        p.part(any(ell(...b(side * (s.bx + 10), -4), 4.5), ell(...b(side * (s.bx + 7), -9), 3)), look.accent);
        p.fill(not(ell(...b(side * (s.bx + 10), -4), 2.4), ell(...b(side * (s.bx + 11), -4), 1.6)), WHITE);
      }
    },
    ears(g) { g.pair(ell(...g.h(-12.5, -7.5 + g.q.ear), 3.4 * g.u), g.look.fur, { shade: 1 }); g.pair(ell(...g.h(-12.5, -7.3 + g.q.ear), 1.4), g.look.pale, { outline: false, shade: 0, light: false }); },
    face(g) { muzzle(g, 6.5, 10, 6.5); const y = Math.round(g.h(0, 0)[1]) + 3, x = Math.round(g.faceX - 0.5); g.p.put(['KK'], { K }, x, y); },
    top(g) {
      const { p, h, look, form } = g, [x, y] = h(0, -11);
      if (form === 0) p.part(any(ell(x + 1, y - 1, 1.8), ell(x - 1, y, 1.5)), look.accent, { shade: 1, light: false });
      else {
        const k = form === 2 ? 1.35 : 1;                    // a wave about to break
        p.part(any(ell(x - 3 * k, y, 3.4 * k, 2.6 * k), ell(x + 1 * k, y - 2.5 * k, 3.6 * k, 3 * k), ell(x + 5 * k, y - 1 * k, 2 * k)), look.accent, { shade: 1 });
        p.fill(stroke([[x - 3 * k, y - 2 * k], [x + 1 * k, y - 4.4 * k], [x + 4 * k, y - 3 * k]], 0.6), WHITE);
      }
      if (form === 2) { const [a, b2] = g.b(0, 2); p.part(poly([a - 4, b2 - 1], [a - 2.5, b2 - 4], [a + 2.5, b2 - 4], [a + 4, b2 - 1], [a, b2 + 4]), ramp('#ffd9a8', '#a8643a'), { shade: 1 }); p.set(a - 1, b2 - 1, 0xa8643a).set(a + 1, b2 - 1, 0xa8643a).set(a, b2 + 1, 0xa8643a); }
    },
  },
  fox: {
    limb: (look) => ramp('#6e3524', look.fur.o),
    back(g) {
      const { p, b, side, look, form, s } = g, k = form === 0 ? 0.7 : form === 1 ? 1 : 1.2, x = (v) => side * (s.bx - 2 + v * k);
      if (form < 2) {
        const tail = any(ell(...b(x(7), 1 - 3 * k), 5.6 * k, 6.6 * k), ell(...b(x(9), -4 - 5 * k), 3.6 * k, 5 * k));
        p.part(tail, look.fur);
        p.fill(both(tail, ell(...b(x(10), -7 - 6 * k), 5 * k, 5.4 * k)), look.pale.b);
      } else {                                              // the tail has caught fire
        const flame = (z) => any(ell(...b(x(9), -2), 7 * z, 6.5 * z), poly(b(x(4), -4), b(x(5), -14 * z), b(x(9), -8)), poly(b(x(7), -5), b(x(11), -21 * z), b(x(15), -5)), poly(b(x(12), -3), b(x(18), -13 * z), b(x(15.5), 0)));
        p.part(flame(1), ramp('#ff6a2a', '#8a2208', '#ff9a4a', '#dc4416'));
        p.fill(flame(0.68), GOLD.b);
        p.fill(ell(...b(x(9.5), -1), 3, 3.4), 0xfff6c0);
      }
    },
    ears(g) {
      const { look, q } = g, e = q.ear;
      g.pair(poly(...at(g, [[-15.5, -2], [-14.5 - e, -20 + e * 2], [-2, -10]])), look.fur, { shade: 1 });
      g.pair(both(poly(...at(g, [[-15.5, -2], [-14.5 - e, -20 + e * 2], [-2, -10]])), (x, y) => y < g.h(0, -14.5 + e)[1]), g.form === 2 ? GOLD : ramp('#6e3524', '#5a2110'), { outline: false, shade: 0, light: false });
      g.pair(poly(...at(g, [[-12.5, -7], [-12.5, -13.5 + e], [-6, -10]])), look.pale, { outline: false, shade: 0, light: false });
    },
    face(g) {
      const o = g.look.fur.o, inside = ell(...g.h(0, 0), g.s.rx - 0.6, g.s.ry - 0.6), [, y] = g.h(0, 0);
      for (const sx of [-1, 1]) g.p.tint(both(inside, ell(g.faceX + sx * 9.5 * g.u, y + 7 * g.u, 7 * g.u, 5.4 * g.u)), g.look.pale.b, o);
      muzzle(g, 7.5, 6, 4.5);
      g.p.put(['KK'], { K }, Math.round(g.faceX - 0.5), Math.round(y) + 3);
    },
    top(g) { if (g.form) { const [x, y] = g.h(0, -7); g.p.fill(any(ell(x, y, 1.8, 2.2), poly([x - 1.8, y], [x + 0.5, y - 5], [x + 2, y])), g.form === 2 ? GOLD.b : g.look.pale.b); } },
  },
  panda: {
    limb: (look) => look.dark,
    back(g) {
      const { p, b, look, form } = g;
      p.part(ell(...b(g.side * (g.s.bx + 0.5), 4), 2.4), look.fur, { shade: 1 });
      if (form === 2) for (const sx of [-1, 1]) for (const [x, y, a] of [[17, -8, 0], [18, 0, 1]]) p.part(poly(b(sx * 7, a ? 2 : -4), b(sx * (x - 5), y - 4), b(sx * (x + 3), y), b(sx * (x - 4), y + 3)), look.accent, { shade: 1 });
    },
    ears(g) { g.pair(ell(...g.h(-11, -9.5 + g.q.ear), 4.6 * g.u), g.look.dark, { shade: 1 }); },
    face(g) {
      const y = g.h(0, 0)[1], d = g.look.dark;
      for (const sx of [-1, 1]) g.p.tint(ell(g.faceX + sx * 7.2, y + 0.8, 3.9, 4.6), d.b, g.look.fur.o);
      g.p.put(['KK'], { K }, Math.round(g.faceX - 0.5), Math.round(y) + 3);
    },
    top(g) {
      const { p, h, look, form } = g, [x, y] = h(0, -11.5), leaf = (dx, dy, tx, ty) => p.part(poly([x + dx, y + dy + 1], [x + dx + (tx - dx) * 0.35 - 2, y + ty + 2], [x + tx, y + ty], [x + tx * 0.8 + 1.5, y + dy]), look.accent, { shade: 1 });
      if (form === 2) { leaf(-1, 1, -11, -5); leaf(1, 1, 11, -5); leaf(0, 0, -5, -10); leaf(0, 0, 6, -10); } else leaf(0, 0, form ? 8 : 6, form ? -7 : -5);
      p.part(ell(x, y, 1.6, 1.3), form === 2 ? GOLD : look.accent, { shade: 0, light: false });
      if (form === 2) { const [a, c] = g.b(0, 2); p.fill(poly([a, c - 5], [a + 4, c], [a, c + 4], [a - 4, c]), look.accent.b); p.fill(stroke([[a, c - 3], [a, c + 4]], 0.5), look.accent.d); }
    },
  },
  axolotl: {
    back(g) {
      const { p, b, side, look, form, s } = g;
      if (form === 2) for (const sx of [-1, 1]) {
        const up = g.q.arm === 'up' ? -3 : 0;
        p.part(any(ell(...b(sx * 16, -9 + up), 7.5, 6), ell(...b(sx * 14, 2 - up * 0.4), 5.5, 4.5)), look.glow);
        p.fill(any(ell(...b(sx * 17, -10 + up), 3, 2.2), ell(...b(sx * 14, 2 - up * 0.4), 2, 1.6)), WHITE);
      }
      p.part(poly(b(side * (s.bx - 4), 2), b(side * (s.bx + 5), -2), b(side * (s.bx + 9), 1), b(side * (s.bx + 7), 6), b(side * (s.bx - 3), 7)), look.accent, { shade: 1 });
      p.part(stroke([b(side * (s.bx - 3), 4), b(side * (s.bx + 5), 2.5)], 2, 1), look.fur, { outline: false, shade: 1 });
    },
    ears(g) {
      const { h, look, form, q, p } = g, e = q.ear * 1.5, t = form === 0 ? 0 : form === 1 ? 2.5 : 4.5;
      for (const [y0, x1, y1] of [[4, -18.5 - t * 0.6, 6], [0, -20 - t, -2], [-5, -17.5 - t, -11 - t * 0.6]]) {
        g.pair(stroke(at(g, [[-12, y0], [x1, y1 + e]]), form ? 2 : 1.7, 1.3), look.accent, { shade: 1, light: false });
        for (const sx of [-1, 1]) { const [a, b] = h(sx * -x1, y1 + e); if (form === 2) p.part(ell(a, b, 2.1), look.glow, { shade: 0 }); else p.set(a, b, look.accent.l); }
      }
    },
    face(g) { muzzle(g, 7.5, 8, 4); const [x, y] = g.h(0, -7); for (const [dx, dy] of [[-4, 0], [4, 0], [0, -2]]) g.p.set(x + dx, y + dy, g.look.fur.d); },
    top(g) { if (g.form === 2) star(g.p, ...g.h(0, -7.5), 0x6cc6ea, true); },
  },
};

// ---- eggs
const egg = (x, y) => ell(CX, GROUND - 17, 14.6, y < GROUND - 17 ? 19 : 14.6)(x, y);
const PATTERN = {
  hamster: (x, y) => [[29, 44], [41, 48], [31, 57], [42, 60], [36, 40]].some(([a, b]) => ell(a, b, 2.6)(x, y)),
  cat: (x, y) => [[30, 46], [42, 50], [32, 60]].some(([a, b]) => not(ell(a, b, 3.4), ell(a + 1.8, b - 1.2, 2.8))(x, y)) || (x === 38 && y === 42) || (x === 40 && y === 61),
  bunny: (x, y) => [[30, 45], [42, 47], [35, 54], [28, 60], [43, 60]].some(([a, b]) => (Math.abs(x - a) + Math.abs(y - b)) <= 2 && !(x === a && y === b)),
  dragon: (x, y) => { const r = Math.floor((y - 36) / 6), t = (x + (r % 2 ? 4 : 0)) % 8, v = (y - 36) % 6; return (v === 3 && (t === 1 || t === 7)) || (v === 4 && (t === 2 || t === 6)) || (v === 5 && t > 2 && t < 6); },
  otter: (x, y) => [46, 53, 60].some((b) => { const t = (x + b) % 8; return y === b + (t < 4 ? (t === 0 || t === 3 ? 0 : -1) : t === 4 || t === 7 ? 0 : 1) || y === b + 1 + (t < 4 ? (t === 0 || t === 3 ? 0 : -1) : t === 4 || t === 7 ? 0 : 1); }),
  fox: (x, y) => { const t = x % 8, v = 56 + (t < 4 ? -t * 2 : (t - 8) * 2 + 0); return y > v; },
  panda: (x, y) => [[29, 47, 1], [41, 44, -1], [38, 56, 1], [29, 60, -1]].some(([a, b, d]) => poly([a - 4, b + 2 * d], [a, b - 2], [a + 4, b - 2 * d], [a, b + 2])(x, y)),
  axolotl: (x, y) => [[29, 48], [36, 43], [43, 50], [33, 57], [41, 61]].some(([a, b]) => { const r = Math.hypot(x - a, y - b); return r <= 2.6 && r > 1.4; }),
};
const SHELL = (id) => { const look = LOOK[id]; return id === 'panda' ? ramp('#e6f5d8', look.accent.o) : id === 'bunny' ? ramp('#ffe3ea', look.fur.o) : ramp(mix(look.fur.b, 0xffffff, 0.62), look.fur.o); };
export function eggs(id) {
  const look = LOOK[id], shell = SHELL(id);
  const mark = id === 'panda' ? look.accent.b : id === 'bunny' ? 0xff9ab4 : look.fur.b;
  const base = () => { const p = new Px(CANVAS, CANVAS); p.part(egg, shell, { shade: 3 }); p.tint(both(egg, PATTERN[id]), mark, shell.o); p.fill(stroke([[29, 47], [30, 43]], 1), WHITE); return p; };
  const crack = (p, y0) => { for (let x = 23; x <= 48; x++) { const y = y0 + [0, 1, 2, 3, 2, 1][x % 6]; if (egg(x, y)) p.set(x, y, shell.o); } return p; };
  const plain = base(), cracked = base();
  cracked.put(['..K..', '.K...', 'K.K..', '.K.K.', '...K.', '..K..'], { K: shell.o }, 37, 40);
  const peek = (eye) => {
    const p = base();
    const hole = (x, y) => egg(x, y) && y > 47 + [0, 1, 2, 3, 2, 1][x % 6] && y < 60 - [0, 1, 2, 3, 2, 1][(x + 3) % 6];
    p.fill(hole, 0x2a1c3a); crack(p, 47); crack(p, 57);
    const pal = { K: 0x2a1c3a, W: WHITE, I: look.iris };
    const e = eye === 'open' ? ['.WW.', 'WWWW', 'WIKW', 'WKKW', '.WW.'] : eye === 'shut' ? ['....', '....', 'WWWW', '....', '....'] : ['....', '.WW.', 'W..W', 'W..W', '....'];
    p.put(e, pal, 29, 51); p.put(e, pal, 39, 51);
    return p;
  };
  return { e0_idle: plain, e1_idle: cracked, e2_idle: peek('open'), e2_blink: peek('shut'), e2_happy: peek('joy') };
}
export const EGG_PIN = [0, -34];

export const sprites = (id) => Object.fromEntries([1, 2, 3].flatMap((form) => poseIds.map((pose) => [`${form}_${pose}`, paint(id, form - 1, pose)])));

// Portraits for the collection: the same head, drawn small.
export function minis(id) {
  const e = new Px(24, 24), look = LOOK[id];
  const small = (x, y) => ell(11.5, 13, 7.2, y < 13 ? 9.4 : 7.6)(x, y);
  const shell = SHELL(id).b;
  e.part(small, { o: look.fur.o, b: shell, l: WHITE, d: mix(shell, look.fur.b, 0.35) }, { shade: 2 });
  const spot = id === 'panda' ? look.accent.b : id === 'bunny' ? 0xff9ab4 : look.fur.b;
  for (const [x, y] of [[8, 10], [14, 8], [10, 16], [15, 14]]) e.fill(ell(x, y, 1.3), spot);
  const heads = [0, 1, 2].map((form) => {
    const p = new Px(40, 40), s = { rx: form ? 8.6 : 7.4, ry: form ? 7.2 : 6.4, bx: 6, by: 5 }, hx = 19.5, hy = 24;
    const g = { p, form, look, q: { ear: 0, arm: 'down', dir: 0 }, side: 1, s, bodyY: 60, faceX: hx, u: s.rx / 15, h: (dx, dy) => [hx + dx * s.rx / 15, hy + dy * s.rx / 15], b: () => [-50, -50], pair: (m, r, o) => { p.part(m, r, o); p.part(flip(m, hx), r, o); }, mini: true };
    SPECIES[id].ears(g);
    p.part(ell(hx, hy, s.rx, s.ry), look.fur, { shade: 2 });
    const o = look.fur.o;
    if (id === 'panda') for (const sx of [-1, 1]) p.fill(ell(hx + sx * 4, hy + 0.5, 2.4, 2.8), look.dark.b);
    else p.tint(ell(hx, hy + 4.4, id === 'hamster' ? 7 : 4.6, 3), look.pale.b, o);
    if (form === 2) star(p, hx - 0.5, hy - 4, id === 'hamster' || id === 'bunny' ? 0xe8a03a : id === 'panda' ? 0x3a9345 : id === 'axolotl' ? 0x4aa8ee : 0xffd75a);
    if (id === 'panda') p.part(poly([19, 18], [21, 13], [26, 13], [24, 17]), look.accent, { shade: 1, light: false });
    for (const x of [15, 23]) p.put(['WK', 'KK', 'KK'], { K, W: WHITE }, x, 23);
    p.put(['K..K', '.KK.'], { K }, 18, 27);
    p.fill(rect(12, 26, 2, 1), PINK).fill(rect(26, 26, 2, 1), PINK);
    return p.crop();
  });
  return [e.crop(), ...heads];
}
