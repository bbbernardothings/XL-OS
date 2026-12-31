# XL OS sound bank on SLOOP
bank.py = the choice and the tuning; trim_sloop.py cuts a copy of SLOOP to it; level.sh level-matches it with SLOOP's meter.
Kept recordings: PIANO, FLUTE. Added: BOW, PIPES (slice 9's takes) in SLOOP's 4-bit format, 84 KB instead of 252.
Cut: BASS, VIBES, HORNS, STRGS, SCRCH, PERC (207.7 KB). All 12 engines stay.

Sizes (exact = counted bytes; estimate = clang for Arm, not the FM-1's own compiler)
- SLOOP's recordings 283,212 B -> 159,522 B with BOW and PIPES inside (exact)
- all 12 engines together about 60 KB of code; FM6 12, PHYS 12, the others 2 to 6 each (estimate)
- built with the FM-1's own compiler (chip_size.py, pi32v2 clang): untouched SLOOP bac9c05 571,820 B, trimmed 444,972 B of
  581,564 B, so 136,592 B free with BOW and PIPES in. SLOOP's build checks pass. Working RAM 59,292 of 98,304 B
- memes and splashes 172,800 B, 58,314 B if each is deflated (exact, needs a small unpacker) -> about 78 KB left, less XL OS's own code
- SLOOP's four user sample slots, 320 KB, are not touched

Still to do in the firmware: drum kits 0..4 (ACOUSTIC..DUST) played PERC and are now silent: hide them (the 32 synthesised
kits stay). The two-player BOW / PIPES drone (rawdrone.h) must read the 4-bit takes. The 4-bit copies measure 25 to 39 dB
signal to noise against the 12-bit ones: compare by ear. CPU load on the chip not measured.

FM-1 build: sh SLOOP/tools/get_toolchain.sh DIR (needs pkgman.jieliapp.com and jl-update.oss-cn-shenzhen.aliyuncs.com), JIELI_TOOLCHAIN=DIR/toolchain, `chip_size.py SLOOP --generate`, then trim, level,
`chip_size.py TRIMMED`.
