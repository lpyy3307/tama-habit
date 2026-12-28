// node sim/names_test.mjs <app.bin> <out.bin>
// Puts names into the app file; esptool image_info and the device must accept the result.
import assert from 'node:assert';
import fs from 'node:fs';
import { intoApp, look, pack, readFont, SIZE, tidy } from '../site/names.js';

const read = (f) => new Uint8Array(fs.readFileSync(f)), glyph = readFont(read(new URL('../site/fonts/names.bin', import.meta.url)));
assert(tidy(' ＭＯＭＯ  chan ') === 'MOMO chan');
for (const ok of ['Mochiko', 'Zoé', '糯米糍', '龍貓', 'チョコ', 'ぽんちゃん', '小猫 1', 'Biscuits', "D'Art"]) assert(look(ok, glyph).problem === '', ok);
for (const bad of ['123456789', '龍龍龍龍龍龍', 'WWWWWWWW', 'cat🐱']) assert(look(bad, glyph).problem !== '', bad);
assert.throws(() => pack(['cat🐱'], glyph));
const app = read(process.argv[2]), names = ['糯米糍', '', '', '', '', 'Mochiko', '', 'チョコ'], block = pack(names, glyph), out = await intoApp(app, block);
assert(block.length === SIZE && out.length === app.length);
const changed = [...out.keys()].filter((i) => out[i] !== app[i]);
assert(changed.length > 60 && changed.filter((i) => i < app.length - 33).every((i, _, a) => i - a[0] < SIZE));
await assert.rejects(intoApp(app.slice(0, -1), block));
await assert.rejects(intoApp(out.map((b, i) => (i === changed[0] - 10 ? 0 : b)).fill(0, 0, 1), block));
fs.writeFileSync(process.argv[3], out);
console.log('names: PASS');
