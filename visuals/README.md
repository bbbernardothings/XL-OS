# XL OS card deck: the esoteric screens
Every screen is a tarot card. `xl_screens.c` + `xl_art.h` replace the stand-in in `../firmware/` (same table, XL_SCREEN[]).

- `tools/plates.py` print scan -> 1 bit: light print colours glow with dark key lines, dark areas stay dark with glowing lines
- `tools/cuts.py OUT DECKS HAECKEL` the cuts -> `xl_art.h` (deflated, FM-1), `xl_art_raw.h` (page previews), `plates/`. Needs numpy, pillow, scipy
- `web/build.sh SLOOP . web/page` the silent small previews (cards.js); firmware.js = `../firmware/build_web.sh` with these two files in place

Measured 2026-12-22 with the FM-1 compiler, on ../firmware as of 07:40 UTC: image 547,292 B, 34,272 B free, no problems (pictures 32.0 KB).
Not checked: a real FM-1, its drawing speed (PSYCH and IDM work out every pixel, so they are the slow ones).

Sources, all out of copyright: Pamela Colman Smith's tarot, 1909 (Wikimedia Commons, Geldard scans, via github.com/mixvlad/TarotCards),
Tarot de Marseille by Lequart (same; Brainrot's skeleton legs), Haeckel, Kunstformen der Natur, 1904, plate 91 (github.com/tartarbyte/Kunstformen-der-Natur-Haeckel).
The TarotCards repository before 2026-12-19 held Steve Phillips' restored scans, which are NOT free: use the current ones only.

Added 2026-12-22 for the surprises, same deck and same way: Ten of Wands (UNC OS), The Emperor (DAD OS). ALL THE PHILLS reuses The Devil. `web/` previews were not rebuilt.

Added 2026-12-23 for the drums: XIII, La Mort, Marseille by Lequart (`A_REAPER`, screen `xl_reaper`). `xl_art_raw.h` and `web/` were not rebuilt.

Added 2026-12-29 for the baby monitor: the child of The Sun, 1909, same deck (`tools/baby.py`, `A_BABY`, screen `xl_baby`). The current pictures and screens are ../firmware/xl_art.h and xl_screens.c.
