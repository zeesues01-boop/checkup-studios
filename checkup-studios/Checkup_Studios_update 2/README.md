# Checkup Studios

A pattern-based music studio: channel rack, piano roll, playlist, mixer, 20 built-in "cu" plugins,
VST3 hosting and FL Studio .flp / .fst import.

## Get the app

### No tools to install (GitHub builds it)
1. Make a free GitHub account and a new repository.
2. Upload everything in this folder, including the `.github` folder
   (GitHub Desktop is the easiest way, because web upload can miss hidden folders).
3. Open the **Actions** tab, pick **Build Checkup Studios**, wait for it to finish.
4. Download **CheckupStudios-Windows** (or macOS) from the bottom of that run.

### Build on your own Windows PC
Install Visual Studio 2022 Community ("Desktop development with C++"), CMake and Git, then in this folder:

    cmake -S . -B build
    cmake --build build --config Release

The app is in `build/CheckupStudios_artefacts/Release/`.
(macOS: Xcode + CMake, same commands. Linux: install the JUCE dependencies, same commands.)

## Running it
- **Windows 10/11 (64-bit):** run `Checkup Studios.exe`. If SmartScreen appears, choose More info, then Run anyway.
- **macOS 11 or newer (Apple Silicon and Intel):** unzip, drag the app to Applications and open it. macOS blocks
  apps that are not notarized by Apple: after the first try, go to System Settings > Privacy & Security and
  choose Open Anyway. On a Mac, use Cmd where this page says Ctrl.

## Using it
| Action | How |
|---|---|
| Play / stop | Space |
| Panels without F-keys | Ctrl+1 to 4 (Cmd on Mac) |
| Pattern / song mode | L, or the PAT/SONG button |
| Playlist, Rack, Piano roll, Mixer | F5, F6, F7, F9 |
| Steps | left-drag to paint, right-drag to erase |
| Piano roll | click to add, drag to move, drag right edge to resize, right-click to delete |
| Piano roll for a channel | right-click the channel name |
| Zoom | Ctrl + mouse wheel |
| Playlist | click to place the current pattern, right-click to delete, drop audio files on it |
| Add effect | click an empty mixer slot (right-click a slot to change or remove) |
| Route a channel | drag the number beside its name up or down |
| Open / save / undo | Ctrl+O, Ctrl+S, Ctrl+Z (undo covers notes and clips) |

## Recording
1. **Options > Audio interface** - pick your interface, tick the input your mic is plugged into, and pick your output.
2. Press the red button (or R). Press Stop or Space to finish.
3. The take appears on a free playlist track. Files are kept in Documents/Checkup Studios/Recordings.

Recording switches to song mode. To record over a beat, place its pattern in the playlist first.
"Hear my input" plays your input back: use headphones to avoid feedback. ASIO drivers are not supported.

## Drum kits
Open the **Files** tab, press **Add drum kit folder** (or drag a folder onto the window). Unzip kits first.
Click a sound to hear it, double-click to add it as a channel, right-click for more options.

## Plugins
Instruments: cuSampler, cuSynth, cuBass, cuFM, cuOrgan.
Effects: cuEQ, cuDelay, cuReverb, cuCompressor, cuLimiter, cuGate, cuFilter, cuChorus, cuFlanger,
cuPhaser, cuTremolo, cuDistortion, cuBitcrusher, cuStereo, cuGain.

VST3: plugins in the standard VST3 folder are found with **Options > Scan for VST3 plugins now**. For plugins elsewhere, use
**Options > Add a plugin folder**, or drag a .vst3 onto the window. Only install plugins you trust.
If a plugin crashes the scan, reopen the app and it will be skipped.

## FL Studio files
Drag a .flp or .fst onto the window.
- Converted: tempo, channels, volume/pan/routing, samples (if found), patterns and notes,
  the first playlist arrangement, mixer insert names.
- FL's own plugins cannot run outside FL Studio; they are swapped for the closest cu plugin at default settings.
- VST3 plugins are loaded if you have them installed, at default settings.
- Not converted: automation, layer channels, FL knob settings, mixer levels and sends.
- For samples, put the files in the same folder as the .flp (or one folder below).
- Your .flp is never modified; save as a .cup project.

Built with JUCE (see juce.com for its licence terms if you distribute the app).
