// Contact sheets for looking at the art while drawing: node preview.mjs <what> <out.png> [zoom]
//   forms, minis, things, rooms     what there is
//   <species>                       every movement of its three sizes
//   <movement>                      that movement for all eight, in the three sizes
//   moves                           the picture in MOTION.md
import fs from 'fs';
import { Px, png } from './pixel.mjs';
import { eggs, minis, speciesIds } from './monsters.mjs';
import { clipIds, moves, still } from './moves.mjs';
const [what, out, zoom = '4'] = process.argv.slice(2);
const sheet = (rows, w, h, bg = 0xbfe8dd) => { const p = new Px(Math.max(...rows.map((r) => r.length)) * w, rows.length * h).fill(() => true, bg); rows.forEach((r, j) => r.forEach((c, i) => p.draw(c, i * w + ((w - c.w) >> 1), (j + 1) * h - c.h - 1))); return p; };
const lines = (all, n) => Array.from({ length: Math.ceil(all.length / n) }, (_, i) => all.slice(i * n, i * n + n));
const row = (id, form, clip) => moves(form)[clip].steps.map((_, i) => { const s = still(id, form, clip, i); return new Px(72, 86).draw(s.px, 0, 14 - s.hop); });
let s;
if (what === 'forms') s = sheet(lines(speciesIds.flatMap((id) => { const e = eggs(id); return [e.e0_idle, e.e1_idle, e.e2_idle, ...[0, 1, 2].map((f) => still(id, f, 'idle').px)].map((x) => x.crop()); }), 12), 72, 66);
else if (what === 'minis') s = sheet(lines(speciesIds.flatMap(minis), 8), 28, 28);
else if (speciesIds.includes(what)) s = sheet(clipIds.flatMap((c) => [0, 1, 2].map((f) => row(what, f, c))), 72, 88);
else if (clipIds.includes(what)) s = sheet(speciesIds.flatMap((id) => [0, 1, 2].map((f) => row(id, f, what))), 72, 88);
else if (what === 'moves') s = sheet([['cat', 'walk', [0, 1, 2, 3, 4, 5, 6, 7]], ['cat', 'jump', [0, 1, 2, 3, 4, 5, 7, 8]], ['bunny', 'wave', [0, 1, 2, 3, 4, 5, 7, 15]], ['panda', 'eat', [0, 1, 2, 3, 4, 6, 7, 8]], ['fox', 'read', [0, 1, 2, 3, 4, 5, 0, 1]]].map(([id, clip, l]) => { const r = row(id, 1, clip); return l.map((i) => r[i]); }), 64, 80);
else s = (await import(`./${what}.mjs`)).sheet();
fs.writeFileSync(out, png(s, Number(zoom)));
