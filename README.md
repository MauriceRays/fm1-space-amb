# SPACE-AMB for the M-VAVE FM-1

A generative ambient machine for the FM-1. It plays itself from the moment it's switched on: breathing voices, soft bells on tape loops of unequal length, an analogue-style bass, and a dark Euclidean pulse under a drifting weather of cosmic wind, bullroarer and gong, all through a Space Echo and a plate reverb. You don't perform it, you tend it: pick a piece and a scale, take notes out, put them back, and let it grow.

SPACE-AMB is a heavily modified fork of [AMB-1](https://github.com/charlesvestal/fm1-amb), the generative ambient machine by Charles Vestal, itself inspired by Brian Eno's *Music for Airports*. From that starting point it mutated into something darker and more spacious, with its own bass, pulse, signals, weather and tape echo.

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

![SPACE-AMB's screen: the home page](docs/img/screen-garden.png) ![Voices](docs/img/screen-voices.png) ![Frozen](docs/img/screen-frozen.png)

- **Read the manual:** [docs/MANUAL.md](https://github.com/MauriceRays/fm1-space-amb/blob/main/docs/MANUAL.md)
- **Download the firmware file:** [releases](https://github.com/MauriceRays/fm1-space-amb/releases) (the `.fwsc` file)

Installing it is at your own risk, though it's hard to get stuck: an FM-1 that fails to start twice comes up in a safe mode
that M-VAVE's installer can reach.

## The knobs, page by page

Each page has four knobs (KNOB 1 to 4, left to right). Pick a page with HOME, ENV, ARP, LFO, SEQ, FX, SEL or GLO;
press LFO twice for the bass filter. Hold any button for a second and a card tells you what it does.

### HOME
The home page. The top of the screen shows the piece (changed with PRESETS), then the root and the mode (ALGORITHM).

| Knob | What it does |
|---|---|
| **Tempo** | 1 to 180. 1 is nearly still; 120 to 175 is house, techno and drum & bass territory. Hold HOME and turn SELECT to set it from any page. |
| **Evolve** | How restless the music is. At 0 the loops repeat exactly; higher, bell notes change as their loop comes round, the pulse patterns turn and gain or lose a hit, and layers take rests. |
| **Motion** | How far the tide swings, and how much pitch, pan, vowel and echo wander. At 0 the echo stays put, one head left and one right. |
| **Drift** | How long a chord lasts before the pad moves on: 20 seconds to 5 minutes. EDIT moves on now. |

### ENV: Pad
| Knob | What it does |
|---|---|
| **Level** | Pad volume. |
| **Swell** | How long the voices breathe, from a few seconds to about half a minute. |
| **Bright** | Opens the pad filter and brightens the Rhodes. With Voices it also moves the vowel from "oo" to "eh". |
| **Colour** | Rhodes or Voices (each piece remembers its own). |

### ARP: Bells
| Knob | What it does |
|---|---|
| **Level** | Bells volume. |
| **Density** | Notes per tape loop, from none to five. You hear the change as each loop comes round. |
| **Tone** | Round and softly struck, up to a long metallic clang. |
| **Octave** | Up to two octaves down or up (OCT− / OCT+ do the same). |

### LFO: Bass
A small analogue mono synth: saw, a slightly detuned pulse and a sub sine through a four-pole ladder filter. It plays the
chord's root in long notes, sometimes the fifth or the octave, and follows the pad when the chord changes.

| Knob | What it does |
|---|---|
| **Level** | Bass volume. |
| **Octave** | One octave down, home, or one octave up. |
| **Attack** | 6 ms to about 6 s. There is no glide. Short (up to about 60 ms): each new note is a clean step in pitch, like a mono synth, and the filter plucks again. Long: each new note dips away and swells in from nothing, a fade-in bass. |
| **Fifth** | How often the bass leans on the fifth, halfway through a chord and now and then at a bar. |

Press **LFO** again for the **Bass filter** page:

| Knob | What it does |
|---|---|
| **Cutoff** | Opens and closes the filter (it drifts on its own when Motion is up). |
| **Reso** | Resonance, up to a singing edge. |
| **Drive** | Pushes the oscillators into the filter, clean to growling. |
| **Sweep** | How far each new note opens the filter, and how slowly it closes. |

### SEQ: Pulse
| Knob | What it does |
|---|---|
| **Level** | Volume of the whole pulse layer: kick, signals and texture. |
| **Hits** | How many beats the kick (the thump) plays. Only the kick. At 0 it is silent. |
| **Texture** | A weather laid over the pulse, in zones. 0: nothing. Up to 40%: only the **cosmic wind**, a soft dark shhhh that swells and fades. 40 to 60%: wind and **bullroarer** collide, one fading as the other comes in. 60 to about 85%: only the bullroarer, a low whirring tone on the chord's root swung round the room. 90 to 100%: only the **cosmic gong**, an enormous never-struck sub-bass gong that swells in from nothing, rings for most of a minute and drowns in the echo and plate. |
| **Signal** | Two knobs in one. **0 to 50: signals**, from nothing to all of them: soft FM transmissions, shimmers, hollow resonances and deep sub pulses, nothing struck. **50 to 100: sub-pulses**, from nothing to all of them: a muffled pulse wave on the chord's root, fifth or octave whose filter closes as it dies, repeated darker by the echo. Signal also sets how often the echo dissolves (its return darkens, falls away or swells). All of it goes through the Space Echo and the reverb. |

### FX: Space echo
A Roland RE-201 model: a tape loop with three heads, delays in the ratio 1 : 2 : 3, and a spring reverb.

| Knob | What it does |
|---|---|
| **Echo** | Echo volume. At 0 the echo is silent (the tape still records). |
| **Mode** | The 12-position selector. 1 to 3: head 1, 2 or 3. 4: heads 2+3 (galloping). 5 to 7: head 1, 2 or 3 with the spring. 8: 1+2. 9: 1+3. 10: 2+3. 11: 1+2+3, all with the spring. 12: spring only. |
| **Rate** | Tape speed, shown as head 1's delay: 600 ms (slow, dark) to 70 ms (fast, bright). Turning it while it plays bends the pitch of the repeats. Each piece starts at an eighth note of its tempo. |
| **Intensity** | Feedback. Low: one or two repeats. Higher: long trails that darken and saturate. Past about 70% it runs away into self-oscillation. |

### SEL: Reverb
A Dattorro plate. Pad, bells, bass, signals and wind all go through it. The kick gets only a touch of it, and skips the Space echo, so it stays tight.

| Knob | What it does |
|---|---|
| **Reverb** | How much goes to the plate (and to the spring in echo modes 5 to 12). |
| **Size** | How long the plate rings, from a room to a long hall. Reverb and Size both at 90 to 100 become a nebula: a ring of minutes with a slow warble in the tail. |
| **Damp** | How dark the tail is. |
| **Predelay** | Delay before the reverb starts, up to 75 ms. |

### GLO: Setup
| Knob | What it does |
|---|---|
| **Root** | The key's root note; the scale moves with it. |
| **Tune** | A whammy bar. At 0 everything is exactly in tune. Away from 0, pad, bass and bells slide out of tune (up to 80 cents either way) and drift. Back at 0 it springs home with one small overshoot. |
| **MIDI out** | MIDI out on or off. |
| **Lights** | On: keys light the scale and unlit buttons glow dimly. Keys: only the keys light. Off: no lights. |

The top right of this page shows how much of the FM-1's time the sound takes (CPU).

## In short

| | |
|---|---|
| Keys | The scale: each key adds its note or takes it out |
| PLAY · REC · EDIT | Grow / rest · freeze · the next chord |
| HOME · ENV · ARP · LFO · SEQ · FX · SEL · GLO | The pages: Home, Pad, Bells, Bass (LFO again: Bass filter), Pulse, Space echo, Reverb, Setup; KNOB 1–4 set their values, a layer's level on KNOB 1 |
| SELECT | The previous or next page; with HOME held, the tempo |
| ALGORITHM · PRESETS | The mode · the piece (eight of them) |
| OCT− / OCT+ | The bells' octave |
| SAVE | Saves; held, puts the piece back to its recipe |

Hold any button for a second and a card says what it does.

SPACE-AMB also tells the [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) what its screen
shows, over USB: the page and its knobs, a knob's value as it turns, the piece, the chord as it moves,
and what each button did.

The [manual](https://github.com/MauriceRays/fm1-space-amb/blob/main/docs/MANUAL.md) has the rest.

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

SPACE-AMB grew from [AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal, and is built on [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp), from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments).

The reverb is Jon Dattorro's plate ("Effect Design, Part 1", JAES 1997). The tape echo is modelled on the Roland RE-201 Space Echo. The pulses are Euclidean rhythms, after Godfried Toussaint's reading of Bjorklund's algorithm. The idea of running FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/). MPL-2.0 (0.9 and earlier: GPL-3.0-only); see [LICENSING.md](LICENSING.md).

M-VAVE, FM-1, Roland and RE-201 are trademarks of their owners. SPACE-AMB is not affiliated with M-VAVE, Roland, Hügelton Instruments or Charles Vestal.
