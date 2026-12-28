// main/bd_backup.h - the reading record as one line of text, small enough for a QR code.
// Pure C; the device writes it, the simulator page reads it back.
//
// "BOOKMONSTERS2." + base64url of (integers little-endian):
//   0 u8 save version   1 u8 sound + 2 * habit   2 u8 best level   3 u8 eggs picked
//   4 u8[8] species    12 u8[8] names
//  20 u32 last seen, local seconds
//  24 u16 first byte of the calendar bitmap that is not zero   26 u16 bytes that follow
//  28 u8[3] presents and outfit
//  31 bitmap bytes, then u32 CRC-32 of everything before it
// Codes of the first app version start with "BOOKMONSTERS1." and have no bytes 28..30.
#pragma once

#include "bd_core.h"
#include <stddef.h>

// The first name of the app. It stays, so that old backup photos keep working.
#define BD_BACKUP_PREFIX    "BOOKMONSTERS"
#define BD_BACKUP_HEAD      31
#define BD_BACKUP_MAX_BYTES (BD_BACKUP_HEAD + BD_DAY_COUNT / 8 + 4)
#define BD_BACKUP_MAX_TEXT  (sizeof(BD_BACKUP_PREFIX) + 2 + (BD_BACKUP_MAX_BYTES * 4 + 2) / 3)

// Writes the text and its terminating zero; returns its length.
int  bd_backup_encode(const bd_save_t *save, char out[BD_BACKUP_MAX_TEXT]);
// Finds the code anywhere in the text and ignores line breaks and spaces inside it.
// Returns false and leaves *save alone unless the whole record checks out.
bool bd_backup_decode(const char *text, bd_save_t *save);
