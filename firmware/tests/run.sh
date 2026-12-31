#!/usr/bin/env bash
# The bug hunt of 2026-12-23: the whole firmware (real storage, projects, studio) on the computer, under AddressSanitizer and UBSan.
#   bash run.sh XL_TREE WORK_DIR          (XL_TREE: from add_xlos.py; needs gcc; WORK_DIR is made afresh: give a new folder)
# cases.h: the bugs found then, one case each, and fuzz(): random keys, buttons, knobs, MIDI and studio, then "is all silent".
set -euo pipefail
t=$(realpath "$1"); here=$(cd "$(dirname "$0")" && pwd); [ ! -e "$2" ] || { echo "$2 exists: give a new folder"; exit 1; }
mkdir -p "$2/gen"; o=$(realpath "$2"); cp -r "$t" "$o/t"; cp "$here/fz.c" "$here/cases.h" "$o/t/tests/"; cd "$o/t"
python3 - <<'P'
import re
p='tests/editor_host.c'; s=open(p).read()
s=s.replace('#include "../firmware/src/ui_input.c"\n','#include "../firmware/src/ui_input.c"\n#include "../firmware/src/xl_ui.c"\n')
s=s.replace('*took = 0;\n    if ((off & 0xFFFu)','*took = 0; xl_erase_hook();\n    if ((off & 0xFFFu)')
s=s.replace('static uint32_t fl_erases','#include "fm1_flash_id.h"\nstatic void xl_erase_hook(void);\nstatic uint32_t fl_erases')
s=s.replace('static uint32_t edges_btn, notes_seen;','static uint32_t edges_btn, notes_seen;').replace('static void fm1_led_key(uint32_t id, int on) { (void)id; (void)on; }','static uint32_t led_on[2]; static void fm1_led_key(uint32_t id, int on) { if (on) led_on[id>>5&1]|=1u<<(id&31); else led_on[id>>5&1]&=~(1u<<(id&31)); }')
s=s.replace('FL_IN(off, n, FL_USR4_LO, FL_USR4_HI))','FL_IN(off, n, FL_USR4_LO, FL_USR4_HI) || FL_IN(off, n, 0xFB000u, 0xFC000u))')
hw=open('firmware/hal/fm1_input.h').read(); km=re.search(r'static const int8_t FM1_KEYMAP\[6\]\[FM1_NCOL\] = \{.*?\n\};',hw,re.S).group(0)
s=s.replace('static const int8_t FM1_KEYMAP[5][16];',km)
open(p,'w').write(s)
p='firmware/src/xl_audio.c'; s=open(p).read()
s=s.replace('static inline void xl_dec(xl_head_t *h, const uint8_t *d)          /* the','static uint32_t xl_maxpos;\nstatic inline void xl_dec(xl_head_t *h, const uint8_t *d)          /* the')
s=s.replace('    uint32_t b = d[h->pos >> 1], c','    if (h->pos > xl_maxpos) xl_maxpos = h->pos;\n    uint32_t b = d[h->pos >> 1], c')
open(p,'w').write(s)
h=open('build/gen/felucca_samples.h').read()
open('../gen/felucca_samples.h','w').write('#define SMP_DATA (smp_data_v)\n'+re.sub(r'(?m)^static const uint8_t SMP_DATA\[','static const uint8_t SMP_DATA_ARR[',h)+'\nstatic const uint8_t *volatile smp_data_v = SMP_DATA_ARR;\n')
P
gcc -O1 -g -w -fsanitize=address,undefined -fno-sanitize=shift-base,signed-integer-overflow -fwrapv -fno-strict-aliasing -fno-sanitize-recover=all -I../gen -Ibuild/gen -Ifirmware/src -Ifirmware/hal -o ../fz tests/fz.c -lm -lpthread
cd "$o"
for m in over front sel mute midi erase arp lfo mon rot studio loop slots steps keepbeat oct unc memes lock doom chord sun phills glow; do (timeout 200 ./fz $m > out.$m 2>&1 || echo "FAILED $m" >> out.$m) & done; wait; cat out.*
for j in "1 0 0" "2 0 1" "3 1 0" "4 1 1"; do set -- $j; (timeout 500 ./fz fuzz $1 3000 $2 $3 > fuzz.$1 2>&1 || echo "FAILED fuzz $1" >> fuzz.$1) & done; wait
grep -hE "ERROR|runtime error|STUCK|LOUD|^seed|FAILED" fuzz.*
