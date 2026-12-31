# Credits and licences

XL OS is a changed version of SLOOP, made in December 2026 by James of Good Ruins with Claude. The code is GPL-3.0-only ([LICENSE](LICENSE)). It comes with no warranty.

| What | By | Licence |
| --- | --- | --- |
| [SLOOP](https://github.com/isod89/sloop-fm1) 2.8.5, commit `bac9c05`: the engines, the factory sounds ours are tuned from, the drum kits, the studio, the installer and rescue code | isod89 | GPL-3.0-only |
| Felucca, which SLOOP is built on | Leo Kuroshita (@kurogedelic), Hügelton Instruments | GPL-3.0-only. Its icons are © Hügelton Instruments, all rights reserved, allowed in the firmware by an extra permission |
| The big reverb, from [DRONE](https://github.com/MatejGyarfas/drone-fm1) | PHRAGMENTS (Matej Gyarfas) | GPL-3.0 |
| Reverb lengths from Mutable Instruments Clouds | Emilie Gillet | MIT |
| Bowed bass and pipe organ recordings, from [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) | Versilian Studios | CC0 1.0 |
| Tarot cards, 1909 | Pamela Colman Smith | out of copyright |
| Tarot de Marseille | Lequart | out of copyright |
| Kunstformen der Natur, 1904, plate 91 | Ernst Haeckel | out of copyright |
| Lullaby, 1868 | Johannes Brahms | out of copyright |

SLOOP itself contains more people's work: the FM6 engine from msfa (Google, Pascal Gauthier; Apache-2.0), the PHYS engine from DaisySP and Rings (Electrosmith, Emilie Gillet; MIT), the PHASE engine from CrispyZebra (Leo Kuroshita; GPL-3.0), the Terminus font (SIL OFL 1.1) and three files of JieLi's AC79 SDK (Apache-2.0). Its [LICENSING.md](https://github.com/isod89/sloop-fm1/blob/bac9c05ea7627449405aa10e48da21d75b6c8c56/LICENSING.md) has the full list, and `build.sh` downloads it with the rest of SLOOP.

What XL OS changes in SLOOP's own files is listed line by line in `firmware/add_xlos.py` and `bank/trim_sloop.py`. Everything named `xl_*` is new.

**Not covered by the GPL:** the memes and band pictures (`slice9/memes.h`, `new-memes/`, and the copies inside `firmware/page/firmware.js` and the install files). They belong to whoever made them, and nobody here can give you the right to reuse them. If one is yours and you'd like it gone, open an issue and it will come out.

M-VAVE and FM-1 are trademarks of their owners. XL OS isn't made or supported by them, or by anyone in the list above.
