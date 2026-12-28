// The text inside a Hong Kong FPS QR code (EMV merchant QR, HKD, the giver types the amount).
(function (root) {
  const field = (id, value) => id + String(value.length).padStart(2, '0') + value;
  const crc = (text) => {
    let c = 0xffff;
    for (const ch of text) { c ^= ch.charCodeAt(0) << 8; for (let i = 0; i < 8; i++) c = (c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1) & 0xffff; }
    return c.toString(16).toUpperCase().padStart(4, '0');
  };
  const payload = (id) => {
    if (!/^\d{7,9}$/.test(id)) throw new Error('An FPS ID has 7 to 9 digits');
    const text = field('00', '01') + field('01', '11') + field('26', field('00', 'hk.com.hkicl') + field('02', id)) +
      field('52', '0000') + field('53', '344') + field('58', 'HK') + field('59', 'NA') + field('60', 'HK') + '6304';
    return text + crc(text);
  };
  if (typeof module === 'object') module.exports = { payload, crc }; else root.FPS = { payload };
})(this);
