# DROPKICK

An octaver by manners! DSP. One note in, trouble below. AU and VST3 for macOS.

## Two engines

- **DIVIDE** hears one note at a time. A filter follows the note, a counter counts its cycles, and the count drives two subs. The octave up is a rectifier: two notes at once make it splutter, which is the point.
- **POLY** hears chords. It splits the sound into 96 narrow bands and halves, quarters and doubles the phase of each, so nothing is chopped up. The octaves bloom a little behind the pick, most noticeably down low. The dry signal is never delayed, and no latency is reported.

## Controls

| | |
|---|---|
| **RANGE** | Where DIVIDE listens. BASS 28 to 420 Hz, GUITAR 70 to 1250 Hz, SYNTH 28 to 1500 Hz |
| **GRIP** | High holds the note. Low miscounts, hiccups and jumps octaves. In POLY, low makes the bands lose count now and then |
| **FOLLOW** | 100 % swells and fades with your playing. Lower holds the octaves at one level until you stop |
| **SUB 1, SUB 2** | One and two octaves down. SHAPE goes from ROUND to RUDE |
| **UP** | One octave up. WIDTH spreads only this voice, and disappears in mono |
| **KICK** | Drive and squeeze on the octaves only. The dry stays clean |
| **TONE, BITE** | Low-pass on the subs, low-pass on the octave up |
| **BOOT** | Hold it: dry out, both subs in, kicked hard. Can be automated |

## Building

GitHub Actions builds it on every push to `main`. Locally: `cmake -B build -DDROPKICK_BUILD_TESTS=ON && cmake --build build`. `DROPKICK_Test` checks the engine, `DROPKICK_Tool` renders audio and pictures of the face.

Fonts: Inter and Share Tech Mono, both under the SIL Open Font License (see `Resources`).
