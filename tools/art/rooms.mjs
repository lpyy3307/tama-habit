// The four rooms of the home screen, 120 x 90, each in the morning, by day and at night.
import { Px, any, both, ell, hex, mix, not, poly, ramp, rect, stroke } from './pixel.mjs';

export const roomIds = ['living', 'kitchen', 'bath', 'bed'], timeIds = ['morning', 'day', 'night'];
export const ROOM = [120, 90];
const FLOOR = 52;                                           // the first row of the floor
const W = 0xffffff;
const wood = ramp('#b9764a', '#4a2416', '#dc9c68', '#925636'), white = ramp('#fbfbff', '#5a6480', '#ffffff', '#cfd6e8'), gold = ramp('#ffc93c', '#7a4a12', '#fff3a6', '#e89a22'),
  coral = ramp('#ff8468', '#6e2430', '#ffb094', '#dc5a4c'), teal = ramp('#3fb8a8', '#124a4a', '#7fe0cc', '#2a8f88'), blue = ramp('#6ab7ee', '#1f4a78', '#a8dcff', '#4690cc'), violet = ramp('#8f7ce6', '#31246a', '#b9acff', '#6c59c2'),
  green = ramp('#5cc46a', '#17502c', '#a0e88c', '#3a9a50'), steel = ramp('#a9b6c8', '#3a4658', '#d3dce8', '#7f8ea4'), pink = ramp('#ffa6c0', '#7a3050', '#ffd0de', '#e87f9f');

const SKY = { morning: ['#ffd9a8', '#ffc0a0', '#ffe9c0'], day: ['#8fd6ff', '#74c4f8', '#c8efff'], night: ['#243a7a', '#1b2a5c', '#30488c'] };
function sky(p, m, x, y, w, h, time) {                      // what is seen through a window
  const c = SKY[time].map(hex);
  p.fill(m, (a, b) => (b > y + h * 0.66 ? c[2] : b < y + h * 0.3 ? c[1] : c[0]));
  const inside = (f) => both(m, f);
  if (time === 'night') { p.fill(inside(not(ell(x + w - 8, y + 7, 4), ell(x + w - 6, y + 6, 3.4))), 0xffe9a0); for (const [a, b] of [[4, 4], [9, 9], [5, 14], [13, 4], [15, 13]]) if (m(x + a, y + b)) p.set(x + a, y + b, 0xfff6d0); } else {
    if (time === 'morning') p.fill(inside(ell(x + 7, y + h * 0.66, 4.5)), 0xfff0a8);
    else p.fill(inside(ell(x + w - 7, y + 6, 3.4)), 0xfff3a6);
    p.fill(inside(any(ell(x + 6, y + 6, 3.4, 1.8), ell(x + 9, y + 5, 2.6, 2.2))), W);
  }
  p.fill(inside(any(ell(x + w * 0.25, y + h + 2, w * 0.4, 6), ell(x + w * 0.8, y + h + 2, w * 0.4, 8))), time === 'night' ? 0x1e4a4a : 0x7fd08a);
}
function windowAt(p, x, y, w, h, time, curtain) {
  p.part(rect(x - 2, y - 2, w + 4, h + 4), white, { shade: 1 });
  sky(p, rect(x, y, w, h), x, y, w, h, time);
  p.fill(rect(x + (w >> 1) - 1, y, 2, h), white.b).fill(rect(x, y + (h >> 1), w, 1), white.b);
  p.part(rect(x - 4, y + h + 2, w + 8, 2), white, { shade: 1 });
  if (!curtain) return;
  for (const [a, s] of [[x - 5, 1], [x + w + 4, -1]]) p.part((q, r) => r >= y - 3 && r < y + h + 1 && (q - a) * s >= 0 && (q - a) * s < 5 - Math.floor((r - y) / 9), curtain, { shade: 1 });
  p.part(rect(x - 7, y - 5, w + 14, 2), wood, { shade: 0 });
}
const wall = (p, f) => p.fill((x, y) => y < FLOOR, f);
const floor = (p, f) => p.fill((x, y) => y >= FLOOR, f);
const planks = (a, b) => (x, y) => { const r = Math.floor((y - FLOOR) / 6); return (y - FLOOR) % 6 === 5 || (x + r * 17) % 40 === 0 ? b : a; };
const skirting = (p, c) => p.fill(rect(0, FLOOR - 4, 120, 4), c.b).fill(rect(0, FLOOR - 4, 120, 1), c.l).fill(rect(0, FLOOR, 120, 1), c.o);
const rug = (p, x, y, rx, ry, r, inner) => { x -= 0.5; y -= 0.5; ry -= 0.4; p.part(ell(x, y, rx, ry), r, { shade: 1 }); p.fill(not(ell(x, y, rx - 3, ry - 2), ell(x, y, rx - 5, ry - 3)), inner); };

