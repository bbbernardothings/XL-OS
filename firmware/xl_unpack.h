/* SPDX-License-Identifier: GPL-3.0-only */
/* The pictures out of flash (xl_pack.py, which has the format): xl_unpack(dst, src, w, h). Each pixel is guessed from the
 * ten known ones around it; a binary range decoder, as LZMA's, says where the guess was wrong. w <= 240. It writes
 * w * h bits, and reads what the packer wrote, no more. */
#pragma once
UI_SMALL static void xl_unpack(uint8_t *dst, const uint8_t *src, uint32_t w, uint32_t h)
{
    static uint16_t p[1024];                         /* (static: the stack is small; the main loop only) */
    static uint8_t seen[1024], rows[3][242];
    uint8_t *a = rows[0], *b = rows[1], *row = rows[2], *t;
    uint32_t x, y, code = 0, range = 0xFFFFFFFFu, i = 0;
    for (x = 0; x < 1024u; x++)
        p[x] = 2048, seen[x] = 0;
    memset(rows, 0, sizeof rows);
    memset(dst, 0, (w * h + 7u) >> 3);
    for (x = 0; x < 4u; x++)
        code = code << 8 | *src++;
    for (y = 0; y < h; y++) {
        uint32_t l = 0, r1 = (uint32_t)a[0] << 1 | a[1], r2 = b[0];
        for (x = 0; x < w; x++, i++) {
            uint32_t c, q, cut, n;
            r1 = (r1 << 1 | a[x + 2u]) & 31u;
            r2 = (r2 << 1 | b[x + 1u]) & 7u;
            c = r2 << 7 | r1 << 2 | l;
            q = p[c];
            cut = (range >> 12) * q;
            n = seen[c] < 5u ? ++seen[c] : 5u;
            l = l << 1 & 3u;
            row[x] = 0;
            if (code < cut) {
                range = cut;
                q += (4096u - q) >> n;
                l |= 1u;
                row[x] = 1;
                dst[i >> 3] |= (uint8_t)(1u << (i & 7u));
            } else {
                code -= cut;
                range -= cut;
                q -= q >> n;
            }
            p[c] = (uint16_t)(q < 32u ? 32u : q > 4064u ? 4064u : q);
            while (range < 1u << 24) {
                code = code << 8 | *src++;
                range <<= 8;
            }
        }
        t = b, b = a, a = row, row = t;
    }
}
