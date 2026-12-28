/*******************************************************************************
 * Size: 20 px
 * Bpp: 1
 * Opts: Jersey 20 (SIL OFL), 0x20-0x7E, 1 bpp (tools/art/gen_assets.mjs)
 ******************************************************************************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl.h"
#endif

#ifndef BD_FONT_BIG
#define BD_FONT_BIG 1
#endif

#if BD_FONT_BIG

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0020 " " */
    0x0,

    /* U+0021 "!" */
    0xff, 0xfa, 0x8f,

    /* U+0022 "\"" */
    0xde, 0xe5, 0x20,

    /* U+0023 "#" */
    0x18, 0xc3, 0x18, 0x67, 0x3f, 0xf7, 0xfe, 0x63,
    0x1c, 0xc7, 0xfe, 0xff, 0xcc, 0xc3, 0x98, 0x73,
    0x0,

    /* U+0024 "$" */
    0x10, 0x7c, 0xfe, 0xd7, 0x93, 0xd0, 0xfe, 0x7f,
    0x17, 0x93, 0xd7, 0xfe, 0x7c, 0x10,

    /* U+0025 "%" */
    0x61, 0x1e, 0x22, 0x68, 0x6d, 0xf, 0x60, 0xc8,
    0x2, 0x60, 0x5e, 0x13, 0xc2, 0xcc, 0x4f, 0x10,
    0xc0,

    /* U+0026 "&" */
    0x7e, 0x1f, 0x8e, 0x61, 0xf8, 0x7c, 0xe, 0x7,
    0xdb, 0xbe, 0xc7, 0x3b, 0xcf, 0xfd, 0xe7,

    /* U+0027 "'" */
    0xfa,

    /* U+0028 "(" */
    0x7f, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcf, 0x70,

    /* U+0029 ")" */
    0xce, 0x77, 0x77, 0x77, 0x77, 0x77, 0x7e, 0xc0,

    /* U+002A "*" */
    0xad, 0x5c, 0xed, 0x80,

    /* U+002B "+" */
    0x10, 0x20, 0x47, 0xff, 0xe2, 0x4, 0x8,

    /* U+002C "," */
    0xfa,

    /* U+002D "-" */
    0xff, 0xfc,

    /* U+002E "." */
    0xf0,

    /* U+002F "/" */
    0x18, 0xc6, 0x33, 0x19, 0xcc, 0x67, 0x39, 0x8c,
    0x0,

    /* U+0030 "0" */
    0x79, 0xfb, 0xbe, 0x7c, 0xf9, 0xf3, 0xe7, 0xcf,
    0xdf, 0xf7, 0xe0,

    /* U+0031 "1" */
    0xff, 0x77, 0x77, 0x77, 0x77, 0x77,

    /* U+0032 "2" */
    0x79, 0xff, 0xbe, 0x30, 0xe3, 0x8e, 0x38, 0xe1,
    0xc3, 0xff, 0xf0,

    /* U+0033 "3" */
    0x79, 0xff, 0xbe, 0x30, 0xe7, 0xc3, 0x83, 0xc7,
    0xdf, 0xfb, 0xc0,

    /* U+0034 "4" */
    0xe, 0x3c, 0xfb, 0xfe, 0xf9, 0xf3, 0xff, 0xfe,
    0x1c, 0x38, 0x70,

    /* U+0035 "5" */
    0xff, 0xff, 0x6, 0xf, 0x9f, 0xc3, 0x83, 0xc7,
    0xdf, 0xff, 0xf0,

    /* U+0036 "6" */
    0x79, 0xff, 0xbe, 0x3f, 0x9f, 0xfb, 0xe3, 0xc7,
    0xdf, 0xff, 0xf0,

    /* U+0037 "7" */
    0xff, 0xfc, 0x38, 0x70, 0xe3, 0x87, 0xc, 0x38,
    0x60, 0xc1, 0x80,

    /* U+0038 "8" */
    0x79, 0xff, 0xbe, 0x3e, 0xff, 0xfb, 0xe3, 0xc7,
    0xdf, 0xfb, 0xc0,

    /* U+0039 "9" */
    0x79, 0xff, 0xbe, 0x3c, 0x7d, 0xff, 0xff, 0xc7,
    0xdf, 0xff, 0xf0,

    /* U+003A ":" */
    0xf0, 0x3, 0xc0,

    /* U+003B ";" */
    0xf0, 0x3, 0xf8,

    /* U+003C "<" */
    0x6, 0x1c, 0xe7, 0x8e, 0xf, 0x7, 0x83,

    /* U+003D "=" */
    0xff, 0xfc, 0x0, 0xf, 0xff, 0xc0,

    /* U+003E ">" */
    0x81, 0x81, 0xc1, 0xf1, 0xef, 0x38, 0x40,

    /* U+003F "?" */
    0x79, 0xfb, 0x3e, 0x70, 0xe3, 0xe, 0x18, 0x0,
    0x0, 0xc1, 0x80,

    /* U+0040 "@" */
    0x1f, 0x87, 0xfc, 0xe0, 0x68, 0xf3, 0x8f, 0xb9,
    0x9b, 0x91, 0xb9, 0x1b, 0x99, 0xb9, 0xff, 0x8e,
    0xee, 0x0, 0x7f, 0xc1, 0xfc,

    /* U+0041 "A" */
    0x38, 0xf3, 0xff, 0x7c, 0x78, 0xf1, 0xff, 0xff,
    0x8f, 0x1e, 0x30,

    /* U+0042 "B" */
    0xf9, 0xff, 0x3e, 0x3c, 0xff, 0xff, 0xe7, 0xc7,
    0x9f, 0xff, 0xc0,

    /* U+0043 "C" */
    0x79, 0xff, 0xbe, 0x3c, 0x18, 0x30, 0x60, 0xc7,
    0xdf, 0xff, 0xf0,

    /* U+0044 "D" */
    0xf9, 0xff, 0x3e, 0x3c, 0x78, 0xf1, 0xe3, 0xc7,
    0x9f, 0xff, 0xf0,

    /* U+0045 "E" */
    0xff, 0xff, 0x6, 0xc, 0x1f, 0x3e, 0x60, 0xc1,
    0x83, 0xff, 0xf0,

    /* U+0046 "F" */
    0xff, 0xff, 0x6, 0xc, 0x1f, 0x3e, 0x60, 0xc1,
    0x83, 0x6, 0x0,

    /* U+0047 "G" */
    0x79, 0xff, 0xbe, 0x3c, 0x18, 0x37, 0xef, 0xc7,
    0xdf, 0xff, 0xf0,

    /* U+0048 "H" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x7f, 0xff, 0xe3, 0xc7,
    0x8f, 0x1e, 0x30,

    /* U+0049 "I" */
    0xff, 0xff, 0xff,

    /* U+004A "J" */
    0xe, 0x1c, 0x38, 0x70, 0xe1, 0xc3, 0x87, 0xcf,
    0xdf, 0xf3, 0xc0,

    /* U+004B "K" */
    0xcf, 0x9f, 0x3e, 0x7d, 0xff, 0xbe, 0x6e, 0xcf,
    0x9f, 0x3e, 0x70,

    /* U+004C "L" */
    0xc6, 0x31, 0x8c, 0x63, 0x18, 0xc6, 0x3f, 0xf0,

    /* U+004D "M" */
    0xe0, 0xfc, 0x3f, 0xcf, 0xff, 0xfd, 0xff, 0xbd,
    0xf3, 0x3e, 0x7, 0xc0, 0xf8, 0x1f, 0x3, 0xe0,
    0x70,

    /* U+004E "N" */
    0xe3, 0xe3, 0xe3, 0xf3, 0xf3, 0xdb, 0xdb, 0xdf,
    0xcf, 0xcf, 0xc7, 0xc7,

    /* U+004F "O" */
    0x79, 0xff, 0xbe, 0x3c, 0x78, 0xf1, 0xe3, 0xc7,
    0xdf, 0xff, 0xf0,

    /* U+0050 "P" */
    0xf9, 0xff, 0x3e, 0x3c, 0x79, 0xff, 0xff, 0xc1,
    0x83, 0x6, 0x0,

    /* U+0051 "Q" */
    0x79, 0xff, 0xbe, 0x3c, 0x78, 0xf1, 0xe3, 0xc7,
    0xdf, 0xff, 0xc0, 0xe1, 0xc0,

    /* U+0052 "R" */
    0xff, 0xff, 0x3e, 0x3c, 0x79, 0xff, 0xff, 0xcf,
    0x8f, 0x1e, 0x30,

    /* U+0053 "S" */
    0x7c, 0xfe, 0xe7, 0xc7, 0xe0, 0xfe, 0x7f, 0x7,
    0xc7, 0xe7, 0xfe, 0x7c,

    /* U+0054 "T" */
    0xff, 0xfc, 0xc1, 0x83, 0x6, 0xc, 0x18, 0x30,
    0x60, 0xc1, 0x80,

    /* U+0055 "U" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x78, 0xf1, 0xe3, 0xc7,
    0xdf, 0xfb, 0xc0,

    /* U+0056 "V" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x78, 0xf1, 0xe3, 0xef,
    0xfd, 0xe1, 0xc0,

    /* U+0057 "W" */
    0xcc, 0xf3, 0x3c, 0xcf, 0x33, 0xcc, 0xf3, 0x3c,
    0xcf, 0x33, 0xff, 0xff, 0xf7, 0x78, 0x84,

    /* U+0058 "X" */
    0xc7, 0x8f, 0xbf, 0x7f, 0xef, 0x1e, 0x7f, 0xef,
    0x8f, 0x1e, 0x30,

    /* U+0059 "Y" */
    0xc7, 0xc7, 0xc7, 0xc7, 0xc7, 0xef, 0xfe, 0x7c,
    0x38, 0x18, 0x18, 0x18,

    /* U+005A "Z" */
    0xff, 0xff, 0x7, 0x7, 0xe, 0x18, 0x38, 0x70,
    0xe0, 0xe0, 0xff, 0xff,

    /* U+005B "[" */
    0xff, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xff,

    /* U+005C "\\" */
    0xc6, 0x39, 0xc6, 0x31, 0xc6, 0x30, 0xc6, 0x31,
    0x80,

    /* U+005D "]" */
    0xff, 0x33, 0x33, 0x33, 0x33, 0x33, 0xff,

    /* U+005E "^" */
    0x18, 0x7c, 0x7e, 0xef, 0xe7,

    /* U+005F "_" */
    0xff, 0xfc,

    /* U+0060 "`" */
    0x9d, 0x80,

    /* U+0061 "a" */
    0xff, 0xff, 0x18, 0x37, 0xff, 0xf1, 0xff, 0xfe,

    /* U+0062 "b" */
    0xc1, 0x83, 0x6, 0xcf, 0xfd, 0xf1, 0xe3, 0xc7,
    0x8f, 0xff, 0xf0,

    /* U+0063 "c" */
    0x79, 0xff, 0x1e, 0xc, 0x18, 0x31, 0xff, 0xfe,

    /* U+0064 "d" */
    0x6, 0xc, 0x1f, 0xff, 0xf8, 0xf1, 0xe3, 0xc7,
    0xdf, 0xfb, 0xb0,

    /* U+0065 "e" */
    0x79, 0xff, 0x1f, 0xff, 0xf8, 0x31, 0xff, 0xfe,

    /* U+0066 "f" */
    0x1b, 0xd9, 0xff, 0xb1, 0x8c, 0x63, 0x18, 0xc0,

    /* U+0067 "g" */
    0x7f, 0xff, 0x1e, 0x3c, 0x78, 0xfb, 0xff, 0x77,
    0x8f, 0xfb, 0xc0,

    /* U+0068 "h" */
    0xc1, 0x83, 0x7, 0xff, 0xf8, 0xf1, 0xe3, 0xc7,
    0x8f, 0x1e, 0x30,

    /* U+0069 "i" */
    0xf0, 0xff, 0xff,

    /* U+006A "j" */
    0x77, 0x0, 0x77, 0x77, 0x77, 0x77, 0x7e, 0xc0,

    /* U+006B "k" */
    0xc3, 0xc, 0x33, 0xcf, 0x7f, 0xbc, 0xdb, 0x7c,
    0xf3,

    /* U+006C "l" */
    0xff, 0xff, 0xff,

    /* U+006D "m" */
    0xff, 0xff, 0xfc, 0xcf, 0x33, 0xcc, 0xf3, 0x3c,
    0xcf, 0x33, 0xcc, 0xc0,

    /* U+006E "n" */
    0xff, 0xff, 0x1e, 0x3c, 0x78, 0xf1, 0xe3, 0xc6,

    /* U+006F "o" */
    0x79, 0xff, 0x1e, 0x3c, 0x78, 0xf1, 0xff, 0xfe,

    /* U+0070 "p" */
    0xd9, 0xff, 0xbe, 0x3c, 0x78, 0xf1, 0xff, 0xff,
    0x83, 0x6, 0x0,

    /* U+0071 "q" */
    0x7f, 0xff, 0x1e, 0x3c, 0x78, 0xf1, 0xff, 0xfe,
    0xc, 0x18, 0x30,

    /* U+0072 "r" */
    0xfb, 0xfc, 0xb0, 0xc3, 0xc, 0x30, 0xc0,

    /* U+0073 "s" */
    0x79, 0xff, 0x1f, 0xcf, 0xe1, 0xf1, 0xff, 0x78,

    /* U+0074 "t" */
    0x21, 0x19, 0xff, 0xb1, 0x8c, 0x63, 0x1e, 0xf0,

    /* U+0075 "u" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x78, 0xfb, 0xff, 0x76,

    /* U+0076 "v" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x7d, 0xfb, 0xbc, 0x10,

    /* U+0077 "w" */
    0xcc, 0xf3, 0x3c, 0xcf, 0x33, 0xcc, 0xf3, 0x3f,
    0xfd, 0xde, 0x21, 0x0,

    /* U+0078 "x" */
    0xc7, 0x8f, 0xbb, 0xe3, 0x8f, 0xbb, 0xe3, 0xc6,

    /* U+0079 "y" */
    0xc7, 0x8f, 0x1e, 0x3c, 0x78, 0xfb, 0xbc, 0x70,
    0xe3, 0x84, 0x0,

    /* U+007A "z" */
    0xff, 0xfc, 0x30, 0xc3, 0xc, 0x38, 0x7f, 0xfe,

    /* U+007B "{" */
    0x76, 0xee, 0xee, 0xc8, 0x6e, 0xee, 0xe7,

    /* U+007C "|" */
    0xff, 0xff, 0xff, 0xff, 0xff, 0xc0,

    /* U+007D "}" */
    0xc6, 0x66, 0x66, 0x63, 0x66, 0x66, 0x66, 0xc0,

    /* U+007E "~" */
    0x30, 0x7d, 0xbf, 0xed, 0xe0, 0x60
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 66, .box_w = 1, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1, .adv_w = 66, .box_w = 2, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 4, .adv_w = 113, .box_w = 5, .box_h = 4, .ofs_x = 1, .ofs_y = 8},
    {.bitmap_index = 7, .adv_w = 207, .box_w = 11, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 24, .adv_w = 160, .box_w = 8, .box_h = 14, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 38, .adv_w = 207, .box_w = 11, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 55, .adv_w = 198, .box_w = 10, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 70, .adv_w = 66, .box_w = 2, .box_h = 4, .ofs_x = 1, .ofs_y = 8},
    {.bitmap_index = 71, .adv_w = 94, .box_w = 4, .box_h = 15, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 79, .adv_w = 94, .box_w = 4, .box_h = 15, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 87, .adv_w = 122, .box_w = 5, .box_h = 5, .ofs_x = 1, .ofs_y = 7},
    {.bitmap_index = 91, .adv_w = 151, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 2},
    {.bitmap_index = 98, .adv_w = 66, .box_w = 2, .box_h = 4, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 99, .adv_w = 141, .box_w = 7, .box_h = 2, .ofs_x = 1, .ofs_y = 5},
    {.bitmap_index = 101, .adv_w = 66, .box_w = 2, .box_h = 2, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 102, .adv_w = 122, .box_w = 5, .box_h = 13, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 111, .adv_w = 141, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 122, .adv_w = 94, .box_w = 4, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 128, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 139, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 150, .adv_w = 141, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 161, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 172, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 183, .adv_w = 141, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 194, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 205, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 216, .adv_w = 66, .box_w = 2, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 219, .adv_w = 66, .box_w = 2, .box_h = 11, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 222, .adv_w = 141, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 2},
    {.bitmap_index = 229, .adv_w = 151, .box_w = 7, .box_h = 6, .ofs_x = 1, .ofs_y = 3},
    {.bitmap_index = 235, .adv_w = 141, .box_w = 7, .box_h = 8, .ofs_x = 1, .ofs_y = 2},
    {.bitmap_index = 242, .adv_w = 141, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 253, .adv_w = 226, .box_w = 12, .box_h = 14, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 274, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 285, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 296, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 307, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 318, .adv_w = 141, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 329, .adv_w = 132, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 340, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 351, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 362, .adv_w = 66, .box_w = 2, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 365, .adv_w = 141, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 376, .adv_w = 141, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 387, .adv_w = 122, .box_w = 5, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 395, .adv_w = 207, .box_w = 11, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 412, .adv_w = 169, .box_w = 8, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 424, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 435, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 446, .adv_w = 151, .box_w = 7, .box_h = 14, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 459, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 470, .adv_w = 160, .box_w = 8, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 482, .adv_w = 141, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 493, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 504, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 515, .adv_w = 198, .box_w = 10, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 530, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 541, .adv_w = 160, .box_w = 8, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 553, .adv_w = 160, .box_w = 8, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 565, .adv_w = 104, .box_w = 4, .box_h = 14, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 572, .adv_w = 122, .box_w = 5, .box_h = 13, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 581, .adv_w = 104, .box_w = 4, .box_h = 14, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 588, .adv_w = 160, .box_w = 8, .box_h = 5, .ofs_x = 1, .ofs_y = 7},
    {.bitmap_index = 593, .adv_w = 151, .box_w = 7, .box_h = 2, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 595, .adv_w = 75, .box_w = 3, .box_h = 3, .ofs_x = 1, .ofs_y = 10},
    {.bitmap_index = 597, .adv_w = 151, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 605, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 616, .adv_w = 141, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 624, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 635, .adv_w = 141, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 643, .adv_w = 104, .box_w = 5, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 651, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 662, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 673, .adv_w = 66, .box_w = 2, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 676, .adv_w = 75, .box_w = 4, .box_h = 15, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 684, .adv_w = 132, .box_w = 6, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 693, .adv_w = 66, .box_w = 2, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 696, .adv_w = 198, .box_w = 10, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 708, .adv_w = 151, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 716, .adv_w = 151, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 724, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 735, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 746, .adv_w = 113, .box_w = 6, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 753, .adv_w = 151, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 761, .adv_w = 113, .box_w = 5, .box_h = 12, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 769, .adv_w = 151, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 777, .adv_w = 151, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 785, .adv_w = 198, .box_w = 10, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 797, .adv_w = 151, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 805, .adv_w = 151, .box_w = 7, .box_h = 12, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 816, .adv_w = 141, .box_w = 7, .box_h = 9, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 824, .adv_w = 94, .box_w = 4, .box_h = 14, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 831, .adv_w = 113, .box_w = 3, .box_h = 14, .ofs_x = 2, .ofs_y = -2},
    {.bitmap_index = 837, .adv_w = 94, .box_w = 4, .box_h = 15, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 845, .adv_w = 179, .box_w = 9, .box_h = 5, .ofs_x = 1, .ofs_y = 3}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/



/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 32, .range_length = 95, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 1,
    .bpp = 1,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
};



/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t bd_font_big = {
#else
lv_font_t bd_font_big = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 16,          /*The maximum line height required by the font*/
    .base_line = 3,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -2,
    .underline_thickness = 1,
#endif
    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
};



#endif /*#if BD_FONT_BIG*/

