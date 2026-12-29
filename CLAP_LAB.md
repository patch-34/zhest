# ZHEST Lab · Dying Voices

Experimental CLAP instrument for macOS 12+ (Intel and Apple Silicon).
The plug-in ID is `com.patch34.zhest.lab`. It installs alongside P34 ZHEST AU and VST3.
All three cases and the original controls are available.

## Listen in REAPER

Open [P34_ZHEST_Dying_Voices.RPP](Lab/P34_ZHEST_Dying_Voices.RPP).
Add **CLAPi P34 ZHEST Lab** to its single track. Leave Voices on Poly.
The project contains a four-note chord starting at 1 s. It has no embedded plug-in state.

| Recharge button | Time left | Use |
| --- | ---: | --- |
| Shift + click | 18 s | Jump to the last 10% before starting playback |
| Option + click | 54 s | Listen from the onset of pitch drift |
| Click | 180 s | Recharge while holding the chord |

On Board use the yellow button below the LED. On Radio use the small black button to the right of the meter. On Tape use the small black button below the red one.

1. Shift-click recharge and play from the start. Let the battery run out at 19 s.
2. Stop, rewind and Shift-click again. This time click recharge at the **RECHARGE HERE** marker (16 s). Keep the chord held. Listen for the return of the missing notes.
3. Repeat with a different voicing or change the order of the notes. The first contact usually lasts the longest.

## Design

One three-minute battery powers up to 16 voices. Active envelopes, including release tails, use a single charge tick per output frame. Idle time costs nothing. Contact failures can mute a sounding envelope while it still draws power. The charge is saved with the plug-in state. At zero all voice state is cleared and a fresh note-on is needed after recharge.

Below 30% a shared pitch drift combines with a separate contact model on each voice. Four contact profiles cycle in note-on order. Key and note serial vary the local oscillations. Some contacts chatter, some quantize the signal or drop an octave. The notes fade out at different thresholds. Recharging before cutoff restores each held voice over its own short ramp. Released notes do not restart.

The instrument runs this model internally using standard MIDI. The host does not need to send CLAP per-note modulation. No external per-note modulation mapping is implemented here.

## Build and test

From the repository root on macOS with CMake 3.22+, Git and Apple command line tools, run the following commands. The first configure downloads pinned JUCE and clap-juce-extensions sources.

```sh
cmake -S Native/Lab -B build-lab -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_OSX_ARCHITECTURES='x86_64;arm64'
cmake --build build-lab -j 3 --target ZhestLab_CLAP
bash Native/Lab/Package.sh
```

Use either the test installer in `dist` or extract the manual ZIP to `~/Library/Audio/Plug-Ins/CLAP/`. The local test package has no Developer ID signature or Apple notarization.

To run the standalone DSP checks and render the comparison without a host, use a C++17 compiler.

```sh
c++ -std=c++17 -O2 Native/Lab/Test.cpp -o lab-test
./lab-test comparison.f32
ffmpeg -f f32le -ar 48000 -ac 1 -i comparison.f32 -c:a pcm_s24le comparison.wav
```

The two 18 s takes use the same chord and start at 10% charge. The original engine comes first and Lab follows. Both recharge at 15 s into the take. The [macOS workflow](.github/workflows/zhest-clap-lab.yml) also includes a minimal CLAP host test.
