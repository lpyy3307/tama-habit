// Pictures for the website, made from the app's own drawings: node site.mjs <site/art>
import fs from 'fs';
import path from 'path';
import { Px, any, both, ell, png, ramp, rect } from './pixel.mjs';
import { eggs, GROUND, speciesIds, sprites } from './monsters.mjs';
import { room } from './rooms.mjs';
import { props, signs, wear } from './things.mjs';

const out = process.argv[2] ?? '../../site/art';
fs.mkdirSync(out, { recursive: true });
const save = (name, p, zoom = 1, bg = null) => fs.writeFileSync(path.join(out, `${name}.png`), png(p, zoom, bg));
const art = Object.fromEntries(speciesIds.map((id) => [id, sprites(id)]));

// A monster standing with its feet at (x, y), dressed the way the app does it.
const stand = (p, id, pose, x, y, things = []) => {
  const s = art[id][pose];
  p.draw(s.px, x - 36, y - GROUND);
  for (const n of things) { const w = wear[n], pin = s.pins[n < 8 ? 0 : n < 16 ? 1 : 2]; p.draw(w.px, x + pin[0] + w.x, y + pin[1] + w.y); }
  return p;
};

// ---- the doll's house: four rooms of the app behind one front
const W = 268, H = 248, RX = [11, 137], RY = [60, 154], INK = 0x3a2230;
const TILE = ramp('#e4573d', '#5e1624', '#ff8a6a', '#b93a2c'), WALL = ramp('#f7e3b5', '#5a3a2c', '#fff6dc', '#dcb87a'), WOOD = ramp('#8a5a3a', '#3a2230', '#a8744c', '#6a4028');
function house(f) {
  const p = new Px(W, H), roof = (x, y) => y >= 13 && y < 58 && x >= 1 + (57 - y) * 0.8 && x <= W - 2 - (57 - y) * 0.8;
  p.part(rect(198, 1, 20, 34), ramp('#c9604a', '#5e1624', '#e48a70', '#a04434'), { shade: 2 }); p.part(rect(195, 0, 26, 6), WALL, { shade: 1 });
  p.part(roof, TILE, { shade: 3 });
  p.fill((x, y) => roof(x, y) && y > 15 && y < 55 && (y % 7 === 0 || (y % 7 < 6 && (x + (Math.floor(y / 7) % 2) * 6) % 12 === 0)), TILE.d);
  p.part(rect(5, 55, W - 10, H - 57), WALL, { shade: 3 });
  p.part(rect(0, 53, W, 6, 1), WOOD, { shade: 2 });
  // attic window with a lookout
  p.part(ell(133.5, 35, 14), WALL, { shade: 2 }); p.fill(ell(133.5, 35, 11), INK); p.fill(ell(133.5, 35, 10), 0x2f4a78);
  const peek = art.cat[f ? '1_blink' : '1_idle'].px, hole = ell(133.5, 35, 10);
  peek.each((x, y) => { const c = peek.get(x, y), a = x + 98, b = y - 11; if (c != null && hole(a, b)) p.set(a, b, c); });
  const rooms = [['bed', 'day'], ['living', 'day'], ['kitchen', 'day'], ['bath', 'day']].map(([id, t]) => room(id, t));
  // who is at home
  stand(rooms[0], 'hamster', '2_sleep', 60, 74); rooms[0].draw(props.quilt, 29, 57); rooms[0].draw(props.zzz, f ? 84 : 82, f ? 14 : 17);
  stand(rooms[1], 'dragon', '3_idle', 58, 82); rooms[1].draw(props.book, 46, 64 + f); rooms[1].draw(f ? props.fly1 : props.fly2, 88, f ? 32 : 35);
  stand(rooms[2], 'fox', f ? '3_chew' : '3_eat', 38, 82, [6]); rooms[2].draw(props.pot, 66, 60); rooms[2].draw(props.steam, f ? 76 : 78, f ? 42 : 45); rooms[2].draw(props.steam, f ? 88 : 86, f ? 45 : 42);
  stand(rooms[3], 'axolotl', f ? '2_happy' : '2_idle', 58, 72); rooms[3].draw(props.tub, 25, 58);
  rooms[3].draw(props.bubble, 16, f ? 38 : 44); rooms[3].draw(props.bubble, 92, f ? 30 : 34);
  rooms.forEach((r, i) => { const x = RX[i % 2], y = RY[i >> 1]; p.fill(rect(x - 2, y - 2, 124, 94), INK); p.draw(r, x, y); });
  p.fill(rect(9, H - 3, W - 18, 3), WALL.d);
  return p;
}
const two = [0, 1].map(house), both2 = new Px(W * 2, H);
two.forEach((h, i) => both2.draw(h, i * W, 0));
save('house', both2);

