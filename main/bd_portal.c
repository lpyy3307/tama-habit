// main/bd_portal.c - see bd_portal.h.
#include "bd_portal.h"

#include <string.h>

static int hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    c |= 0x20;
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

int bd_form_field(const char *body, const char *name, char *out, size_t cap) {
    const size_t len = strlen(name);
    const char *p = body;
    if (cap == 0) return -1;
    out[0] = 0;
    while (strncmp(p, name, len) != 0 || p[len] != '=') {
        p = strchr(p, '&');
        if (!p) return -1;
        p++;
    }
    size_t n = 0;
    for (p += len + 1; *p && *p != '&'; p++) {
        int c = (unsigned char)*p;
        if (c == '+') c = ' ';
        else if (c == '%') {
            const int hi = hex(p[1]), lo = hi < 0 ? -1 : hex(p[2]);
            if (lo < 0) c = 0;
            else c = hi * 16 + lo;
            p += c ? 2 : 0;
        }
        if (c == 0 || n + 1 >= cap) {
            out[0] = 0;
            return -1;
        }
        out[n++] = (char)c;
    }
    out[n] = 0;
    return (int)n;
}

bool bd_html_escape(const char *text, char *out, size_t cap) {
    size_t n = 0;
    if (cap == 0) return false;
    for (; *text; text++) {
        const char *as = *text == '&' ? "&amp;" : *text == '<' ? "&lt;" : *text == '>' ? "&gt;"
                       : *text == '"' ? "&quot;" : *text == '\'' ? "&#39;" : NULL;
        const size_t len = as ? strlen(as) : 1;
        if (n + len >= cap) {
            out[0] = 0;
            return false;
        }
        memcpy(out + n, as ? as : text, len);
        n += len;
    }
    out[n] = 0;
    return true;
}

int bd_dns_answer(const uint8_t *q, int len, const uint8_t ip[4], uint8_t *out, int cap) {
    enum { HEADER = 12, TAIL = 16 };
    // One plain question only: not a response, standard query.
    if (len < HEADER + 5 || (q[2] & 0xF8) != 0 || q[4] != 0 || q[5] != 1) return 0;
    int at = HEADER;
    while (at < len && q[at] != 0) {
        if (q[at] > 63) return 0;                             // no compression in a question
        at += q[at] + 1;
    }
    const int end = at + 5;                                   // root label, type, class
    if (end > len || end + TAIL > cap) return 0;
    const bool a = q[at + 1] == 0 && q[at + 2] == 1 && q[at + 3] == 0 && q[at + 4] == 1;
    memcpy(out, q, (size_t)end);
    out[2] = (uint8_t)(0x84 | (q[2] & 1));                    // response, authoritative
    out[3] = 0x80;
    memset(out + 6, 0, 6);
    if (!a) return end;
    out[7] = 1;
    const uint8_t tail[TAIL] = { 0xC0, HEADER, 0, 1, 0, 1, 0, 0, 0, 10, 0, 4, ip[0], ip[1], ip[2], ip[3] };
    memcpy(out + end, tail, TAIL);
    return end + TAIL;
}

void bd_ntp_question(uint8_t p[BD_NTP_SIZE], const uint8_t nonce[8]) {
    memset(p, 0, BD_NTP_SIZE);
    p[0] = 0x23;                                              // version 4, client
    memcpy(p + 40, nonce, 8);
}

int64_t bd_ntp_local_time(const uint8_t *p, int len, const uint8_t nonce[8]) {
    if (len < BD_NTP_SIZE || (p[0] & 7) != 4 || p[0] >> 6 == 3) return -1;     // server, in sync
    if (p[1] == 0 || p[1] > 15 || memcmp(p + 24, nonce, 8) != 0) return -1;
    const uint32_t since1900 = (uint32_t)p[40] << 24 | (uint32_t)p[41] << 16 | (uint32_t)p[42] << 8 | p[43];
    if (since1900 == 0) return -1;                            // the server does not know
    // Seconds since 1900 start over in February 2036; the calendar runs until 2037.
    int64_t utc = (int64_t)since1900 - 2208988800LL;
    if (utc < 0) utc += 1LL << 32;
    const int64_t local = utc + BD_UTC_OFFSET;
    const int32_t day = bd_day_of(local);
    return day >= BD_FIRST_DAY && day <= BD_LAST_DAY ? local : -1;
}