const PAINT = {
  living(p, time) {
    wall(p, (x, y) => (x % 12 < 6 ? 0xffe6b8 : 0xffdda4)); skirting(p, ramp('#fff6e0', '#8a5a34'));
    floor(p, planks(0xe0a468, 0xc98a50));
    windowAt(p, 12, 10, 24, 20, time, coral);
    // bookshelf
    p.part(rect(84, 6, 30, 50), wood, { shade: 1 });
    const books = [0xef5350, 0x4aa8ee, 0xffc93c, 0x5cc46a, 0x8f7ce6, 0xff8fb4, 0x3fb8a8, 0xff9a3c];
    for (let s = 0; s < 3; s++) {
      p.fill(rect(87, 9 + s * 16, 24, 13), 0x6a3a24);
      for (let i = 0; i < 8; i++) { const h = 9 + ((i * 7 + s * 5) % 4); if ((i + s * 3) % 7 !== 6) { p.fill(rect(87 + i * 3, 22 + s * 16 - h, 3, h), books[(i + s * 3) % 8]); p.fill(rect(87 + i * 3, 22 + s * 16 - h, 1, h), mix(books[(i + s * 3) % 8], 0x20103a, 0.3)); } }
    }
    // picture and lamp
    p.part(rect(48, 8, 20, 15), gold, { shade: 0, light: false }); p.fill(rect(50, 10, 16, 11), 0xbfe8dd); p.fill(both(ell(58, 22, 7, 6), rect(50, 10, 16, 11)), 0x4ccba6); p.fill(ell(62, 13, 1.6), 0xffc93c);
    // sofa
    p.part(rect(34, 30, 42, 24, 3), coral, { shade: 2 }); p.part(rect(37, 43, 36, 9, 1), coral, { shade: 2 }); p.fill(rect(54, 43, 1, 8), coral.d);
    p.part(rect(30, 38, 8, 18, 2), coral, { shade: 2 }); p.part(rect(72, 38, 8, 18, 2), coral, { shade: 2 });
    p.part(rect(42, 35, 9, 8, 1), gold, { shade: 1 }); p.part(rect(60, 35, 9, 8, 1), teal, { shade: 1 });
    // plant
    p.part(any(ell(10, 41, 4, 7), ell(5, 45, 4, 5), ell(15, 45, 4, 5)), green); p.part(poly([5, 49], [16, 49], [14, 58], [7, 58]), coral, { shade: 1 });
    rug(p, 60, 76, 44, 10, teal, 0xfff1c4);
  },
  kitchen(p, time) {
    wall(p, (x, y) => (x % 10 === 0 || y % 10 === 0 ? 0xbfe8d2 : 0xdcf6e6)); skirting(p, ramp('#ffffff', '#4a7a68'));
    floor(p, (x, y) => ((Math.floor(x / 12) + Math.floor((y - FLOOR) / 8)) % 2 ? 0xffd79a : 0xfff3da));
    windowAt(p, 42, 8, 26, 18, time, null);
    // shelf
    p.part(rect(84, 14, 28, 3), wood, { shade: 0 }); for (const [x, c] of [[86, coral], [94, gold], [102, violet]]) { p.part(rect(x, 6, 6, 8, 1), c, { shade: 1 }); p.fill(rect(x + 1, 9, 4, 2), W); }
    // counter with sink and stove
    p.part(rect(32, 38, 84, 20), teal, { shade: 2 }); p.part(rect(30, 34, 88, 5), white, { shade: 1 });
    for (const x of [36, 51]) { p.fill(rect(x, 42, 12, 13), teal.d); p.fill(rect(x + 1, 43, 10, 11), teal.b); p.fill(rect(x + 9, 47, 1, 3), gold.b); }
    p.part(rect(68, 34, 26, 24), steel, { shade: 2 }); p.fill(rect(71, 43, 20, 11), 0x2f3a4c); p.fill(rect(73, 45, 16, 7), time === 'night' ? 0x46546c : 0xff9a4a); for (const x of [72, 78, 84, 90]) p.fill(rect(x - 1, 38, 2, 2), coral.b);
    p.part(rect(73, 24, 16, 9, 1), coral, { shade: 2 }); p.part(rect(72, 22, 18, 2), steel, { shade: 0 }); p.fill(rect(79, 20, 4, 2), coral.o);
    p.fill(any(stroke([[78, 17], [80, 14], [78, 11]], 0.7), stroke([[84, 18], [86, 15], [84, 12]], 0.7)), W);
    p.part(stroke([[50, 33], [50, 27], [55, 27], [55, 29]], 0.9), steel, { shade: 0 });
    p.part(any(ell(101, 31, 3), ell(108, 31, 3), ell(104.5, 29, 3)), ramp('#ef5350', '#5e1624'), { shade: 1 }); p.part(both(ell(104.5, 31, 8, 5), (x, y) => y > 31), wood, { shade: 1 });
    // fridge
    p.part(rect(4, 6, 24, 52, 2), blue, { shade: 3 }); p.fill(rect(4, 24, 24, 1), blue.o); p.fill(rect(23, 12, 2, 8), W).fill(rect(23, 28, 2, 10), W);
    p.fill(rect(8, 28, 7, 8), W).fill(rect(9, 30, 5, 1), 0xef5350).fill(rect(9, 32, 4, 1), 0x4aa8ee); p.fill(ell(17, 16, 1.5), 0xffc93c); p.fill(ell(11, 14, 1.5), 0xff8fb4);
    rug(p, 60, 77, 36, 8, coral, 0xfff1c4);
  },
  bath(p, time) {
    wall(p, (x, y) => (y > 24 ? (x % 8 === 0 || (y - 24) % 8 === 0 ? 0x9fd4ee : 0xc9ecfb) : y > 21 ? 0x6ab7ee : 0xf2fbff)); skirting(p, ramp('#ffffff', '#4a7a98'));
    floor(p, (x, y) => ((Math.floor((x + (y - FLOOR)) / 8) + Math.floor((x - (y - FLOOR) + 80) / 8)) % 2 ? 0xe2f1fa : 0xcbe3f2));
    // mirror and basin
    p.part(ell(20, 17, 10, 12), gold, { shade: 0, light: false }); p.fill(ell(20, 17, 8, 10), 0xd8f1fb); p.fill(stroke([[15, 20], [22, 11]], 1), W); p.fill(stroke([[19, 22], [25, 14]], 0.6), W);
    p.part(rect(17, 42, 6, 16), white, { shade: 1 }); p.part(poly([7, 35], [33, 35], [28, 44], [12, 44]), white, { shade: 2 }); p.part(rect(6, 33, 28, 3, 1), white, { shade: 1 }); p.part(stroke([[20, 32], [20, 29], [24, 29]], 0.8), steel, { shade: 0 });
    p.part(rect(9, 28, 4, 5), pink, { shade: 0 }); p.fill(rect(10, 24, 1, 4), 0x4aa8ee).fill(rect(12, 25, 1, 3), 0x5cc46a);
    windowAt(p, 42, 7, 14, 12, time, null);
    // towel
    p.part(rect(40, 27, 18, 2), steel, { shade: 0 }); p.part(rect(42, 28, 14, 17), pink, { shade: 1 }); p.fill(rect(42, 39, 14, 2), W);
    // washing machine with the duck on top, and a shelf with towels; the only bath is the one of the game
    p.part(rect(74, 30, 34, 28, 1), white, { shade: 3 }); p.fill(rect(75, 37, 32, 1), white.d);
    p.fill(rect(77, 33, 9, 2), 0x6ab7ee); for (const [x, c] of [[95, teal], [101, coral]]) p.fill(rect(x, 32, 3, 3), c.b);
    p.part(ell(90.5, 47, 9, 8.5), steel, { shade: 2 }); p.fill(ell(90.5, 47, 6.5, 6), time === 'night' ? 0x3c6ea8 : 0x74c4f8);
    p.fill(both(ell(90.5, 47, 6.5, 6), ell(88, 51, 5, 4)), pink.b).fill(both(ell(90.5, 47, 6.5, 6), ell(94, 51, 3.4, 3)), gold.b); p.fill(ell(87.5, 43.5, 1.6, 1.2), W);
    p.part(ell(83, 27, 5, 3.4), gold, { shade: 1 }); p.part(ell(87, 22.5, 3, 2.8), gold, { shade: 1 }); p.fill(rect(90, 23, 2, 1), coral.b); p.set(88, 22, 0x2a1838);
    p.part(rect(97, 22, 4, 8, 1), teal, { shade: 1 }); p.part(rect(102, 24, 4, 6, 1), violet, { shade: 1 });
    p.part(rect(80, 15, 32, 2), wood, { shade: 0 });
    for (const [y, c] of [[12, teal], [9, pink], [6, gold]]) p.part(rect(84, y, 13, 4, 1), c, { shade: 1 });
    p.part(rect(101, 8, 7, 7, 1), blue, { shade: 1 });
    rug(p, 58, 77, 34, 8, pink, W);
  },
  bed(p, time) {
    wall(p, (x, y) => ((x % 20 === 4 && y % 16 === 6) || (x % 20 === 14 && y % 16 === 14) ? 0xfff3c0 : 0xcbbcf2)); skirting(p, ramp('#efe8ff', '#5a4a8a'));
    floor(p, planks(0xc99874, 0xae7c5a));
    windowAt(p, 13, 9, 24, 21, time, violet);
    // shelf with a toy
    p.part(rect(50, 24, 22, 3), wood, { shade: 0 }); p.put(['.OO....OO.', 'OBBOOOOBBO', 'OBBBBBBBBO', '.OBKBBKBO.', '.OBBKKBBO.', '..OPPPPO..', '.OBPPPPBO.', 'OBBPPPPBBO', 'OBBBPPBBBO', '.OOOOOOOO.'], { O: 0x5a3018, B: 0xe0a468, K: 0x2a1c3a, P: 0xffe6c0 }, 51, 14); p.part(rect(63, 14, 3, 10), coral, { shade: 0 }); p.part(rect(66, 12, 3, 12), teal, { shade: 0 });
    // bedside table with a lamp
    p.part(rect(47, 42, 14, 16), wood, { shade: 1 }); p.fill(rect(49, 46, 10, 1), wood.o).fill(rect(53, 48, 2, 2), gold.b); p.part(rect(53, 36, 2, 6), gold, { shade: 0 }); p.part(poly([50, 28], [57, 28], [60, 37], [47, 37]), gold, { shade: 1 });
    // bed
    p.part(rect(108, 20, 7, 40, 2), wood, { shade: 1 }); p.part(rect(66, 34, 5, 26, 1), wood, { shade: 1 });
    p.part(rect(70, 46, 40, 11), white, { shade: 2 }); p.part(ell(101, 39, 9, 6), white, { shade: 2 });
    p.part(any(rect(69, 40, 27, 14, 2), ell(83, 41, 13, 4)), blue, { shade: 2 }); for (const [x, y] of [[74, 43], [83, 48], [90, 42]]) p.put(['.S.', 'SSS', '.S.'], { S: 0xffe27a }, x, y);
    p.fill(rect(70, 57, 40, 1), wood.o);
    rug(p, 58, 77, 40, 9, violet, 0xffe27a);
  },
};

