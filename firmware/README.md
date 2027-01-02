# XL OS on SLOOP

The XL OS source, and the notes kept while making it. **Spoilers below.** "testN" are the builds along the way. It sits on SLOOP (github.com/isod89/sloop-fm1, GPL-3.0) after `../bank/` has trimmed it.

    python3 ../bank/trim_sloop.py SLOOP ../slice9/raw_samples.h TRIMMED     # see ../bank/README.md
    cp ../bank/preset_trim.levelled.h TRIMMED/firmware/src/preset_trim.h    # the live levels (or measure again: bash ../bank/level.sh TRIMMED)
    python3 add_xlos.py TRIMMED ../slice9 TREE                              # XL OS on top: TREE is the firmware
    JIELI_TOOLCHAIN=... python3 ../bank/chip_size.py TREE                   # the FM-1's compiler: the real size
    bash build_web.sh TREE OUT                                              # the same firmware for the page

| File | What |
| --- | --- |
| `xl_ui.c` | Buttons, knobs, sounds, editions, zine, what is on screen. The controls are listed at its top |
| `xl_audio.c`, `xl_space.h` | The recorded drones, and DRONE's reverb (PHRAGMENTS, GPL-3.0) |
| `xl_drums.py` | The 16 drums: kit, tuning, knobs, tempo, beat, level. Edit here, run it, it writes `xl_drums.h` |
| `xl_drums.c` | The drummer: the keys, the beat, ROLL, how VIBES makes it stray |
| `xl_screens.c` | The looks. Swap this one file; `xl_screen.h` says how a screen works |
| `xl_art.h` | Pictures for those looks, made in `../visuals/`. The plain first screens are in `standin_screens.c.txt` |
| `xl_editions.h` | Phill, Maty, James: words and colours. `-DEDITION=0/1/2` picks the one it starts as |
| `xl_pack.py`, `xl_unpack.h` | 1-bit pictures, packed and unpacked, lossless (a context coder; deflate until 2026-12-23) |
| `tests/` | `run.sh TREE WORK`: the bugs found so far as tests, and random input under memory checkers |
| `xl_web.c`, `build_web.sh` | The firmware as WebAssembly for the page |
| `page/` | The page to try it in a browser: open index.html (`firmware.js` comes from `build_web.sh`) |
| `add_xlos.py` | Every change to SLOOP's own files, one line each |

Surprises (F3 + A3 held 0.8 s) and Phill's mode
- PHILL OS: HAPPY 40TH. DAD OS: Brahms' lullaby (1868) on track 2, with words, 13.5 s. UNC OS: eight pedals come on for real, his back goes, the knobs return, 8 s. A button or knob ends the last two.
- ALL THE PHILLS: LFO, PHILL OS only. One key is all six drone voices on the double bass, detuned, coming in and sliding at their own speeds; more keys share the six out. Never more voices than a six-note drone.
- DAD OS has its own DOOMSCROLL posts and BRAINROT words.

Drums (2026-12-23)
- The last kind in the list, so PRESETS once to the left from the first sound. SLOOP's own synthesised kits, tuned; the beats are written in `xl_drums.py`.
- They go in front of the sound that is on, not in its place: a drone or latched notes go on underneath, and the beat goes on under the next sound picked.
- White keys: the 16 sounds. PLAY: the beat (drums in front). ENV: the beat, from anywhere. SEL: ROLL. OCT: tempo, 4 BPM a press. PLAY with another sound in front lets go of everything, the beat too.
- Knobs: 1 darker, 2 lower and longer, 3 dust, 4 how far the beat strays (0: as written), SELECT: reverb.
- They play on the drum track (4) and set its kit, its sounds' tuning, level, echo and reverb. SLOOP's patterns and saved projects are not touched. SLOOP's tempo follows the beat while it runs, then goes back.
- With a recorded drone on, the drums stay out of its big space but for the part their own SPACE says.
- DOOMSCROLL keeps time with the beat. The F3 + A3 surprise is off while the drums are in front.
- The card: XIII, Tarot de Marseille (Lequart), the same source as Brainrot's legs.

Decisions
- The big space needs 180 KB of RAM, so it borrows the memory of SLOOP's echo and punch-in effects while a recorded drone is on. They come back when a bank sound is picked, or when the studio is opened with nothing droning.
- XL OS plays track 1. DOOMSCROLL plays track 2's sound (RHODES at power-on).
- SLOOP's visualisers are out (HOME on its TRACKS screen now returns to XL OS), and its five recorded drum kits are hidden, because their recordings were cut. 32 synthesised kits stay.

