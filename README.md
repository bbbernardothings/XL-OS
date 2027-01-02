# XL OS

An esoteric synth engine for the M-VAVE FM-1, made for Good Ruins.

It has five drones, 100 synth sounds, 16 drum kits with beats, tarot card screens and a zine full of our memes. There are three editions on every FM-1: **PHILL OS**, **DAD OS** (Maty) and **UNC OS** (James). Hold GLO and turn PRESETS to swap between them.

You can use it two ways: put XL OS on your FM-1, or make a version of your own. You don't need to know how to code for the first one.

> **Spoilers:** the code gives away the hidden surprises. If you want to find them yourself, stay out of the `firmware` folder.

## Put XL OS on your FM-1

You need a Mac with macOS 14 or later, a USB cable that carries data, and FM-SWITCH, a free app that puts firmware on the FM-1.

### [Download FM-SWITCH](https://github.com/ocean/FM-SWITCH/releases/latest)

On that page, download the `.zip` file, open it, and move FM-SWITCH to your Applications folder.

**1. Back up first.** Plug the FM-1 straight into the Mac. In FM-SWITCH open **Backup & rescue**, click **Restart it in download mode**, then **Back up**. It asks for your Mac password. This saves everything on your FM-1 exactly as it is, and it's how you get back. Then switch the FM-1 off and on.

**2. Get the file.** Open the [install](install) folder here, pick an edition and click the download button:

| File | Starts as |
| --- | --- |
| `XL-OS-phill.fwsc` | PHILL OS |
| `XL-OS-maty.fwsc` | DAD OS |
| `XL-OS-james.fwsc` | UNC OS |

All three hold the same thing. The only difference is which edition comes up when you switch on.

**3. Install it.** In FM-SWITCH open **Firmwares**, click **+** and pick the file. Then open it from the list and install. It takes about a minute and the screen goes dark while it works. Leave it plugged in and switched on until it finishes.

## Record it in Ableton

The FM-1 is also an audio input and a MIDI keyboard over the same USB cable, with no driver. On the Mac it's called **Felucca**. In Ableton, open **Settings > Audio** and pick it as the Audio Input Device. MASTER sets the recording level too. If it isn't there, unplug the FM-1 and plug it back in.

## Swap between firmwares

The FM-1 holds one firmware at a time. FM-SWITCH keeps your collection on the Mac, so you can go from XL OS to something else and back again.

- **XL OS** stays under **My firmwares** once you've added it with **+**.
- **Other people's firmware**, SLOOP included, is in the list under **Firmwares**. Open one and save it for later, and you can install it without internet.
- **The original:** M-VAVE's V15 comes with the app. For V16, **Backup & rescue** gets it from M-VAVE.

**Every time you swap:** make a new backup in **Backup & rescue** first. Swapping can wipe your projects, beats and samples, because each firmware saves things in its own way. Restoring that backup brings back the firmware and everything you'd made on it.

Some firmwares can't install others directly. FM-SWITCH tells you, and may put a small one called MIDIMON on first.

## If something goes wrong

- **The install stopped halfway:** unplug it, plug it back in and install again.
- **It won't start:** hold **OCT−** on its own while you switch it on. When the screen says SLOOP USB RESCUE, install again.
- **You want the old FM-1 back:** restore your backup in **Backup & rescue**. M-VAVE's own firmware is also on [their download page](https://www.m-vave.com/download).
- **A red screen:** take a photo of it. It stays up for about ten seconds.

If it won't start even with OCT− held, it needs a small add-on board and some wiring to fix. That's unlikely, because the rescue code is SLOOP's own, unchanged. But this is homemade firmware, and you install it at your own risk.

## Make a version of your own

You can do all of this on the GitHub website, with a free account.

**Get your own copy first.** Click **Fork** at the top of this page. In your copy, open the **Actions** tab and click the button that turns it on. If James has invited you to this page, you can skip that and work here on a branch.

**1. Change something.** Open a file, click the pencil, edit it, then click **Commit changes**. Pick **Create a new branch** so the original stays safe. Good places to start:

| Change | File |
| --- | --- |
| Names, knob labels, colours, jokes | [`firmware/xl_editions.h`](firmware/xl_editions.h) |
| The sounds | [`bank/bank.py`](bank/bank.py) |
| The memes | `slice9/memes.h`, using the two scripts in [`new-memes`](new-memes) |
| The screens | [`firmware/xl_screens.c`](firmware/xl_screens.c) |
| The drum kits and beats | [`firmware/xl_drums.py`](firmware/xl_drums.py), then run it to rewrite `xl_drums.h` |

**2. Let GitHub build it.** That starts by itself when you commit. Open the **Actions** tab and wait for a green tick, which takes a few minutes. A red cross means something in your change didn't work, and nothing on your FM-1 has been touched.

**3. Try it in your browser.** Click the finished run. At the bottom, download **XL OS in the browser**, unzip it and open `index.html`. It's the real firmware with working buttons, so you hear and see your change before you install it. The page starts as PHILL OS.

**4. Install it.** Download **XL OS install files** from the same place, unzip it, and follow the install steps above. Back up first.

There's about 23 KB free on the chip. If you add more than fits, the build stops and tells you.

### Starting from scratch instead

XL OS is one way to do it. You can also start from the open firmware we started from: [SLOOP](https://github.com/isod89/sloop-fm1). Altstrument keeps [a list of FM-1 firmware](https://altstrument.org/devices/m-vave-fm-1). Check the licence of anything you borrow.

### Building on your own computer

This needs Linux on an ordinary PC (x86-64), because the FM-1's compiler runs nowhere else.

    ./build.sh            # all three editions, into out/
    ./build.sh maty       # just one
    ./build.sh web        # the browser version
    ./check.sh            # saving, rescue and install tests, simulated
    bash firmware/tests/run.sh build/tree /tmp/xl-tests    # random button mashing with crash checkers on (needs gcc)

`build.sh` downloads the exact SLOOP version XL OS is built on, and the compiler from the chip's maker. More detail is in [firmware/README.md](firmware/README.md) (spoilers) and [bank/README.md](bank/README.md).

## What has been tested

The UNC OS file has been installed and played on a real FM-1. The PHILL OS and DAD OS files are the same firmware set to start in a different edition, and have been tested in simulation. If it crackles with lots of drone notes and a beat going, that's the chip running out of breath: let go of a note or two.

## Thanks, and the licence

XL OS stands on other people's work, above all SLOOP by isod89 and Felucca by Leo Kuroshita. The full list is in [CREDITS.md](CREDITS.md).

The code is free software under the [GPL, version 3](LICENSE). If you give someone an FM-1 with XL OS on it, or a file to install, give them the code too. The memes are not covered by that licence. They belong to whoever made them. If one is yours and you'd like it gone, open an issue here and it will come out.
