// Pictures for the website, made from the app's own drawings: node site.mjs <site/art>
import fs from 'fs';
import path from 'path';
import { Px, any, both, ell, not, png, poly, ramp, rect, stroke } from './pixel.mjs';
import { eggs, GROUND, speciesIds } from './monsters.mjs';
import { moves, still } from './moves.mjs';
import { room } from './rooms.mjs';
import { props, signs, wear } from './things.mjs';

const out = process.argv[2] ?? '../../site/art';
fs.mkdirSync(out, { recursive: true });
const save = (name, p, zoom = 1, bg = null) => fs.writeFileSync(path.join(out, `${name}.png`), png(p, zoom, bg));
const happy = (id, form) => still(id, form, 'jump', 4);

// A monster standing with its feet at (x, y), dressed the way the app does it.
const stand = (p, s, x, y, things = []) => {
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
  const peek = still('cat', 0, 'idle', f === 3 ? 1 : 0).px, hole = ell(133.5, 35, 10);
  peek.each((x, y) => { const c = peek.get(x, y), a = x + 98, b = y - 10; if (c != null && hole(a, b)) p.set(a, b, c); });
  const rooms = [['bed', 'day'], ['living', 'day'], ['kitchen', 'day'], ['bath', 'day']].map(([id, t]) => room(id, t));
  // who is at home
  const odd = f % 2;
  stand(rooms[0], still('hamster', 1, 'sleep', f), 60, 70); rooms[0].draw(props.quilt, 29, 57); rooms[0].draw(props.zzz, odd ? 84 : 82, 17 - f);
  stand(rooms[1], still('dragon', 2, 'read', f >> 1), 58, 82); rooms[1].draw(odd ? props.fly1 : props.fly2, 88, [32, 34, 35, 33][f]);
  stand(rooms[2], still('fox', 2, 'stir', f), 84, 80, [6]); rooms[2].draw(props.pot, 59, 58); rooms[2].draw(props.steam, 62, 43 - f); rooms[2].draw(props.steam, 74, 40 + (f + 2) % 4);
  stand(rooms[3], still('axolotl', 1, 'bath', f), 58, 72); rooms[3].draw(props.tub, 25, 58);
  rooms[3].draw(props.bubble, 16, 44 - f * 2); rooms[3].draw(props.bubble, 92, 36 - f * 2);
  rooms.forEach((r, i) => { const x = RX[i % 2], y = RY[i >> 1]; p.fill(rect(x - 2, y - 2, 124, 94), INK); p.draw(r, x, y); });
  p.fill(rect(9, H - 3, W - 18, 3), WALL.d);
  return p;
}
const shows = [0, 1, 2, 3].map(house), four = new Px(W * 4, H);
shows.forEach((h, i) => four.draw(h, i * W, 0));
save('house', four);

// ---- garden
const cloud = new Px(58, 22); cloud.fill(any(ell(14, 14, 11, 7), ell(28, 10, 12, 9), ell(43, 14, 12, 7), rect(6, 14, 46, 7, 3)), 0xffffff); cloud.fill(both((x, y) => cloud.get(x, y) != null, (x, y) => y > 17), 0xd6efff);
save('cloud', cloud);
const grass = new Px(48, 12); grass.fill((x, y) => y >= 5 - [0, 2, 4, 1, 3, 0, 2, 1][(x * 5) % 8 >> 0] * ((x % 3 === 0) ? 1 : 0.4), 0x4fae5c); grass.fill((x, y) => y >= 8, 0x3f9a50); for (const [x, c] of [[7, 0xffffff], [25, 0xffc93c], [40, 0xff8fb4]]) { grass.set(x, 2, c).set(x - 1, 3, c).set(x + 1, 3, c).set(x, 4, c).set(x, 3, 0xe89a22); }
save('grass', grass);

// ---- the growth of one monster, and all eight as egg and grown-up, on equal canvases
const strip = (list) => { const p = new Px(72 * list.length, 72); list.forEach((q, i) => p.draw(q, i * 72, 0)); return p; };
save('grow', strip([eggs('fox').e0_idle, happy('fox', 0).px, happy('fox', 1).px, happy('fox', 2).px]));
for (const id of speciesIds) save(id, strip([eggs(id).e0_idle, eggs(id).e2_idle, happy(id, 0).px, happy(id, 2).px]));

save('walk', strip(moves(2).walk.steps.map((_, i) => still('cat', 2, 'walk', i).px)));       // eight pictures, two dots each