Measured 2026-12-22, FM-1 compiler: image 547.3 KB of 581.6 KB, so 34.3 KB free with everything in, the tarot screens too (70.7 without). With the surprises and ALL THE PHILLS, same day: about 25.3 KB free, RAM and pool as good as unchanged. RAM 60.0 of 98.3 KB, pool 335.6 of 344.1 KB.
With the drums, 2026-12-23: image 561.3 KB, 20.2 KB free (picture 2.2, the rest code and beats), RAM 60.6 KB, pool as before. A beat adds about a fifth to a quarter to the work of a six-note drone in the browser build.
Zine, 2026-12-23: CENTRAL and RETURN TO FROG out, six new pages in for everyone (../new-memes/: `swap_memes.py` edits slice 9's memes.h, `final/` holds the pages, `memes-before-2026-12-23.h` the old set). Then five pages zoomed to fill the screen (`zoomed/`, `zoom.py`, `replace_memes.py`): image 578,944 B, so 2,620 B free. The install packages up to test3 have the old zine.
Checked with the drums: all 121 sounds, 105,000 random presses in six runs, the beat's timing, PLAY leaves silence.
Checked on the browser build: all 105 sounds, 60,000 random presses and turns in three runs, and the drones against slice 9 (level within 1 dB).
XL OS without the drums runs on James's FM-1 (2026-12-23). Not checked: the drums on a real FM-1, the processor load, the screen's real speed. A flashable file also needs JieLi's AC79 SDK (gitee.com).

Installable package (2026-12-22), no gitee.com needed: SLOOP's own released .fwsc carries the three Apache-2.0 SDK files, checked against the hashes SLOOP pins.

    python3 sdk_from_pkg.py SLOOP SDK                                            # SLOOP: a plain checkout at bac9c05
    JIELI_TOOLCHAIN=... AC79_SDK=SDK python3 mk_package.py TREE EDITION OUT.fwsc # not SLOOP's build.sh: it would undo the trim

The same route rebuilds SLOOP 2.8.5 identical to its release but for the build date and checksums; the loader and head in ours are SLOOP's byte for byte.
SLOOP's storage, recovery, OTA and loader tests pass on it, both ways (SLOOP to XL OS and back). Not yet installed on a real FM-1.

Bug hunt, 2026-12-23. The build steps are the same; `xl_inflate.h` is gone, `xl_unpack.h` is new.
- SLOOP's background save silenced the sound for about 50 ms (a flash erase) while a drone, the space's tail or the beat was on: it only knew SLOOP's own voices. It now waits (`xl_sounding`, project.c's `audio_quiet`). So with a drone left on for ever, studio changes are kept only once it stops.
- The drones read past the end of a recording (up to 56,000 of 42,000 samples, garbage for up to 0.2 s) when a high note took over a voice still fading, or ALL THE PHILLS slid up. The crossfade is now as short as the note needs (`down`); normal notes are as before.
- With the drums in front of a sound that does not latch, each drum key played that sound too.
- After a power-off in the studio with track 2, 3 or the drums selected, XL OS's keys played that track. A mute, a solo or KBD HOLD left on track 1 made it silent, or PLAY did not stop it. XL OS now clears those on the way in (`xl_track`).
- After TOUCH GRASS a note over MIDI stayed silent until a key was touched. PLAY now also ends notes held over MIDI, by a pedal or an arp.
- Pictures packed 37% smaller: 115,490 -> 72,348 B, every pixel the same. Image 535,328 B, 46,236 B free (2,620 before). RAM 62.9 KB.
- Checked in simulation: 105 sounds bit for bit as before, the 16 drum kits too (over a drone), 231 screens pixel for pixel, 43 pictures; 27,000 random actions in 7 runs, the studio in 4 of them, MIDI in 4; a latched six-note ORGAN FOREVER with beat and DOOMSCROLL for about two hours; storage, recovery, OTA and loader tests on all three editions, SLOOP <-> XL OS and test3 -> this.
- Not checked on a real FM-1: any of this, the processor load of beat + six-note drone, how long a picture takes to unpack there.


The buttons, 2026-12-24
- ARP is a real arp (`xl_arper`): off, up, up and down, random, over two octaves of the notes held or latched; ARP held + PRESETS: 1/4, 1/8, 1/16; ARP held + SELECT: tempo. XL OS's own and not SLOOP's, so it locks to the beat, swing too. Over a recorded drone track 2's sound plays it. Notes that come in over MIDI are not arpeggiated.
- BRAINROT moved from ARP to SAVE.
- LFO: UNC OS has five pedals (drive, bliss, tremolo, big verb, fuzz), the sixth press takes them off and puts the knobs back, but for those turned since. They stay on for the next sound. DAD OS has the BABY MONITOR (mono, 500 Hz to 2.5 kHz, hiss). PHILL OS as before. All off in the studio and on another edition.
- GLO, SEL and OCT say on the screen why nothing happens, where nothing does.
- SLOOP's recording, projects and user samples checked with XL OS in, in simulation (`tests/run.sh`, case `studio`; the editor's upload commands too). A studio loop goes on playing under XL OS; tracks 2 to 4 are safe, but XL OS loads its sounds onto track 1. The FM-1 has no microphone or line in: samples come from the web editor only.
- Image 538,036 B, 43.5 KB free. All 121 sounds bit for bit as before. Not yet run on a real FM-1.

