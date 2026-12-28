// Host test: phone form, name look-ups and internet time, with broken and hostile input.
#include "bd_portal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_form(void) {
    char out[33];
    const char *body = "ssid=Caf%C3%A9+%26+%2B1&other=&pass=a%25b%3Dc&xpass=no";
    assert(bd_form_field(body, "ssid", out, sizeof(out)) == 10 && !strcmp(out, "Caf\xC3\xA9 & +1"));
    assert(bd_form_field(body, "pass", out, sizeof(out)) == 5 && !strcmp(out, "a%b=c"));
    assert(bd_form_field(body, "other", out, sizeof(out)) == 0 && out[0] == 0);
    assert(bd_form_field(body, "ss", out, sizeof(out)) == -1);
    assert(bd_form_field("", "ssid", out, sizeof(out)) == -1);
    assert(bd_form_field("ssid=%", "ssid", out, sizeof(out)) == -1);
    assert(bd_form_field("ssid=%4", "ssid", out, sizeof(out)) == -1);
    assert(bd_form_field("ssid=%zz", "ssid", out, sizeof(out)) == -1);
    assert(bd_form_field("ssid=a%00b", "ssid", out, sizeof(out)) == -1);
    assert(bd_form_field("s=12345678901234567890123456789012", "s", out, sizeof(out)) == 32);
    assert(bd_form_field("s=123456789012345678901234567890123", "s", out, sizeof(out)) == -1 && !out[0]);
}

static void test_escape(void) {
    char out[32];
    assert(bd_html_escape("<b a=\"'&", out, sizeof(out)) && !strcmp(out, "&lt;b a=&quot;&#39;&amp;"));
    assert(!bd_html_escape("\"\"\"\"\"\"", out, sizeof(out)) && !out[0]);
}

static void test_dns(void) {
    const uint8_t ip[4] = { 192, 168, 4, 1 };
    uint8_t q[] = { 0xAB, 0xCD, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 7, 'c', 'a', 'p', 't', 'i', 'v', 'e',
                    5, 'a', 'p', 'p', 'l', 'e', 3, 'c', 'o', 'm', 0, 0, 1, 0, 1 }, out[128];
    const int n = (int)sizeof(q);
    assert(bd_dns_answer(q, n, ip, out, sizeof(out)) == n + 16);
    assert(out[0] == 0xAB && out[1] == 0xCD && (out[2] & 0x80) && out[7] == 1 && !memcmp(out + n + 12, ip, 4));
    q[n - 3] = 28;                                            // IPv6: an empty answer
    assert(bd_dns_answer(q, n, ip, out, sizeof(out)) == n && out[7] == 0);
    q[n - 3] = 1;
    assert(bd_dns_answer(q, n, ip, out, n + 15) == 0);
    for (int i = 0; i < n; i++) {                             // cut anywhere, in a buffer that ends there
        uint8_t *cut = malloc((size_t)i + 1);
        memcpy(cut, q, (size_t)i);
        assert(bd_dns_answer(cut, i, ip, out, sizeof(out)) == 0);
        free(cut);
    }
    srand(3);
    for (int i = 0; i < 200000; i++) {                        // noise
        uint8_t noise[64];
        const int len = rand() % 64;
        for (int k = 0; k < len; k++) noise[k] = (uint8_t)rand();
        if (i % 2 && len > 5) { noise[2] = 1; noise[4] = 0; noise[5] = 1; }
        assert(bd_dns_answer(noise, len, ip, out, sizeof(out)) <= len + 16);
    }
    q[2] = 0x81;
    assert(bd_dns_answer(q, n, ip, out, sizeof(out)) == 0);   // never answers an answer
}

static void stamp(uint8_t *p, uint32_t s) {
    for (int i = 0; i < 4; i++) p[40 + i] = (uint8_t)(s >> (24 - 8 * i));
}

static void test_ntp(void) {
    const uint8_t nonce[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    uint8_t q[BD_NTP_SIZE], r[BD_NTP_SIZE] = { 0x24, 2 };
    bd_ntp_question(q, nonce);
    assert(q[0] == 0x23 && !memcmp(q + 40, nonce, 8));
    memcpy(r + 24, nonce, 8);
    // 2026-12-24 17:30:05 UTC is already the 25th at GMT+8
    const int64_t utc = (int64_t)bd_day_from_date(2026, 12, 24) * 86400 + 17 * 3600 + 1805;
    stamp(r, (uint32_t)(utc + 2208988800LL));
    const int64_t local = bd_ntp_local_time(r, sizeof(r), nonce);
    assert(local == utc + 8 * 3600 && bd_day_of(local) == bd_day_from_date(2026, 12, 25) && bd_hour_of(local) == 1);
    const int64_t late = (int64_t)bd_day_from_date(2036, 6, 1) * 86400;                // after the wrap
    stamp(r, (uint32_t)(late + 2208988800LL));
    assert(bd_ntp_local_time(r, sizeof(r), nonce) == late + 8 * 3600);
    stamp(r, (uint32_t)(utc + 2208988800LL));
    assert(bd_ntp_local_time(r, 47, nonce) == -1);
    r[24] ^= 1; assert(bd_ntp_local_time(r, 48, nonce) == -1); r[24] ^= 1;             // someone else's
    r[0] = 0xE4; assert(bd_ntp_local_time(r, 48, nonce) == -1); r[0] = 0x24;           // unsynchronised
    r[0] = 0x23; assert(bd_ntp_local_time(r, 48, nonce) == -1); r[0] = 0x24;
    r[1] = 0; assert(bd_ntp_local_time(r, 48, nonce) == -1); r[1] = 2;                 // "go away"
    stamp(r, 0); assert(bd_ntp_local_time(r, 48, nonce) == -1);
    stamp(r, (uint32_t)(1000000000 + 2208988800LL)); assert(bd_ntp_local_time(r, 48, nonce) == -1);
}

int main(void) {
    test_form();
    test_escape();
    test_dns();
    test_ntp();
    puts("bd_portal: PASS");
    return 0;
}
