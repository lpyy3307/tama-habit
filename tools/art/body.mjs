// One body for all eight monsters. Legs, trunk, head and arms are layers of their own, so a key picture
// can move any of them alone. moves.mjs lists the key pictures; MOTION.md explains the rules.
import { Px, any, both, ell, mix, ramp, stroke } from './pixel.mjs';
import { CANVAS, GROUND, LOOK, PALM, SPECIES, face } from './monsters.mjs';
import { props } from './things.mjs';

const CX = 35.5, FEET = GROUND - 1, RAD = Math.PI / 180;
// Baby, big and super, in dots. head and body: height of the middle above the feet; hip: from the middle
// line; aw: half the width of an arm; hand: its radius; sh: where the shoulder sits on the trunk.
export const SHAPE = [
  { rx: 13.6, ry: 10.6, head: 19.5, bx: 7.6, by: 5.6, body: 7.5, hip: 4, foot: 3, leg: 2.4, arm: 5, aw: 1.6, hand: 2.1, sh: 0.72 },
  { rx: 14.6, ry: 11.6, head: 28, bx: 9, by: 8.2, body: 12.5, hip: 5, foot: 3.7, leg: 3, arm: 7.6, aw: 2, hand: 2.6, sh: 0.74 },
  { rx: 15.6, ry: 12.4, head: 31.5, bx: 10, by: 9.6, body: 14, hip: 5.6, foot: 4.1, leg: 3.4, arm: 8.8, aw: 2.3, hand: 3, sh: 0.74 },
];
// What a key picture may set. Everything is in dots, arms are in degrees: 0 hangs down, 90 points
// sideways, 130 is as high as a short arm goes without covering the face.
export const REST = {
  by: 0, bx: 0, sq: 0,                                      // trunk: down, sideways, squash (minus: stretch)
  hx: 0, hy: 0, hsq: 0, ear: 0, tail: 0,                    // head: sideways, down, squash; ears and tail follow
  dir: 0, sit: false,                                       // 1 looks and walks right; the app mirrors it for left
  L: {}, R: {},                                             // feet: { x: forward, y: up, toe: 1 toe down, -1 toe up }
  aL: 12, aR: 12, la: 1,                                    // arms, and their length
  eye: 'open', mouth: 'smile',
  hold: null, px: 0, py: 0,                                 // a thing in its hands, and where it is
};
// Held things that differ for every monster.
const thing = (id, name) => props[name === 'snack' || name === 'bitten' ? `${name}_${id}` : name];