REC and the user samples on the main screen, 2026-12-24
- `xl_loop.c`, REC tapped: waits for the first note, records up to a minute or 256 notes, goes round, off. Notes and drum hits with their own timing, no grid. With the beat running it is a whole number of the beat's bars and follows its tempo. Track 1's notes come back on track 3 with a copy of the sound; track 3's own sound is put back when the loop ends. A latched pad's notes move into the loop. PLAY (not with the drums in front, where it is the beat), the studio and the end of TOUCH GRASS end it. The recorded drones and the knobs are not looped. It is not saved.
- TOUCH GRASS: REC held 0.7 s; a tap stops it.
- SLOOP's sample slots USR1 to USR4 are a kind of their own, MY SAMPLES, between BASS and DRUMS, under the name given in SLOOP's web editor; empty ones are left out. For chops with one key each the octave moves to where they are, and back with the next sound.
- Image 541,768 B, 39.8 KB free, RAM 66.5 KB. Tests: cases `loop` and `slots`. Not yet run on a real FM-1. The page cannot load samples.

STEPS on the drums screen, 2026-12-24
- SEQ with the drums in front: the white keys are sixteen steps of the sound last hit, a press puts a hit in or takes it out. ALGORITHM: another sound. OCT: the other steps (the kits' beats have 20 to 32). SEQ again: the pads. SEQ held 0.7 s: an empty beat, again the kit's own, again his. DOOMSCROLL is switched from any other sound.
- Each kit keeps his beat (`xl_grid`, 2 KB of RAM). It goes into flash sector 0xFB000, which neither SLOOP nor the loader uses, 1.5 s after the last press once nothing sounds (`xl_beats_keep`); the screen says SAVED. One copy with a checksum: a power cut in that moment loses the beats and nothing else. They go by the kits' order in `xl_drums.py`: add new kits at the end. SLOOP's own patterns are not touched, and the web editor's backup does not hold these beats.
- The beats that came with the kits are the same, but for the few percent of chance in how hard a hit is.
- Image 543,856 B, 37.7 KB free, RAM 68.7 KB. Test case `steps`. Not yet run on a real FM-1.

After the first jam on the FM-1, 2026-12-28
- OCT works on the recordings, 2 down to 1 up (`xl_octave`); what is held slides there. Not 2 up: a take read four times as fast is four times the work.
- KNOB 1 (AGE, COOKED, UNC): an old tape. The pitch of track 1 and the drones sways and flutters, past the middle it sags now and then (`xl_tape`), and it gets dark sooner and further. The recorded drones that open with it up have lower values, so they open as dark as before.
- GRAND, DUSTY, LOFI: still one recording, tuned apart in ../bank/bank.py. Their levels: ../bank/preset_trim.levelled.h.
- His own beats (`xl_his`) are kept apart from what plays, so SEQ held never loses one; the one before the last is kept too, in RAM and in flash. Beats saved by test7 load.
- A meme LOCKED (HOME, then HOME again) stays on the screen in the edition's colour while he plays, and changes the sound at the end of the mix (`xl_meme.c`, one chain; `xl_meme_fx.h`, 26 settings; `MEME_FX` in add_xlos.py says which meme has which, by name, and gives a new meme the next in turn). PRESETS: the next, on the beat if one runs. HOME again: gone, no knob was moved. The studio and another edition end it.
- Unlocked and with KNOB 1 at 0, sounds are bit for bit as in test7, drums too, but for the three pianos.
- Six drone notes with the beat take 21% more work an octave up and up to 17% more with a meme (measured on a computer, not on the chip).
- Image 549,684 B, 31.9 KB free, RAM 87.3 of 98.3 KB (16 KB of it the memes' echo). Tests: cases `keepbeat`, `oct`, `unc`, `memes`, `lock`. Not yet run on a real FM-1.

## After the second jam (2026-12-29, test9)
- **CHORDS** (`xl_chord_of`, xl_state.h): ARP held + ALGORITHM picks OFF, MAJOR, MINOR, MAJ 7, MIN 7, ADD 9, MIN 9 for one key. Synths: seq.c `key_down` gets the notes from `xl_keys_of`; one-note sounds are made polyphonic meanwhile (`xl_poly`). Recordings: a chord takes 3 or 4 of the six voices, so one chord at a time; the next one slides there where that is not far (`xl_voices`). Low chords are spread. With HOLD on, one chord at a time on the synths too. The arp and DOOMSCROLL get the chord's notes. Off after power-on and after the studio.
- **TOUCH GRASS** is an outro (`xl_sun_down`, `xl_sun_tick`, `xl_sun_up`). What was going when it began (held notes, beat, loop, arp, DOOMSCROLL: the bed) goes down in a minute by `xl_bed`: per voice in voice.c (`xl_amp`), the drums by their mute gain (`xl_att`), recordings by `xl_v[].bed`. What the keys or MIDI play meanwhile stays at full level, as long as the keys are down, into more SPACE. The sun down: the bed stops; 2.5 s after the last note its tail goes in 14 s, then it sleeps as before. A short press of REC calls it off.
- **ALL THE PHILLS** (`xl_ph_in`, `xl_ph_out`): the sound that is on, as a choir of itself: slow attack, long release, octave and twelfth, chorus, reverb, each voice swelling on its own. Over a recording four of its players and a pad of the bank on track 1 (WARM PAD, CHOIR AAH). It stays on when the sound is changed.
- **BABY MONITOR**: a new `xl_last` (narrow and nasal, overdriven, 5.5 kHz and 6 bits, a gate with hiss, crackles, dropouts, two beeps) and a screen, `xl_baby`: the child of The Sun (Pamela Colman Smith, 1909), cut by ../visuals/tools/baby.py.
- **DOOMSCROLL**: riffs from the notes held (`xl_doomer`), five moods of 25 s, the phone dies, quiet, again. PRESETS swipes to another riff. The zine does not come up by itself over it, nor over the baby monitor.
- Checked in simulation only: tests/run.sh (new: doom, chord, sun, phills), 7 random runs, 124 of 125 sounds bit for bit as in test8 (DOOMSCROLL is the other), storage, recovery, OTA, loader to and from test5 to test8 and SLOOP 2.8.5. 24.7 KB free.

## BRAINROT held, 2026-12-29 (test10)
- SAVE no longer moves the knobs. While it is down (`xl_rot`) the end of the mix goes through one of eight settings of the memes' chain (`XR_*` in xl_meme_fx.h), at once, over a locked meme too, over the recorded drones too, on the beat's clock or the set tempo. A new line, `ML_HALF`. The chain listens all the time, so BACKWARDS and HALF SPEED have something to play from the first moment.
- Another one each press, all eight before one comes back. The word on the card belongs to the effect (`ROT`, `ROT_DAD` with `ROT_DAD_FX`); the card's foot says what it does. FANUM TAXED became CLOCK IT.
- Let go: bit for bit as if it had never been pressed (`fz rotback 0 0` and `rotback 1 0`), knobs too. With a meme locked, the meme starts its effect afresh.
- 125 sounds bit for bit as in test9. run.sh (case `rot` rewritten), 4 random runs, storage, recovery, OTA, loader to and from test7 to test9 and SLOOP 2.8.5 pass. Image 558,244 B, 23.3 KB free.

## The buttons' idle light, 2026-12-31 (test11, test12)
- On M-VAVE's own firmware idle buttons are lit, each LED in its own colour (REC red, PLAY green). XL OS never drove SLOOP's backlight layer (`fm1_led_bg`), and SLOOP has it off by default. `xl_glow` drives it: all 14 buttons under what is lit, dark only once TOUCH GRASS is asleep.
- test11 used SLOOP's strongest backlight, a 2 us pulse (1/48 of a lit LED): too faint to see the colours on a real FM-1.
- test12: lit for whole columns in 1 frame of 8, 4 or 2 (LOW, MID, HIGH in SLOOP's MENU > LIGHTS; add_xlos.py, the end). No processor time. MID is the start, so what is on is 4 times as bright. Test cases `glow` and tests/scan.c.
- test13: PLAY has two LEDs, red at its key and green at column 8, row PA9 (Felucca's `LED_PLAY_GREEN`). SLOOP drives the red one; the FM-1's own firmware shows green, and so does XL OS now, idle, playing and in the studio.

## USB audio on a Mac, 2027-01-02 (test14)
- The FM-1 showed on the Mac over MIDI but not as an audio input. macOS 13 to 15 show no USB audio device while MIDI is interface 1, between audio control and audio streaming. SLOOP 2.8.5 still has that order (its issues 230 and 257); Felucca fixed it in 1.8.3 (78ad72c, its issue 67).
- `add_xlos.py`, the end: audio streaming is interface 1, MIDI 2; bcdDevice 3.A8 (was 3.28), so a computer reads the new layout afresh. Nothing else in the firmware changes.
- Checked in simulation: SLOOP's `uac_test` with that order added (5 variants), run.sh, storage, recovery, OTA, loader to and from SLOOP 2.8.5. Confirmed on a Mac with Ableton the same day.
