// Contact sheets for looking at the art while drawing: node preview.mjs <what> <out.png> [zoom]
import fs from 'fs';
import { Px, png } from './pixel.mjs';
const [what, out, zoom = '4'] = process.argv.slice(2);
const sheet = (cells, cols, w, h, bg = 0xbfe8dd) => { const p = new Px(cols * w, Math.ceil(cells.length / cols) * h).fill(() => true, bg); cells.forEach((c, i) => c && p.draw(c, (i % cols) * w + Math.floor((w - c.w) / 2), Math.floor(i / cols) * h + h - c.h - 1)); return p; };
let s;
const m = await import('./monsters.mjs');
if (what === 'forms') s = sheet(m.speciesIds.flatMap((id) => { const a = m.sprites(id), e = m.eggs(id); return [e.e0_idle, e.e1_idle, e.e2_idle, a['1_idle'].px, a['2_idle'].px, a['3_idle'].px].map((x) => x.crop()); }), 12, 72, 66);
else if (what === 'minis') s = sheet(m.speciesIds.flatMap(m.minis), 8, 28, 28);
else if (m.speciesIds.includes(what)) { const a = m.sprites(what); s = sheet([1, 2, 3].flatMap((f) => m.poseIds.map((q) => a[`${f}_${q}`].px)), 13, 72, 72); }
else s = (await import(`./${what}.mjs`)).sheet();
fs.writeFileSync(out, png(s, Number(zoom)));
