// Tests every movement against the rules of MOTION.md: node tools/art/check.mjs
import { REST } from './body.mjs';
import { moves } from './moves.mjs';

const bad = [], SIZE = ['baby', 'big', 'super'];
for (const form of [0, 1, 2]) for (const [name, { loop, steps }] of Object.entries(moves(form))) {
  const no = (i, why) => bad.push(`${SIZE[form]} ${name} ${i}: ${why}`), n = steps.length;
  steps.forEach((s, i) => {
    const k = { ...REST, ...s }, next = steps[i + 1] ?? (loop ? steps[0] : null), before = steps[i - 1] ?? (loop ? steps[n - 1] : null);
    for (const q of Object.keys(s)) if (!(q in REST) && !['t', 'hop', 'go'].includes(q)) no(i, `unknown word "${q}"`);
    if (!(Number.isInteger(s.t) && s.t > 0)) no(i, 'needs a whole number of ticks');
    if (Math.max(k.aL, k.aR) > 130) no(i, 'an arm above 130 degrees covers the face');
    if (next && Math.abs((next.hy ?? 0) - k.hy) > 6) no(i, 'the head jumps more than 6 dots');
    if (next && Math.abs((next.hx ?? 0) - k.hx) > 3) no(i, 'the head slides more than 3 dots');
    if (s.go && name !== 'walk') no(i, 'only a walk moves over the floor');
    // Up from a crouch, down into a squash. A fright starts without a warning, and wings need none.
    if (s.hop && !before?.hop && !['oops', 'fly'].includes(name) && !(before?.sq > 0)) no(i, 'jumps without a crouch before it');
    if (s.hop && next && !next.hop && name !== 'fly' && !(next.sq > 0)) no(i, 'lands without a squash after it');
  });
  if (name !== 'walk') continue;
  // The floor under a foot that stands: dots walked so far plus the foot's own place must not change.
  let gone = 0;
  const floor = { L: null, R: null };
  for (let i = 0; i < 2 * n; i++) {
    const s = steps[i % n];
    gone += s.go ?? 0;
    for (const f of ['L', 'R']) {
      const down = !s.hop && !s[f]?.y, at = gone + (s[f]?.x ?? 0);
      if (down && floor[f] != null && floor[f] !== at) no(i % n, `foot ${f} slides ${at - floor[f]} dots`);
      floor[f] = down ? at : null;
    }
    if (!s.hop && s.L?.y && s.R?.y) no(i % n, 'both feet are in the air');
  }
}
for (const b of bad) console.error(b);
if (bad.length) process.exit(1);
console.log('Movements: PASS');