// Draws one key picture. `front` holds the arms and what they carry: it goes over the clothes.
export function paint(id, form, key) {
  const f = { ...REST, ...key }, s0 = SHAPE[form], look = LOOK[id], art = SPECIES[id], p = new Px(CANVAS, CANVAS);
  const s = { ...s0, bx: s0.bx + f.sq * 0.6, by: s0.by - f.sq * 0.5 }, sit = f.sit ? (form ? 4 : 2) : 0;
  const by = FEET - s0.body + f.by + sit + f.sq * 0.5, cx = CX + f.bx;
  const hx = CX + f.hx + f.dir, hy = FEET - s0.head + f.hy + sit;
  const rx = s0.rx + f.hsq * 0.5, ry = s0.ry - f.hsq * 0.5, u = s0.rx / 15, side = f.dir ? -1 : 1;   // the tail trails behind a walk
  const g = {
    p, id, form, look, side, s: { ...s, rx, ry }, u, bodyY: by, faceX: hx + f.dir * 2,
    q: { ear: f.ear, dir: f.dir, eye: f.eye, mouth: f.mouth, arm: Math.max(f.aL, f.aR) > 100 ? 'up' : 'down' },
    h: (dx, dy) => [hx + dx * u, hy + dy * u],
    b: (dx, dy) => [cx + dx, by + dy + f.tail * Math.max(0, (Math.abs(dx) - 6) / 8)],                // the farther out, the later it follows
    pair: (m, r, o) => { p.part(m, r, o); p.part((x, y) => m(2 * hx - x, y), r, o); },
  };
  const limb = id === 'fox' ? ramp('#8a4630', look.fur.o, '#a85c3e', '#6e3524') : art.limb?.(look) ?? look.fur, armC = look.dark ? limb : look.fur;
  const dim = (r) => ({ ...r, b: mix(r.b, r.d, 0.75), l: r.b, d: mix(r.d, r.o, 0.25) });             // the far side of the body
  const trunk = ell(cx, by, s.bx, s.by), head = ell(hx, hy, rx, ry), chin = ell(hx, hy, rx + 1, ry + 1);

  // A short thigh grows out of the trunk; the foot has a heel and a toe.
  const leg = (sx, { x = 0, y = 0, toe = 0 }, far) => {
    const paw = far ? dim(limb) : limb, fur = far ? dim(armC) : armC;
    const hip = f.dir ? sx * -f.dir * 1.6 : sx * s0.hip, fx = CX + hip + x, fy = FEET - y, t = f.dir || sx * 0.6;
    p.part(stroke([[cx + hip * 0.9, by + s.by * 0.45], [fx - f.dir * 0.6, fy - 2.5]], s0.leg, s0.leg - 0.5), fur, { shade: 0, light: false });
    const heel = ell(fx - t * 1.2, fy - 1.6 - Math.max(0, toe), s0.foot * 0.72, 2.1), ball = ell(fx + t * 1.6, fy - 1.5 - Math.max(0, -toe), s0.foot * 0.8, 2);
    p.part(both(any(heel, ball), (_, yy) => yy <= fy), paw, { shade: 0, light: false });
  };
  // Sitting, its soles face you.
  const sole = (sx) => {
    const x = CX + sx * (s0.hip + 3), y = FEET - s0.foot * 0.72 + 0.4, r = s0.foot * 0.86;
    p.part(both(ell(x, y, r, r), (_, yy) => yy <= FEET), limb, { shade: 1, light: false });
    if (form) p.fill(ell(x, y + 0.6, r * 0.45, r * 0.4), PALM[id] ? mix(limb.b, PALM[id][0], 0.7) : limb.l);
  };
  // One short curve without an elbow: narrow at the shoulder, a round hand at the end.
  const arm = (to, sx, a, layer) => {
    const up = a > 90, turned = f.dir ? (sx === -f.dir ? 0.3 : 0.62) : a > 84 ? 0.94 : a > 50 ? 0.85 : s0.sh;
    const S = [cx + sx * s.bx * turned, by - s.by * 0.42], len = s0.arm * (up ? 1.12 : 1) * f.la;
    const T = [S[0] + sx * Math.sin(a * RAD) * len, S[1] + Math.cos(a * RAD) * len], bow = up ? 1.2 : 1;
    const mid = [(S[0] + T[0]) / 2 + sx * Math.cos(a * RAD) * bow, (S[1] + T[1]) / 2 + (up ? Math.sin(a * RAD) * bow : 0)];
    const pts = [S, [0, 1].map((i) => S[i] * 0.25 + mid[i] * 0.5 + T[i] * 0.25), T];
    const m = any(stroke(pts, s0.aw, s0.aw + 0.2), ell(T[0], T[1], s0.hand)), c = layer === 'far' ? dim(armC) : armC;
    if (layer === 'far') return to.part(m, c, { shade: 1, light: false });
    const near = ell(S[0], S[1], s0.aw + 1.3), soft = mix(c.d, c.o, 0.45), over = up || layer === 'front' || a < -60;
    const free = (x, y) => over || !chin(x, y);             // the chin stays in front of a resting arm
    const edge = (x, y) => !m(x, y) && (m(x - 1, y) || m(x + 1, y) || m(x, y - 1) || m(x, y + 1));
    to.fill((x, y) => edge(x, y) && free(x, y) && (!trunk(x, y) || !near(x, y)), (x, y) => (trunk(x, y) && !up ? soft : c.o));
    to.fill((x, y) => m(x, y) && free(x, y), (x, y) => (!m(x, y + 1) && !near(x, y) ? c.d : c.b));
    if (PALM[id] && up) to.fill(both(ell(T[0], T[1], s0.hand * 0.62), m), mix(c.b, PALM[id][0], Math.max(0.55, PALM[id][1])));
  };

  art.back?.(g);
  const near = -f.dir;                                      // walking right, its left side is nearer to you
  if (f.dir) { arm(p, -near, f.aR, 'far'); leg(-near, f.R, true); leg(near, f.L); } else if (!f.sit) { leg(-1, f.L); leg(1, f.R); }
  p.part(trunk, look.fur, { shade: 3 });
  if (!f.sit && !look.dark) for (const sx of f.dir ? [near] : [-1, 1]) {                             // no line between trunk and thigh
    const hip = f.dir ? 1.6 * sx : sx * s0.hip;
    p.fill(both(ell(cx + hip * 0.9, by + s.by * 0.8, s0.leg - 0.4, 2.6), (_, y) => y > by), (x, y) => (p.get(x, y) === look.fur.o ? look.fur.d : p.get(x, y)));
  }
  const belly = ell(cx + f.dir * 2, by + 1, s.bx * 0.6, s.by * 0.7);
  p.fill(both(belly, trunk), (x, y) => (belly(x, y + 2) ? look.pale.b : look.pale.d));
  if (f.sit) { sole(-1); sole(1); }
  art.front?.(g); art.ears?.(g);
  p.part(head, look.fur, { shade: 3 });
  art.face?.(g); face(g, hx, hy); art.top?.(g);
  let front = null;
  if (f.hold) {
    const o = thing(id, f.hold), top = Math.min(Math.round(hy + ry * 0.62 + f.py), GROUND - o.box().y1);                // it may rest on the floor
    front = new Px(CANVAS, CANVAS).draw(o, Math.round(hx + f.px - o.w / 2), top);
    arm(front, -1, f.aL, 'front'); arm(front, 1, f.aR, 'front');
  } else if (f.dir) arm(p, near, f.aL, 'near');
  else { arm(p, -1, f.aL, 'near'); arm(p, 1, f.aR, 'near'); }
  // Nothing sinks into the floor: what a crouch pushes down is cut off with a clean edge.
  for (const l of front ? [p, front] : [p]) for (let x = 0; x < CANVAS; x++) for (let y = GROUND; y < CANVAS; y++) if (l.get(x, y) != null) { l.set(x, y, null); if (y === GROUND) l.set(x, y - 1, look.fur.o); }
  return { px: p, front };
}

// Where a hat, glasses and a scarf go, in dots from the bottom centre. It is the same for every species.
export function pins(form, key) {
  const f = { ...REST, ...key }, s = SHAPE[form], x = f.hx + f.dir, y = FEET - s.head + f.hy + (f.sit ? (form ? 4 : 2) : 0) - GROUND, ry = s.ry - f.hsq * 0.5;
  return [[x, Math.round(y - ry)], [x + f.dir * 2, Math.round(y - 0.5) + 1], [x, Math.round(y + ry) - 1]].map((q) => q.map(Math.round));
}
