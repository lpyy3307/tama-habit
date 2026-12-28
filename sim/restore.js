// sim/restore.js - turns a backup into an install file. No page access: also run by restore_test.mjs.
// The record goes where the app looks for it: NVS partition, namespace "book_monsters", blob
// "record" (see main/main.c). Format: ESP-IDF NVS version 2, one page, the rest left erased.
const Restore = (() => {
  const crcTable = Uint32Array.from({ length: 256 }, (_, n) => { for (let i = 0; i < 8; i++) n = n >>> 1 ^ (n & 1 ? 0xEDB88320 : 0); return n; });
  // ESP-IDF's crc32_le(0xFFFFFFFF, ...): starts from zero, final inversion included.
  const crc = (bytes) => { let c = 0; for (const b of bytes) c = c >>> 8 ^ crcTable[(c ^ b) & 255]; return ~c >>> 0; };

  function nvsImage(record, size) {
    const out = new Uint8Array(size).fill(0xFF), v = new DataView(out.buffer);
    v.setUint32(0, 0xFFFFFFFE, true);                       // page state: active
    v.setUint32(4, 0, true);                                // sequence number
    out[8] = 0xFE;                                          // format version 2
    v.setUint32(28, crc(out.subarray(4, 28)), true);
    let at = 0;                                             // entries of 32 bytes from offset 64
    const entry = (ns, type, span, chunk, key, fill) => {
      const e = 64 + 32 * at;
      out.set([ns, type, span, chunk], e);
      out.fill(0, e + 8, e + 24);
      out.set(new TextEncoder().encode(key), e + 8);
      fill(e + 24);
      const head = new Uint8Array(28);
      head.set(out.subarray(e, e + 4)); head.set(out.subarray(e + 8, e + 32), 4);
      v.setUint32(e + 4, crc(head), true);
      for (let i = 0; i < span; i++, at++) out[32 + (at >> 2)] &= ~(1 << (at & 3) * 2);   // written
      return e + 32;
    };
    entry(0, 0x01, 1, 0xFF, 'book_monsters', (d) => { out[d] = 1; });
    const body = entry(1, 0x42, 1 + Math.ceil(record.length / 32), 0, 'record', (d) => {
      v.setUint16(d, record.length, true); v.setUint32(d + 4, crc(record), true);
    });
    out.set(record, body);
    entry(1, 0x48, 1, 0xFF, 'record', (d) => { v.setUint32(d, record.length, true); out[d + 4] = 1; out[d + 5] = 0; });
    return out;
  }

  // Finds the ticks' place in a partition table: { offset, size } or undefined.
  function nvsPlace(table) {
    const v = new DataView(table.buffer, table.byteOffset, table.length);
    for (let e = 0; e + 32 <= Math.min(table.length, 0xC00) && v.getUint16(e, true) === 0x50AA; e += 32) {
      if (table[e + 2] === 1 && table[e + 3] === 2) return { offset: v.getUint32(e + 4, true), size: v.getUint32(e + 8, true) };
    }
  }

  // Returns a copy of the full install file with the record inside, or throws a readable reason.
  function intoFirmware(firmware, record) {
    const wrong = () => new Error('That is not the Tama Habit install file. Choose FoloToy-AI-Passport-full.bin.');
    if (firmware.length < 0x10000 || firmware[0] !== 0xE9) throw wrong();
    const nvs = nvsPlace(firmware.subarray(0x8000, 0x8C00));
    const name = new TextEncoder().encode('book_monsters\0');
    let found = false;
    for (let i = firmware.indexOf(name[0]); i >= 0 && !found; i = firmware.indexOf(name[0], i + 1)) found = name.every((c, k) => firmware[i + k] === c);
    if (!found || !nvs || nvs.size < 0x3000 || nvs.offset + nvs.size > firmware.length) throw wrong();
    const out = firmware.slice();
    out.set(nvsImage(record, nvs.size), nvs.offset);
    return out;
  }
  return { nvsImage, nvsPlace, intoFirmware };
})();
if (typeof module !== 'undefined') module.exports = Restore;