// At night the room is lit by moonlight, lamps and windows keep their own light.
const NIGHT = { living: [[58, 20, 34]], kitchen: [[80, 26, 30]], bath: [[20, 18, 30]], bed: [[54, 33, 32]] };
export function room(id, time) {
  const p = new Px(...ROOM);
  PAINT[id](p, time);
  if (time !== 'night') return time === 'day' ? p : p.map((c) => mix(c, 0xffb27a, 0.1));
  const light = (x, y) => NIGHT[id].reduce((v, [a, b, r]) => Math.max(v, 1 - Math.hypot(x - a, (y - b) * 1.1) / r), 0);
  const bright = new Set([SKY.night.map(hex), 0xffe9a0, 0xfff6d0, 0x1e4a4a].flat());
  return p.map((c, x, y) => {
    if (bright.has(c)) return c;
    const l = light(x, y), step = l > 0.6 ? 0.12 : l > 0.35 ? 0.26 : l > 0.12 ? 0.4 : 0.52;    // rings of light, not a gradient
    return mix(l > 0.35 ? mix(c, 0xffc860, 0.12) : c, 0x141c54, step);
  });
}
export function sheet() {
  const p = new Px(3 * 124, 4 * 94);
  roomIds.forEach((id, j) => timeIds.forEach((t, i) => p.draw(room(id, t), i * 124 + 2, j * 94 + 2)));
  return p;
}