// ---- garden
const cloud = new Px(58, 22); cloud.fill(any(ell(14, 14, 11, 7), ell(28, 10, 12, 9), ell(43, 14, 12, 7), rect(6, 14, 46, 7, 3)), 0xffffff); cloud.fill(both((x, y) => cloud.get(x, y) != null, (x, y) => y > 17), 0xd6efff);
save('cloud', cloud);
const grass = new Px(48, 12); grass.fill((x, y) => y >= 5 - [0, 2, 4, 1, 3, 0, 2, 1][(x * 5) % 8 >> 0] * ((x % 3 === 0) ? 1 : 0.4), 0x4fae5c); grass.fill((x, y) => y >= 8, 0x3f9a50); for (const [x, c] of [[7, 0xffffff], [25, 0xffc93c], [40, 0xff8fb4]]) { grass.set(x, 2, c).set(x - 1, 3, c).set(x + 1, 3, c).set(x, 4, c).set(x, 3, 0xe89a22); }
save('grass', grass);

// ---- the growth of one monster, and all eight as egg and grown-up, on equal canvases
const strip = (list) => { const p = new Px(72 * list.length, 72); list.forEach((q, i) => p.draw(q, i * 72, 0)); return p; };
save('grow', strip([eggs('fox').e0_idle, art.fox['1_happy'].px, art.fox['2_happy'].px, art.fox['3_happy'].px]));
for (const id of speciesIds) save(id, strip([eggs(id).e0_idle, eggs(id).e2_idle, art[id]['1_happy'].px, art[id]['3_happy'].px]));

// clothes on a shelf: hats, glasses, scarves
const shelf = new Px(8 * 36, 3 * 30); wear.forEach((w, i) => shelf.draw(w.px, (i % 8) * 36 + ((36 - w.px.w) >> 1), Math.floor(i / 8) * 30 + ((30 - w.px.h) >> 1))); save('clothes', shelf);

// thank-you picture: everyone in a row
const row = new Px(8 * 56 + 24, 74); ['axolotl', 'panda', 'otter', 'hamster', 'dragon', 'bunny', 'cat', 'fox'].forEach((id, i) => stand(row, id, i % 3 === 1 ? '3_wave' : '3_happy', 40 + i * 56, 72)); save('row', row);

// icon, and the card that chat apps show for a link (1200 x 630)
save('icon', (() => { const e = eggs('fox').e2_idle.crop(), s = Math.max(e.w, e.h), p = new Px(s, s); return p.draw(e, (s - e.w) >> 1, s - e.h); })(), 4);
const card = new Px(400, 210).fill(() => true, 0x7fd0f0); card.fill((x, y) => y > 186, 0x4fae5c).fill((x, y) => y > 192, 0x3f9a50);
card.draw(cloud, 12, 14).draw(cloud, 330, 30);
stand(card, 'panda', '3_wave', 34, 192); stand(card, 'bunny', '3_happy', 366, 192, [2]);
const small = two[0]; for (let y = 0; y < 202; y++) for (let x = 0; x < W; x++) { const c = small.get(x, y); if (c != null) card.set(x + 66, y + 8, c); }
save('card', card, 3);
