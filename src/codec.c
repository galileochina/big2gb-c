/*
 * codec.c - byte-level Big5 <-> GB2312 conversion.
 *
 * Byte-for-byte port of big5gb/codec.py and of the historical convert.c
 * routines read_big2gb()/write_gb2big(). Invalid pairs and out-of-range
 * table indexes pass through unchanged; a trailing single byte is kept.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "convert.h"

#include <string.h>

int codec_is_lead(unsigned char byte, ConvertDirection dir) {
    if (dir == DIR_BIG5_TO_GB) {
        return byte >= 0xA1 && byte <= 0xF9;
    }
    return (byte >= 0xA1 && byte <= 0xA9) || (byte >= 0xB0 && byte <= 0xF7);
}

int codec_convert(const unsigned char *in, size_t len, unsigned char *out,
                  ConvertDirection dir, const ConversionTables *tables) {
    size_t i = 0;
    const unsigned char *table = (dir == DIR_BIG5_TO_GB) ? tables->b2g : tables->g2b;
    const size_t limit = (dir == DIR_BIG5_TO_GB) ? B2G_SIZE : G2B_SIZE;

    while (i < len) {
        unsigned char ch1 = in[i];
        size_t locate;

        if (!codec_is_lead(ch1, dir) || i + 1 >= len) {
            out[i] = ch1;
            i++;
            continue;
        }

        {
            unsigned char ch2 = in[i + 1];
            if (dir == DIR_BIG5_TO_GB) {
                if (ch2 >= 0x40 && ch2 <= 0x7E) {
                    locate = ((size_t)(ch1 - 0xA1) * 157 + (ch2 - 0x40)) * 2;
                } else if (ch2 >= 0xA1 && ch2 <= 0xFE) {
                    locate = ((size_t)(ch1 - 0xA1) * 157 + (ch2 - 0xA1) + 63) * 2;
                } else {
                    out[i] = ch1;
                    out[i + 1] = ch2;
                    i += 2;
                    continue;
                }
            } else {
                if (ch2 < 0xA1 || ch2 > 0xFE) {
                    out[i] = ch1;
                    out[i + 1] = ch2;
                    i += 2;
                    continue;
                }
                if (ch1 <= 0xA9) {
                    locate = ((size_t)(ch1 - 0xA1) * 94 + (ch2 - 0xA1)) * 2;
                } else {
                    locate = ((size_t)(ch1 - 0xB0 + 9) * 94 + (ch2 - 0xA1)) * 2;
                }
            }

            if (locate + 1 < limit) {
                out[i] = table[locate];
                out[i + 1] = table[locate + 1];
            } else {
                out[i] = ch1;
                out[i + 1] = ch2;
            }
        }
        i += 2;
    }
    return 0;
}
