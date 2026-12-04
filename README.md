# SPACE-AMB for the M-VAVE FM-1

SPACE-AMB turns the M-VAVE FM-1 into a generative ambient machine, inspired by Brian Eno's
*Music for Airports*. It plays itself from the moment it's switched on: breathing voices, soft bells on
tape loops of unequal length, an analogue-style bass, a dark Euclidean pulse with a drifting weather of cosmic wind, all through a Roland RE-201-style Space Echo and a plate reverb. You don't perform it, you tend
it: pick a piece and a scale, take notes out, put them back, and let it grow.

SPACE-AMB is a dark-edit fork of [AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal.

## What's different from AMB-1

- **Bass:** a Minitaur-style mono synth (saw, detuned pulse and sub sine through a four-pole ladder filter) that
  stays in tune with the pad and bells, follows chord changes and steps to each new note like an analogue mono synth with its glide at zero (no slides), the filter re-plucking on each. Press LFO twice for the
  **Bass filter** page: Cutoff, Reso, Drive, Sweep.
- **Pulse texture:** Swing is replaced by **Texture**: a cosmic wind that breathes, then a bullroarer and a gong
  on the chord's root, more of each the further you turn it. Texture crossfades: wind alone to 40%, wind and bullroarer colliding from 40 to 60%, bullroarer alone from 60 to 85%, and from 90% only the cosmic gong. The bullroarer comes by the clock, often but never predictably.
- **Pulse split:** Hits plays the kick alone. **Signal** (it was Glitch) is two knobs in one: 0 to 50 the soft FM transmissions, shimmers, hollow resonances and deep sub pulses (nothing struck, all swimming in the echo and the plate); 50 to 100 the sub-pulses of v0.1.9: a muffled pulse wave on a chord tone, its filter closing as it dies, repeated darker by the echo.
- **Tune arm:** Tune is a whammy bar: away from 0 everything slides out of tune and drifts; back at 0 it springs home.
- **Space echo:** the echo is now a Roland RE-201 model: a tape loop with three heads and a spring reverb. **Mode**
  is the 12-position selector (heads 1, 2, 3, 2+3, and with the spring: 1, 2, 3, 1+2, 1+3, 2+3, 1+2+3, spring only),
  **Rate** is the tape speed (turning it bends the pitch) and **Intensity** is the feedback, up to
  self-oscillation.
- **Reverb page:** the plate has its own page on **SEL**: Reverb, Size, Damp and Predelay.
- **Look:** a dark green, mustard and dusty-pink palette, and a SPACE-AMB boot screen.
- Projects saved by AMB-1 0.9 or by earlier dark builds still load; what is new comes from the piece recipes.

![SPACE-AMB's screen: the garden](docs/img/screen-garden.png) ![Voices](docs/img/screen-voices.png) ![Frozen](docs/img/screen-frozen.png)

- **Try it in your browser** (no FM-1 needed): <https://charlesvestal.github.io/fm1-amb/emu/>
- **Install it** (Chrome or Edge, with the FM-1 plugged in): <https://charlesvestal.github.io/fm1-amb/install/>
- **Read the manual**: <https://charlesvestal.github.io/fm1-amb/manual/> (source: [docs/MANUAL.md](docs/MANUAL.md))
- **Download the firmware file**: [releases](https://github.com/charlesvestal/fm1-amb/releases)

Installing it is at your own risk, though it's hard to get stuck: the web installer can put
M-VAVE's own firmware back, and an FM-1 that fails to start twice comes up in a safe mode the
installer can reach.

## In short

| | |
|---|---|
| Keys | The scale: each key adds its note or takes it out |
| PLAY · REC · EDIT | Grow / rest · freeze · the next chord |
| HOME · ENV · ARP · LFO · SEQ · FX · SEL · GLO | The pages: Garden, Pad, Bells, Bass (LFO again: Bass filter), Pulse, Space echo, Reverb, Setup; KNOB 1–4 set their values, a layer's level on KNOB 1 |
| SELECT | The previous or next page; with HOME held, the tempo |
| ALGORITHM · PRESETS | The mode · the piece (eight of them) |
| OCT− / OCT+ | The bells' octave |
| SAVE | Saves; held, puts the piece back to its recipe |

Hold any button for a second and a card says what it does.

SPACE-AMB also tells the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) what its screen
shows, over USB: the page and its knobs, a knob's value as it turns, the piece, the chord as it moves,
and what each button did.

The [manual](https://charlesvestal.github.io/fm1-amb/manual/) has the rest.

## Building and testing

SPACE-AMB is an app on [fm1-base](https://github.com/charlesvestal/fm1-base) (`base/`, a git submodule); clone with
`--recursive`. The toolchain and prerequisites are in [BUILDING.md](BUILDING.md):

```
sh tests/run_tests.sh                                  # the instrument, the app in a simulator, the web builds
./build.sh                                             # app/build/space-amb.fwsc
python3 base/tools/fm1_install.py app/build/space-amb.fwsc   # install it over USB
```

`app/build/host/space-amb_host SCRIPT OUTDIR` runs the whole app on a computer from a script
(`tests/scenarios/*.amb`), with audio and screenshots coming out. `./build.sh --web` builds the same code for the
browser (the emulator); `web/app/build.sh` builds the engine alone into a web app for phone and desktop.

## Credits

The idea comes from Brian Eno's generative music: *Music for Airports*' tape loops of unequal
length, and the echo chain of *Discreet Music*. The reverb is Jon Dattorro's plate ("Effect Design,
Part 1", JAES 1997), as in [FoMni-1](https://github.com/charlesvestal/fm1-fomni); the Euclidean
rhythms are Godfried Toussaint's reading of Bjorklund's algorithm. SPACE-AMB is built on
[fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). The idea of running
FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/). MPL-2.0 (0.9 and earlier:
GPL-3.0-only); see [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 are trademarks of their owners. SPACE-AMB is not affiliated with M-VAVE, Brian Eno or
Hügelton Instruments.
