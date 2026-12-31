/* the key scan's LED lines on mocked registers: how long each button's LED is lit, per level
 * cc -O1 -w -I TREE/firmware/hal -I TREE/firmware/src scan.c && ./a.out */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#define __asm__(...) ((void)0)
#define asm(...) ((void)0)
#include "fm1_input.h"
#define ID(r, c) ((c) == 8 && (r) == 1 ? 12 : FM1_KEYMAP[r][c] == 12 ? -1 : FM1_KEYMAP[r][c])   /* PLAY: the green LED, never the red */
int main(void)
{
    uint32_t lv[4] = {0, 0xFF08, 0xFF04, 0xFF02}, q, i, c, r; int bad = 0;
    mmap((void *)0x10000, 0x50000, 3, MAP_FIXED | MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    for (q = 0; q < 4; q++) {
        uint32_t on[FM1_NCOL][5]; memset(on, 0, sizeof on); memset(fm1_led, 0, sizeof fm1_led);
        for (c = 0; c < FM1_NCOL; c++) for (r = 1; r < 5; r++) if (ID(r, c) >= 0 && ID(r, c) < 14) fm1_led_bg[c] |= 1u << r;
        fm1_led_key(12, 1); fm1_led_bg_ns = lv[q];
        for (i = 0; i < 11u * 800u; i++) {
            fm1_input_tick(); c = fm1__tick_col;
            for (r = 1; r < 5; r++) on[c][r] += FM1_PR(FM1_LED_PORT[r], FM1_OUT) >> FM1_LED_BIT[r] & 1u;
        }
        printf("%04X:", lv[q]);
        for (c = 0; c < FM1_NCOL; c++) for (r = 1; r < 5; r++) { int k = ID(r, c); uint32_t want = k == 12 ? 800 : k >= 0 && k < 14 && lv[q] > 0xFF00 ? 800 / (lv[q] & 255) : 0;
            if (k >= 0 && k < 14) printf(" %u", on[c][r]); if (on[c][r] != want) bad++; }
        printf("\n");
    }
    puts(bad ? "FAILED" : "scan ok"); return bad != 0;
}
