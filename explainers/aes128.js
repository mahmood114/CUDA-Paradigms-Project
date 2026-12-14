// AES-128 block encryption (FIPS-197), encrypt direction only.
// Counter mode never needs AES decryption: both sides encrypt the same counters.
window.Aes128 = (function () {
  "use strict";

  var SBOX = new Uint8Array(256);

  function rotl(v, s) {
    return ((v << s) | (v >>> (8 - s))) & 0xff;
  }

  // Multiply by 2 in GF(2^8), the field AES works in.
  function xtime(a) {
    return ((a << 1) ^ (a & 0x80 ? 0x1b : 0)) & 0xff;
  }

  // Builds the S-box from its definition (inverse in GF(2^8), then an affine map)
  // instead of pasting a 256-entry table.
  (function buildSbox() {
    var p = 1, q = 1;
    do {
      p = (p ^ (p << 1) ^ (p & 0x80 ? 0x1b : 0)) & 0xff;
      q = (q ^ (q << 1)) & 0xff;
      q = (q ^ (q << 2)) & 0xff;
      q = (q ^ (q << 4)) & 0xff;
      if (q & 0x80) q ^= 0x09;
      SBOX[p] = (q ^ rotl(q, 1) ^ rotl(q, 2) ^ rotl(q, 3) ^ rotl(q, 4) ^ 0x63) & 0xff;
    } while (p !== 1);
    SBOX[0] = 0x63;
  })();

  // 16-byte key to 11 round keys (176 bytes).
  function expandKey(key) {
    var w = new Uint8Array(176);
    w.set(key);
    var rcon = 1;
    for (var i = 16; i < 176; i += 4) {
      var t0 = w[i - 4], t1 = w[i - 3], t2 = w[i - 2], t3 = w[i - 1];
      if (i % 16 === 0) {
        var first = t0;
        t0 = SBOX[t1] ^ rcon;
        t1 = SBOX[t2];
        t2 = SBOX[t3];
        t3 = SBOX[first];
        rcon = xtime(rcon);
      }
      w[i] = w[i - 16] ^ t0;
      w[i + 1] = w[i - 15] ^ t1;
      w[i + 2] = w[i - 14] ^ t2;
      w[i + 3] = w[i - 13] ^ t3;
    }
    return w;
  }

  function addRoundKey(s, w, round) {
    for (var i = 0; i < 16; i++) s[i] ^= w[16 * round + i];
  }

  // State is column-major, as in FIPS-197: byte r of column c is s[r + 4c].
  function encryptBlock(w, input) {
    var s = new Uint8Array(input);
    var t = new Uint8Array(16);
    addRoundKey(s, w, 0);
    for (var round = 1; round <= 10; round++) {
      for (var i = 0; i < 16; i++) s[i] = SBOX[s[i]];
      for (var c = 0; c < 4; c++) {
        for (var r = 0; r < 4; r++) t[r + 4 * c] = s[r + 4 * ((c + r) % 4)];
      }
      if (round < 10) {
        for (c = 0; c < 4; c++) {
          var a0 = t[4 * c], a1 = t[4 * c + 1], a2 = t[4 * c + 2], a3 = t[4 * c + 3];
          s[4 * c] = xtime(a0) ^ xtime(a1) ^ a1 ^ a2 ^ a3;
          s[4 * c + 1] = a0 ^ xtime(a1) ^ xtime(a2) ^ a2 ^ a3;
          s[4 * c + 2] = a0 ^ a1 ^ xtime(a2) ^ xtime(a3) ^ a3;
          s[4 * c + 3] = xtime(a0) ^ a0 ^ a1 ^ a2 ^ xtime(a3);
        }
      } else {
        s.set(t);
      }
      addRoundKey(s, w, round);
    }
    return s;
  }

  return { expandKey: expandKey, encryptBlock: encryptBlock };
})();
