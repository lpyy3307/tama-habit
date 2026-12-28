// main/bd_portal.h - the parts of the Wi-Fi clock that read data from outside: the form a phone
// sends, name look-ups on the device's own network, and answers of internet time servers.
// Pure C, no ESP-IDF; tested on the host with hostile input.
#pragma once

#include "bd_core.h"

#include <stddef.h>

// Decodes one field of an application/x-www-form-urlencoded body into `out`, always terminated.
// Returns its length, or -1 when it is missing, malformed, contains NUL or does not fit.
int bd_form_field(const char *body, const char *name, char *out, size_t cap);

// Escapes text for HTML, attributes included. Returns false when it does not fit.
bool bd_html_escape(const char *text, char *out, size_t cap);

// Answers an IPv4 question with `ip` (network order as four bytes) and every other type with
// "nothing here". Returns the reply length, or 0 to stay silent.
int bd_dns_answer(const uint8_t *query, int len, const uint8_t ip[4], uint8_t *out, int cap);

// SNTP. The nonce comes back in the reply, which ties an answer to its question.
#define BD_NTP_SIZE 48
void bd_ntp_question(uint8_t packet[BD_NTP_SIZE], const uint8_t nonce[8]);
// Local seconds (GMT+8), or -1 for anything but a good answer inside the calendar's range.
int64_t bd_ntp_local_time(const uint8_t *packet, int len, const uint8_t nonce[8]);
