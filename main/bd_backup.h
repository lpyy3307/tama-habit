// main/bd_backup.h - the reading record as one line of text, small enough for a QR code.
// Pure C; the device writes it, the simulator page reads it back.
//
// "BOOKMONSTERS2." + base64url of (integers little-endian):
//   0 u8 save version   1 u8 sound + 2 * habit + 32 * lang   2 u8 best level   3 u8 eggs picked
//   4 u8[8] species    12 u8[8] names
//  20 u32 last seen, local seconds
//  24 u16 first byte of the calendar bitmap that is not zero   26 u16 bytes that follow
//  28 u8[3] presents and outfit
//  31 bitmap bytes, then u32 CRC-32 of everything before it
// Codes of the first app version start with "BOOKMONSTERS1." and have no bytes 28..30.
// With names typed on the website it is "BOOKMONSTERS3.": byte 31 says how many bytes follow the
// bitmap, for each name one byte species << 5 | length and its UTF-8 text.
#pragma once

#include "bd_own.h"
#include <stddef.h>

// The first name of the app. It stays, so that old backup photos keep working.
#define BD_BACKUP_PREFIX    "BOOKMONSTERS"
#define BD_BACKUP_HEAD      31
#define BD_BACKUP_NAMES     (BD_MONSTERS * (1 + BD_OWN_BYTES))
#define BD_BACKUP_MAX_BYTES (BD_BACKUP_HEAD + 1 + BD_DAY_COUNT / 8 + BD_BACKUP_NAMES + 4)
#define BD_BACKUP_MAX_TEXT  (sizeof(BD_BACKUP_PREFIX) + 2 + (BD_BACKUP_MAX_BYTES * 4 + 2) / 3)

// Writes the text and its terminating zero; returns its length.
int  bd_backup_encode(const bd_save_t *save, const bd_own_t *own, char out[BD_BACKUP_MAX_TEXT]);
// Finds the code anywhere in the text and ignores line breaks and spaces inside it.
// Returns false and leaves *save alone unless the whole record checks out. The typed names come
// without their dots.
bool bd_backup_decode(const char *text, bd_save_t *save, bd_own_t *own);
