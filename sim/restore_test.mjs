// node sim/restore_test.mjs <record.bin> <expected-nvs.bin> <firmware.bin> <out.bin>
// expected-nvs.bin comes from ESP-IDF's nvs_partition_gen.py (namespace book_monsters, blob record).
import assert from 'node:assert';
import fs from 'node:fs';
import { createRequire } from 'node:module';

const Restore = createRequire(import.meta.url)('./restore.js');
const [record, expected, firmware] = process.argv.slice(2, 5).map((f) => new Uint8Array(fs.readFileSync(f)));
const same = (a, b) => Buffer.compare(Buffer.from(a), Buffer.from(b)) === 0;
assert(same(Restore.nvsImage(record, expected.length), expected), 'NVS image differs from the ESP-IDF generator');
const out = Restore.intoFirmware(firmware, record);
assert(out.length === firmware.length && same(out.subarray(0x9000, 0x9000 + expected.length), expected));
assert(same(out.subarray(0, 0x9000), firmware.subarray(0, 0x9000)) && same(out.subarray(0xF000), firmware.subarray(0xF000)));
assert.throws(() => Restore.intoFirmware(firmware.subarray(0, 0x9000), record), /not the Tama Habit/);
assert.throws(() => Restore.intoFirmware(new Uint8Array(firmware.length), record), /not the Tama Habit/);
fs.writeFileSync(process.argv[5], out);
console.log('restore: PASS');