// ---- the habit loop: habits to pick, arrows around, and what happens at the three stops
const C = { gold: ramp('#ffc93c', '#7a4a08'), coral: ramp('#f58a6b', '#7a2418'), green: ramp('#5cc46a', '#14502c'), blue: ramp('#6ab7ee', '#1c4a78'), white: ramp('#ffffff', '#4a5a7a'), wood: ramp('#c9824a', '#4a2412'), violet: ramp('#8f7ce6', '#33246e'), hair: ramp('#5a3a28', '#24140c'), skin: ramp('#ffd2a8', '#7a4a34') };
const icon = (draw) => { const p = new Px(32, 32); draw(p); return p; }, put = (p, q) => p.draw(q, (32 - q.w) >> 1, (32 - q.h) >> 1);
const habits = [
  (p) => put(p, props.book),
  (p) => { const b = ell(15.5, 15.5, 12.5), five = (x, y, r) => poly(...[0, 1, 2, 3, 4].map((i) => [x + r * Math.sin(i * 1.2566), y - r * Math.cos(i * 1.2566)])); p.part(b, C.white, { shade: 3 }); p.fill(both(b, any(five(15.5, 15.5, 5), five(15.5, 1.5, 5), five(29, 12, 5), five(24, 28, 5), five(7, 28, 5), five(2, 12, 5))), INK); p.fill(both(b, any(stroke([[15.5, 10], [15.5, 5]], 0.5), stroke([[20, 14], [25, 12]], 0.5), stroke([[11, 14], [6, 12]], 0.5), stroke([[18.5, 19], [22, 24]], 0.5), stroke([[12.5, 19], [9, 24]], 0.5))), 0x5a6a86); },
  (p) => { p.part(rect(2, 5, 28, 22, 2), C.green, { shade: 2 }); p.put(['.W.......WWW', 'WW...W.....W', '.W..WWW..WWW', '.W...W...W..', 'WWW......WWW'], { W: 0xffffff }, 6, 9); p.fill(rect(22, 11, 4, 1), 0xffffff).fill(rect(22, 13, 4, 1), 0xffffff); p.fill(rect(7, 19, 18, 1), 0xa8e6b4).fill(rect(7, 22, 12, 1), 0xa8e6b4); },
  (p) => { p.part(any(rect(11, 5, 3, 18), rect(24, 3, 3, 17), poly([11, 5], [27, 2], [27, 8], [11, 11])), C.violet, { shade: 1 }); p.part(ell(9.5, 23, 5, 4), C.violet, { shade: 1 }); p.part(ell(22.5, 20, 5, 4), C.violet, { shade: 1 }); },
  (p) => { p.part(poly([3, 22], [22, 3], [26, 7], [7, 26]), C.blue, { shade: 1 }); p.part(poly([14, 5], [20, 0], [24, 4], [18, 9]), C.white, { shade: 1 }); p.part(any(ell(24, 23, 5), ell(17, 26, 3), ell(28, 17, 2.4)), C.white, { shade: 1 }); p.fill(ell(22.5, 21.5, 1.4), 0xbfe6ff); },
  (p) => { p.draw(props.ball, 3, 2); p.part(rect(18, 5, 9, 9), C.gold, { shade: 1 }); p.part(rect(3, 13, 26, 15, 1), C.wood, { shade: 3 }); p.part(rect(2, 11, 28, 4, 1), C.wood, { shade: 1 }); p.draw(signs.star, 12, 17); },
].map(icon);
const line = new Px(32 * habits.length, 32); habits.forEach((q, i) => line.draw(q, i * 32, 0)); save('habits', line);

// Three thick arrows on a circle, clockwise from the top: cue, routine, reward.
const RING = 160, ring = new Px(RING, RING), mid = (RING - 1) / 2, turn = (deg, r) => [mid + r * Math.sin(deg * Math.PI / 180), mid - r * Math.cos(deg * Math.PI / 180)];
[C.gold, C.coral, C.green].forEach((c, i) => {
  const from = i * 120 + 24, to = i * 120 + 86, tip = i * 120 + 99;
  const band = (x, y) => { const r = Math.hypot(x - mid, y - mid), a = (Math.atan2(x - mid, mid - y) * 180 / Math.PI + 360) % 360; return r > 63 && r < 73 && a >= from && a <= to; };
  ring.part(any(band, poly(turn(to - 1, 56), turn(tip, 68), turn(to - 1, 80))), c, { shade: 2 });
});
save('ring', ring);

