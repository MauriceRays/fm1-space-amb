# SPACE-AMB

SPACE-AMB turns your M-VAVE FM-1 into a generative ambient machine, inspired by Brian Eno's
*Music for Airports*. Switch it on and it starts playing by itself. You'll hear breathing voices,
soft bells on tape loops of different lengths, an analogue-style bass, a dark Euclidean pulse and now and
then the signals, all through a short echo, a long tape loop and a plate reverb. This is the dark edit:
everything sits lower and duller than it did, and there are no hats. You don't perform it so much as tend
it: pick a piece and a scale, take notes out, put them back, and let it grow.

![A drawing of the FM-1 running SPACE-AMB, each control labeled with what it does. The Controls section below says the same in words](img/fm1-panel.svg "The FM-1 (a drawing), running SPACE-AMB, each control labeled")

---

## Contents

1. Install
2. Getting started
3. Controls
4. The screen
5. The garden
6. The pieces
7. The pages
8. MIDI
9. Saving
10. Troubleshooting
11. Parameters
12. Credits

---

## 1. Install

To try SPACE-AMB first, open the [SPACE-AMB emulator](https://charlesvestal.github.io/fm1-amb/emu/). It runs
the same code in your browser, with sound, and you can play it with a mouse, a touch screen or the
keyboard.

To install it, open the [web installer](https://charlesvestal.github.io/fm1-amb/install/) in Chrome
or Edge. Connect the FM-1 with a USB data cable and press Install. Don't unplug it while it's
writing. When it's done, the FM-1 restarts into SPACE-AMB.

To go back to M-VAVE's firmware, use "Back to the stock firmware" at the bottom of the same page.
Download the FM-1 V15 file from the link there, choose it and press the button. M-VAVE's own
updater, M-UPGRADE, works too.

> Installing other firmware is at your own risk. If the FM-1 ever won't start, see
> [Recovering an FM-1 that won't start](#recovering-an-fm-1-that-won-t-start).

<details><summary>Install from the command line</summary>

Download the firmware file (for example `space-amb.0.fwsc`) from the
[releases page](https://github.com/charlesvestal/fm1-amb/releases), get the SPACE-AMB source from GitHub
(`git clone --recursive https://github.com/charlesvestal/fm1-amb`), install Python 3 with
`pip3 install mido python-rtmidi`, and run:

```
python3 base/tools/fm1_install.py space-amb.0.fwsc
```

</details>

---

## 2. Getting started

SPACE-AMB starts playing as soon as you switch it on. Try this:

1. **Listen.** The first piece, Garden, is playing in D Dorian, with the pad, bells, bass and a
   dark pulse with signals in it. Turn MASTER to set the volume.
2. **Try another piece.** Turn PRESETS. Each of the eight pieces has its own key, tempo, sounds
   and amount of movement.
3. **Change the scale.** Press a key whose note is lit to take that note out of the scale, so
   nothing plays it. Press it again to bring it back. Press a key that isn't lit to add its note.
4. **Move on.** Press EDIT, and the pad moves to the next chord at the start of the next bar.
5. **Freeze.** Press REC to hold the chord and let the reverb ring on forever, while the bells and
   pulse go on above it. Press REC again to let it go.
6. **Shape a layer.** Each layer has its own button: ENV for the pad, ARP for the bells, LFO for
   the bass and SEQ for the pulse. FX opens the space, HOME the garden as a whole, and GLO the
   setup. Turn KNOB 1–4 to set the four values at the bottom of the screen. KNOB 1 is always the
   layer's level. Turn SELECT to step through the pages.
7. **Rest.** Press PLAY, and the garden stops growing while its sounds slowly fade out. Press PLAY
   again and it grows back.

Each piece keeps what you change. SPACE-AMB saves by itself while it rests, or you can press SAVE.

To find out what a button does, hold it for a second to see a card. Let go and nothing happens.

---

## 3. Controls

The drawing at the top shows every control. Here they are in more detail.

| Control | What it does |
|---|---|
| Keys | The keys are the scale, and they light up for the notes in it. Press a key to add its note or take it out. Every octave of a note is the same key. The root always stays, and the scale keeps at least three notes. |
| PLAY | Grows or rests the garden. SPACE-AMB starts growing by itself when you switch it on. When it rests, the sounds slowly fade out and the reverb rings away. PLAY is lit green while it grows. |
| REC | Freezes the chord. The reverb rings on forever, while the bells and pulse go on dry above it. Press REC again to thaw. It's lit while frozen. |
| EDIT | Moves to the next chord at the start of the next bar, or right away while resting. |
| HOME | Opens the Garden page, for the whole garden. |
| ENV · ARP · LFO · SEQ | Open the layers' pages: Pad, Bells, Bass and Pulse. Press LFO a second time for the Bass filter page. |
| FX · SEL · GLO | Open the Space echo, Reverb and Setup pages. The lit button shows which page you're on. |
| SELECT | Turns to the previous or next page. To change the tempo from any page, hold HOME and turn SELECT. |
| ALGORITHM | Picks the mode: Ionian, Dorian, Phrygian, Lydian, Mixolydian, Aeolian, or pentatonic major or minor. It loads the mode's scale. Once you change the scale with the keys, it's Custom. |
| PRESETS | Picks the piece. For the list, see [The pieces](#s6). |
| KNOB 1–4 | Set the four values on the screen. A few clicks always move one step at a time, and a quick turn speeds up, so half a turn sweeps the whole range. |
| OCT− / OCT+ | Move the bells down or up an octave, up to two either way, from any page. |
| MASTER | Sets the volume. |
| SAVE | Saves all eight pieces. Hold it for 1.5 s to put the piece back to its recipe. |

To find out what a button does, hold it for a second (any button but PLAY), and a card explains it.
A key, a knob or another button puts the card away, and letting go does nothing else.

![SAVE's card over the Pad page: SAVES ALL EIGHT PIECES. KEEP HOLDING: THE PIECE BACK TO ITS RECIPE](img/screen-help.png "SAVE's card")

---

## 4. The screen

![The screen on the Garden page: Garden, D Dorian, tempo 72; the ring with the chord Dm7 in the middle, the four level bars on the left, the pulse rings on the right; TEMPO 72, EVOLVE 40, MOTION 55, DRIFT 39s](img/screen-garden.png "The Garden page (HOME)")
![The screen on the Pad page of the piece Voices: F Aeolian, tempo 56, the chord Fm7; LEVEL 85, SWELL 70, BRIGHT 34, COLOUR Voices](img/screen-voices.png "Voices, a piece with only the sung pad and a bass")

- The top line shows the piece, its root and its mode. On the right are a slow beat light (a play
  triangle while resting), the tempo (EXT when it follows MIDI clock), a dot when there are unsaved
  changes, and the battery. Messages such as "ADDED F#" and "NEXT CHORD" show here for a moment.
- The battery shows three bars when it's full, and fewer as it runs down. At one bar or none it
  turns red, and it's time to charge. When it's plugged into a computer, it shows a lightning bolt
  instead. While it charges from a wall charger, the bars read high.
- At the top right of the garden, a thin bar fills up on the way to the next chord. While frozen,
  it says "held".
- The ring shows the twelve notes, with C at the top. Notes in the scale are green, the chord's
  notes a deeper green, and the root has an ink ring around it. The chord's name is in the middle.
- Around the ring are the four bell loops, 13, 17, 23 and 29 beats long, from the inside out. Each
  dot is a beat, and the blue ones hold a note. A playhead goes round each loop and glows when it
  rings a bell.
- On the left are the four layers' levels as they sound: pad (green), bells (blue), bass (olive)
  and pulse (dark).
- On the right are the three pulse rings: the thump (16 steps), the hollow resonances (12) and the transmissions
  (7). The hits fade while the pulse sits a few bars out.
- At the bottom are the page's name and seven dots, one for each page, then its four values, one
  for each knob. Each value has a dial (or, for a switch, its positions). The one you're turning
  lights up.

![The Space echo page with RATE lit as it turns](img/screen-turning.png "Turning Rate on the Space echo page")

---

## 5. The garden

SPACE-AMB grows four layers from one scale and one chord.

- The **pad** is four breathing voices, kept low (A2 to C5), with a sub-octave under the lowest one. Each one swells in, hangs and fades on its own cycle. The
  cycles have different lengths, around 11 to 19 seconds at first, like the tape loops of "2/1".
  Each voice takes its note of the chord as it starts, so the chord forms and dissolves instead of
  sitting still. The pad can be a filtered Rhodes that blooms brighter as it swells, or sung voices.
  Every so often (set by **Drift**), the chord moves to another one in the scale. Voices on notes
  the new chord shares hold to the end of their breath. The others fade out and breathe in again on
  their new notes.
- The **bells** are FM bells an octave lower than before, struck softly like a piano slowed to half speed,
  and muffled: each strike is low-passed, and the filter closes as the bell dies. Four tape loops play
  them, 13, 17, 23 and 29 beats long. Each loop holds a few notes, so the loops slide against each
  other and the melody never quite repeats. Each loop has its own shade of bell, and now and then a
  note rings with its octave.
- The **bass** plays the chord's root, low and soft, and sometimes leans on the fifth. Like an analogue mono synth with its glide at zero, it steps from note to note (no slides) and the filter re-plucks as it does.
- The **pulse** is just the dark thump, tuned low to the chord's root, on its own, so it keeps everything together. Its
  neighbours live under **Signal**, and none of them is struck: each swells in softly and dissolves into the echo and the plate.
  The **sub-pulses** from v0.1.9 are still there (Signal 50 to 100), riding the 12-step ring: a muffled pulse wave on a chord tone, its filter closing as it dies, the echo repeating it darker each time. Below 50 the ring plays hollow resonances and deep sub pulses instead. A **transmission** is a soft FM tone on a chord tone, its spectrum blooming and falling as it goes, its pitch wandering and
  its level fluttering, like a signal from a distant satellite; now and then a **shimmer**, higher and glassier. A **hollow
  resonance** is the body of something enormous struck very far away, and now and then a deep **sub pulse**. Each plays its own
  Euclidean pattern, over 12 and 7 sixteenths, so they make polyrhythms, often a little late and off the grid. The patterns slowly turn,
  and gain or lose a hit. There are no hats.

Then comes the space, after Eno's chain for *Discreet Music*: a short tape echo, a long tape loop
and a plate reverb, all dulled so that every repeat comes back darker. With **Signal** up, the tape also
dissolves now and then: for a second or three its repeats darken, fall away or swell, and the plate
rings what is left. The tape loop is up to 5.6 seconds long and has two heads, and each repeat
comes back darker and thinner. The space is most of what you hear. The echo is stereo, and it
changes as it goes. With **Motion** up, its two heads wander across the stereo field and the
repeats fall in changing patterns. Now and then the second head slides to another part of the
loop, bending the repeats a little as it goes.

Two things move over it all:

- A slow tide takes a few minutes to swing between sparse and full. Sparse means fewer bells, a
  darker pad, a quieter pulse and more reverb. **Motion** sets how far it swings, and how far the
  smaller things wander: pitch, pan, the vowel and the echo's heads.
- With **Evolve** up, the layers take rests. The pulse sits out two to four bars, the bass skips
  a chord, or a bell loop goes quiet for one time round.

---

## 6. The pieces

Turn PRESETS to choose one of eight pieces. Each piece is a recipe for the whole garden: the
layers, the sounds, the tempo, key and mode, how busy it is and how far it moves. Each one
remembers how you left it. To put the piece you're on back to its recipe, hold SAVE for 1.5 s.
Tune, MIDI out and Lights are shared by all the pieces.

| Piece | What it is |
|---|---|
| **Garden** | D Dorian, 72: everything, gently. Rhodes. |
| **Departures** | C# Aeolian, 60: soft, slowed-piano bells over a quiet, dark Rhodes, as "1/1". |
| **Voices** | F Aeolian, 56: only the sung voices on unequal loops and a low bass, as "2/1". |
| **Afternoon** | G Aeolian, 78: a muffled Rhodes, busier bells, a light pulse. |
| **Night Bus** | A Phrygian, 92: the pulse and signals forward, dull metallic bells, short echoes. |
| **Shoreline** | E pentatonic minor, 60: dark, round bells lost in long echoes, as "2/2". |
| **Glass** | Eb pentatonic minor, 70: the clangiest bells, dulled, dense. |
| **Tides** | Bb Aeolian, 66: sung voices, the most changeable (Evolve and Motion high). |

---

## 7. The pages

Each layer has its own page and its own button, with four values on KNOB 1–4. KNOB 1 is always
the layer's level. Turn SELECT to step through the pages in this order.

### HOME: Garden

![The Garden page: TEMPO 72, EVOLVE 40, MOTION 55, DRIFT 39s](img/screen-garden.png "The Garden page")

- **Tempo** goes from 1 to 180 (1 is a garden nearly still; house, techno and drum & bass live between about 120 and 175). You can also hold HOME and turn SELECT from any page.
- **Evolve** sets how restless the garden is. At 0, the loops repeat exactly. Turn it up, and now
  and then a bell note changes or moves as its loop comes round, the pulse patterns turn and gain
  or lose a hit, and the layers take rests.
- **Motion** sets how far the tide swings, and how much the pitch, pan, vowel and echo wander. At
  0, the echo stays put, with one head left and one right.
- **Drift** sets how long a chord lasts before the pad moves on, from 20 seconds to 5 minutes,
  each time a little more or less. Press EDIT to move on now.

### ENV: Pad

![The Pad page: LEVEL 60, SWELL 65, BRIGHT 18, COLOUR Rhodes](img/screen-pad.png "The Pad page")

- **Level** sets the pad's volume.
- **Swell** sets how long the voices breathe, from a few seconds to about half a minute.
- **Bright** opens the pad's filter and brightens the Rhodes. With Voices, it also moves the vowel
  from "oo" to "eh".
- **Colour** picks Rhodes or Voices. Each piece keeps its own.

### ARP: Bells

![The Bells page: LEVEL 55, DENSITY 38, TONE 20, OCTAVE 0](img/screen-bells.png "The Bells page")

- **Level** sets the bells' volume.
- **Density** sets how many notes each loop holds, from none at 0 to five at the top. You'll hear
  the change as each loop comes round.
- **Tone** goes from round and softly struck to a long metallic clang.
- **Octave** moves the bells up to two octaves down or up. OCT− and OCT+ do the same.

### LFO: Bass

![The Bass page: LEVEL 52, OCTAVE 0, ATTACK 12ms, FIFTH 35](img/screen-bass.png "The Bass page")

The bass is a small analogue mono synth, after the Moog Minitaur: a saw, a pulse a few cents above it and a sub-octave
sine, through a four-pole ladder filter. It plays the chord's root in long notes, now and then its fifth or the octave
above. It follows the pad: when the chord changes, the bass keeps its note until the pad's old notes have gone (about
a second), then slides to the new root. A slide always takes the same time and lands exactly on the note, so it is in
tune with the pad and the bells.

- **Level** sets the bass's volume.
- **Octave** puts the bass one octave down, at home, or one octave up.
- **Attack** sets how the bass swells in, from 6 ms (a pluck) to about 6 seconds (a slow swell), and the filter opens with it. There is no glide. With a short Attack (up to about 60 ms) a new note is a step in pitch, like an analogue mono synth, and the filter plucks again. With a longer Attack each new note (a new chord, the fifth, the octave) first dips away in about 40 ms and then swells in from nothing, so you choose between a mono-synth bass and a fade-in bass.
- **Fifth** sets how often the bass leans on the fifth, halfway through a chord and now and then at a bar.

Press **LFO** again for the filter page:

- **Cutoff** opens and closes the filter.
- **Reso** is the filter's resonance, up to a singing edge.
- **Drive** pushes the oscillators into the filter, from clean to growling.
- **Sweep** sets how far each new note opens the filter, and how slowly it closes again.

With Motion up, the cutoff drifts by itself.

### SEQ: Pulse

![The Pulse page: LEVEL 48, HITS 50, TEXTURE 20%, SIGNAL 45](img/screen-pulse.png "The Pulse page")

- **Level** sets the pulse's volume, and the texture's.
- **Hits** sets how many beats the thump plays, and only the thump. At 0, the kick is silent.
- **Texture** (where Swing was) adds a weather to the pulse, in zones along the knob. Up to 40% it's only the cosmic wind: a soft, dark shhhh that swells in over one to three seconds and fades out over three to six, never on the beat, with its cutoff drifting slowly; higher up, two gusts overlap and breathe against each other. From 40% to 60% the wind and the bullroarer collide, one fading out as the other comes in. From 60% to about 85% it's only the bullroarer: a low whirring tone on the chord's root, swung round the room, faster and higher in the middle. It comes by the clock, not the beat, irregularly, from about every 50 seconds at 40% to every 15 or so near 85%. From 90% to 100% it's only the **cosmic gong**: an enormous, inharmonic gong in the sub-bass on the chord's root that is never struck: it swells in from nothing over a second or two, its crowded upper partials beating against each other and blooming over several more, sagging slightly flat as it rings for the better part of a minute, with slow waves swelling through it and a rumble underneath, all drowned in the echo and the plate. The next one comes after it has rung out. At 0, there's none of it (a sound already in the air fades out).
- **Signal** (it was Glitch) is two knobs in one. From 0 to 50 it brings in the **signals**, from nothing to all of them: the
  transmissions, shimmers, hollow resonances and sub pulses. From 50 to 100 the signals give way to the **sub-pulses** of
  v0.1.9, again from nothing to all of them: a muffled pulse wave on the chord's root, fifth or octave, its filter closing as it
  dies, repeated darker by the echo and the reverb. All of it goes through the Space Echo and the reverb like the pad, the bells and the bass, so the Echo and
  Reverb pages shape it. Signal also sets how often the echo dissolves: now and then its return darkens, falls away or swells for a
  second or three. At 0, none of it, just the thump.

### FX: Space echo

![The Space echo page: ECHO 50, MODE 11 123R, RATE 415ms, INTENSITY 62%](img/screen-space.png "The Space echo page")

The echo is a Roland RE-201 Space Echo: a loop of tape with three playback heads, one after another along it, so
that their delays are in the ratio 1 : 2 : 3.

- **Echo** is the echo volume: how much of the heads is mixed in. At 0, the echo is silent (the tape still records).
- **Mode** is the 12-position mode selector. It shows the position, then the heads that play (R means the spring
  reverb is on too):

  | Mode | Heads | Spring |
  |---|---|---|
  | 1, 2, 3 | head 1, head 2, head 3 | off |
  | 4 | heads 2 and 3 (galloping) | off |
  | 5, 6, 7 | head 1, head 2, head 3 | on |
  | 8 | heads 1 and 2 | on |
  | 9 | heads 1 and 3 | on |
  | 10 | heads 2 and 3 | on |
  | 11 | heads 1, 2 and 3 | on |
  | 12 | none: the spring reverb alone | on |

  The spring's level is the Reverb page's Reverb.
- **Rate** is the repeat rate: the tape's speed, shown as head 1's delay (from 600 ms, slow and dark, to 70 ms,
  fast and bright). Head 3 is three times later. Turning it while it plays bends the pitch of the repeats, as a real tape
  does. Each piece has it set to an eighth note at its tempo.
- **Intensity** is the feedback. Low gives one or two repeats, higher long trails that darken and saturate each time
  round, and past about 70% the echo runs away into self-oscillation: a howl that only the tape's saturation holds down.

### SEL: Reverb

The plate reverb has its own page now.

- **Reverb** sets how much goes to the plate (and to the spring in the Space echo's modes 5 to 12).
- **Size** sets how long the plate rings, from a room to a long hall. Every layer goes through the plate: pad, bells, bass (without its lowest octave), the signals and the wind; the kick gets only a touch of it and skips the Space echo. Push Reverb and Size both to the top (from 90, all the way at 100) and it becomes a nebula: a ring of minutes, a slow warble in the tail, the dry sound sinking into a wider, louder cloud.
- **Damp** sets how dark the tail is.
- **Predelay** delays the start of the reverb, up to 75 ms.

### GLO: Setup

![The Setup page: ROOT D, TUNE 0, MIDI OUT On, LIGHTS On](img/screen-setup.png "The Setup page")

- **Root** sets the key's root note, and the scale moves with it.
- **Tune** is a whammy bar, after Kevin Shields' tremolo arm. At 0 everything is exactly in tune. Turn it away from 0 and the pitch of everything (pad, bass and bells, even a bell still ringing) slides out of tune, by up to 80 cents at either end, and starts to drift, each voice a little differently. Put it back at 0 and the pitch springs home with one small overshoot and settles exactly in tune.
- **MIDI out** turns MIDI out on or off.
- **Lights** has three settings. With On, the keys light the scale, and the unlit buttons glow
  dimly so you can find them on the black FM-1. With Keys, only the keys light. Off turns the
  lights off.

The top right of this page shows how much of the FM-1's time the sound takes (CPU).

---

## 8. MIDI

MIDI comes in over USB and the TRS jack, and goes out over USB.

- A note on channel 1 adds its note to the scale or takes it out, like a key.
- When MIDI clock comes in, SPACE-AMB follows its beat, and start and stop start and stop the garden.
  The screen shows EXT for the tempo.
- MIDI out is on by default. The pad plays on channel 1, the bells on 2, the bass on 3 and the
  pulse on 10. When SPACE-AMB runs on its own tempo, it also sends clock, start and stop. Turning MIDI
  out off sends all notes off.

### Screen reader

SPACE-AMB can tell a screen reader what its screen shows. Connect the FM-1 by USB, open
[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge, and click
Connect. It reads out the page you're on and its knobs, a knob's value as you turn it, the piece
and its key, the notes you add or take out, help cards, every message, and the chord each time
the garden moves on. It says them in words, such as "E flat pentatonic minor" rather than
"Eb Pent min".

The page can speak with its own voice, or pass everything to your own screen reader (VoiceOver,
NVDA, JAWS or TalkBack). Press W to hear the whole screen again: the page, the piece, the battery,
the chord and the scale. The FM-1 stays quiet until the page connects, so a DAW on the same cable
never sees it.

---

## 9. Saving

SPACE-AMB keeps all eight pieces in the FM-1's memory, each as you left it: the knobs, the scale,
the tempo, the pad's sound and the bells' octave, plus Tune, MIDI out and Lights.

- SPACE-AMB saves by itself a few seconds after a change, but only while it rests. Writing to the
  memory interrupts the sound for a moment, so it never saves while the garden grows. A dot at the
  top of the screen means there are unsaved changes.
- Press SAVE to save now, whether it's playing or not.
- Hold SAVE for 1.5 s to put the piece back to its recipe. That isn't saved until the next save,
  so if you switch off before then, your version comes back.

---

## 10. Troubleshooting

To put the FM-1 in update mode, hold REC while you switch it on. If you installed m-bootloader
with the web installer, the installer can reach the FM-1 from there, and holding PLAY instead
opens m-bootloader's recovery menu. Without m-bootloader, REC starts the chip's own update mode,
which only the rescue below can reach.

If a button or knob does the wrong thing, calibrate the panel. Hold OCT− and OCT+ while you switch
the FM-1 on, and the screen asks you to press each button and turn each knob in turn.

If SPACE-AMB crashes, it shows a red CRASH screen and restarts by itself a few seconds later. The next
start shows RESTARTED AFTER A CRASH and an address (PC ...) for a moment. If you report the
problem, include that address and what you were doing.

If SPACE-AMB crashes twice in a row while starting, it starts in SAFE MODE instead. There's no sound,
but USB works, so the web installer can reach it. Reinstall SPACE-AMB, or put the stock firmware back
from the same page. Press PLAY to try starting SPACE-AMB normally again. If even safe mode fails twice,
the FM-1 drops into the chip's own update mode, and only the rescue below can reach it.

### Recovering an FM-1 that won't start

An FM-1 in the chip's own update mode shows a blank screen, and neither the web installer nor
M-VAVE's updater can see it. A script can put M-VAVE's firmware back, on a Mac, with the USB cable
you already have.

Open Terminal, paste this line and press Return:

```
bash -c "$(curl -fsSL https://raw.githubusercontent.com/hugelton/felucca-bsp/main/tools/fm1_rescue.sh)"
```

1. If a window asks to install the command line developer tools, click Install. When it has
   finished, paste the line again.
2. If it asks for a password, type your Mac password (nothing shows as you type) and press Return.
3. When it says it's waiting, plug the FM-1 in and switch it on. If it starts normally instead,
   switch it off, then hold REC while you switch it back on. The script catches it, checks the chip,
   saves a backup of the FM-1's memory in the `fm1-rescue` folder in your home folder, and asks
   before it writes anything.
4. Type **yes** and press Return. Don't unplug anything until it says it's restarting the FM-1.
   The FM-1 then starts into its original firmware, and you can install SPACE-AMB again from there.

The script downloads M-VAVE's FM-1 firmware (V16 and V15) and JieLi's flash loader, and checks them
against known fingerprints. It writes only the firmware area of the memory, never the bootloader or
the FM-1's own settings, and checks everything it writes. Running it again is always safe. If it
fails, copy everything in the Terminal window and
[open an issue](https://github.com/charlesvestal/fm1-amb/issues). If the FM-1 never shows up at all,
Felucca's [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) (a small RP2040 board
wired to the USB lines) can still reach it.

---

## 11. Parameters

The defaults are Garden's; each piece has its own.

| Page | Value | Range | Garden |
|---|---|---|---|
| Garden | Tempo | 1–180 | 72 |
| Garden | Evolve | 0–100 | 40 |
| Garden | Motion | 0–100 | 55 |
| Garden | Drift | 20 s – 5:00 | 25 (about 40 s) |
| Pad | Level | 0–100 | 60 |
| Pad | Swell | 0–100 | 65 |
| Pad | Bright | 0–100 | 18 |
| Pad | Colour | Rhodes, Voices | Rhodes |
| Bells | Level | 0–100 | 55 |
| Bells | Density | 0–100 (0 to 5 notes a loop) | 38 |
| Bells | Tone | 0–100 | 20 |
| Bells | Octave | −2 – +2 | 0 |
| Bass | Level | 0–100 | 52 |
| Bass | Octave | −1 – +1 | 0 |
| Bass | Attack | 0–100 (6 ms – 6 s) | 10 |
| Bass | Fifth | 0–100 | 35 |
| Pulse | Level | 0–100 | 48 |
| Pulse | Hits | 0–100 | 50 |
| Pulse | Texture | 0–100 | 20 |
| Pulse | Signal | 0–100 | 45 |
| Space | Echo | 0–100 | 50 |
| Space echo | Mode | 1–12 | 11 |
| Space echo | Rate | 600 ms – 70 ms | per piece |
| Space echo | Intensity | 0–100 | 62 |
| Reverb | Reverb | 0–100 | 70 |
| Reverb | Size | 0–100 | 85 |
| Reverb | Damp | 0–100 | per piece |
| Reverb | Predelay | 0–75 ms | per piece |
| Bass filter | Cutoff, Reso, Drive, Sweep | 0–100 | per piece |
| Setup | Root | C – B | D |
| Setup | Tune | −50 – +50 cents | 0 |
| Setup | MIDI out | Off, On | On |
| Setup | Lights | Off, On, Keys | On |
| ALGORITHM | Mode | 8 modes, or Custom | Dorian |

---

## 12. Credits

SPACE-AMB is free software under the Mozilla Public License 2.0. If you share a changed version,
share the source of the files you changed too.

- The idea comes from Brian Eno's generative music: *Music for Airports*' tape loops of unequal
  length, and the echo and tape-delay chain of *Discreet Music*.
- The reverb is Jon Dattorro's plate ("Effect Design, Part 1", JAES 1997), by way of
  [FoMni-1](https://charlesvestal.github.io/fm1-fomni/).
- The Euclidean rhythms are Godfried Toussaint's reading of Bjorklund's algorithm.
- The platform (hardware layer, USB, update loader, installer and storage) is
  [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp),
  from **Felucca** by Leo Kuroshita, Hügelton Instruments.
- The idea of running FM-1 firmware in the browser comes from [Groove OS](https://www.groove-os.com/).
- The fonts are Barlow Semi Condensed and Terminus (SIL Open Font License).

M-VAVE and FM-1 are trademarks of their owners. SPACE-AMB is not affiliated with M-VAVE, Brian Eno or
Hügelton Instruments.