const scene = (draw) => { const p = new Px(72, 72); draw(p); return p; };
// The cue is the device on the table: it must not show who is inside an egg, so it shows an egg.
save('cue', scene((p) => { p.part(rect(4, 62, 64, 5, 1), C.wood, { shade: 1 }); p.part(rect(17, 6, 38, 56, 5), C.white, { shade: 4 }); p.fill(rect(21, 11, 30, 34, 2), INK); const r = room('living', 'day'); for (let y = 0; y < 32; y++) for (let x = 0; x < 28; x++) p.set(22 + x, 12 + y, r.get(4 + x, 8 + y)); p.part(any(both(ell(35.5, 33, 7, 10), (x, y) => y < 34), ell(35.5, 33, 7, 8)), ramp('#ffd0b4', '#7a2f1c'), { shade: 1 }); p.fill(both(ell(35.5, 33, 6, 7), (x, y) => y > 33 + Math.abs((x - 29) % 4 - 2)), 0xf57a32); for (const x of [25, 36, 47]) p.part(ell(x, 53, 3.2), x === 47 ? C.gold : C.blue, { shade: 1 }); for (const [x, y] of [[8, 14], [4, 28], [60, 14], [63, 28]]) p.fill(x < 36 ? stroke([[x, y], [x + 4, y + (y < 20 ? 3 : 0)]], 0.9) : stroke([[x, y + (y < 20 ? 3 : 0)], [x + 4, y]], 0.9), 0xe89a22); }));
save('reward', scene((p) => { p.draw(signs.tick48, 12, 14); for (const [q, x, y] of [[signs.star, 4, 8], [signs.star, 58, 6], [signs.star, 60, 48], [signs.star, 6, 52], [props.heart, 30, 2], [props.heart, 56, 26]]) p.draw(q, x, y); }));
// the donation picture: a snack for the monsters
const snack = new Px(150, 74); stand(snack, happy('panda', 2), 34, 72); stand(snack, happy('hamster', 2), 116, 72); snack.draw(props.pot, 56, 46); snack.draw(props.heart, 58, 16); snack.draw(props.heart, 82, 24); snack.draw(props.steam, 66, 34); snack.draw(props.steam, 78, 32); save('snack', snack);
// small things for the promises and the three installation steps
save('calm', scene((p) => { stand(p, still('cat', 1, 'sleep'), 36, 70); p.draw(props.zzz, 54, 12); }));

const plug = new Px(100, 50);
plug.part(rect(44, 6, 48, 32, 2), C.blue, { shade: 2 }); plug.fill(rect(47, 9, 42, 26), 0xe6fbf4); plug.part(rect(38, 38, 60, 6, 1), C.white, { shade: 1 });
plug.fill(rect(54, 18, 28, 10), INK).fill(rect(55, 19, 26, 8), 0xffc93c).fill(rect(55, 25, 26, 2), 0xe89a22).fill(rect(62, 22, 12, 2), INK);
plug.part(rect(4, 8, 22, 36, 3), C.white, { shade: 3 }); plug.fill(rect(7, 12, 16, 18), INK).fill(rect(8, 13, 14, 16), 0xbfe8dd); plug.part(ell(14.5, 22, 3.4, 4.6), ramp('#ffd0b4', '#7a2f1c'), { shade: 1 }); for (const x of [9, 14, 19]) plug.fill(rect(x, 35, 3, 3), 0x6ab7ee);
plug.fill(stroke([[26, 40], [31, 46], [36, 46], [39, 41]], 1), INK); save('plug', plug);
save('tick', signs.tick19); save('present', signs.gift); save('lock', signs.lock);

// icon, and the card that chat apps show for a link (1200 x 630)
save('icon', (() => { const e = eggs('fox').e2_idle.crop(), s = Math.max(e.w, e.h), p = new Px(s, s); return p.draw(e, (s - e.w) >> 1, s - e.h); })(), 4);
const card = new Px(400, 210).fill(() => true, 0x7fd0f0); card.fill((x, y) => y > 186, 0x4fae5c).fill((x, y) => y > 192, 0x3f9a50);
card.draw(cloud, 12, 14).draw(cloud, 330, 30);
stand(card, still('panda', 2, 'wave', 3), 34, 192); stand(card, happy('bunny', 2), 366, 192, [2]);
const small = shows[0]; for (let y = 0; y < 202; y++) for (let x = 0; x < W; x++) { const c = small.get(x, y); if (c != null) card.set(x + 66, y + 8, c); }
save('card', card, 3);
