# Bass amp project

## Goal
Build my own free software bass amp for Windows, with a retro amp look
(real-looking knobs, glowing VU meter). Everything customizable, plus
saveable presets. Bass-focused.

## My setup
- Windows, Focusrite Scarlett Solo (bass in on Inst, ASIO driver)
- Want low latency (around 5 ms), so a native app, not Electron
- Tools: Visual Studio Community 2022 (C++ workload), JUCE in C:\JUCE,
  ASIO SDK in C:\SDKs\asiosdk, VS Code for editing

## Tech plan
- JUCE (C++) Audio Plug-In template (not Audio Application), project name BassAmp
- Plugin formats: Standalone + VST3
- Modules: defaults plus juce_dsp (filters, compressor, reverb, oversampling, convolution)
- JUCE global modules path: C:\JUCE\modules
- Enable JUCE_ASIO in juce_audio_devices
- Add C:\SDKs\asiosdk\common to header search paths

## Signal chain (in order)
1. Input gain + noise gate
2. Compressor
3. Wah
4. Preamp/drive (tube-style, with oversampling)
5. Tone stack: bass, mid, treble + sweepable mid
6. Cabinet simulation (IR loader)
7. Reverb (spring/room)
8. Master volume + limiter
Also: built-in tuner. Later idea: Neural Amp Modeler support.

## Default presets (my usual playing)
1. Money for Nothing (punchy, mid-forward, slight crunch)
2. Motown (warm, round, flat-wound thump)
3. Rock grit (driven, aggressive)
4. Clean slap (bright, scooped mids)
5. Early Beatles (soft, round, woody, light compression)
6. Later Beatles (punchy, clear, forward mids)
7. Eagles (clean, warm, smooth, gentle compression)
8. Metallica (heavy drive, tight lows, wah)
Presets are tone approximations, all tweakable, users can save their own.

## Status
- Setup done: Visual Studio, JUCE, ASIO SDK downloaded
- Projucer project created (name DBass, JUCE 9.0.6, Visual Studio 2026 exporter, Plug-In Basic template, Standalone + VST3, juce_dsp added, JUCE_ASIO enabled)
- Empty window builds and runs in Visual Studio (Debug x64)
- Source in DBass\Source: PluginProcessor (APVTS params, mono chain on ch 0 copied to all outs) and PluginEditor (3 gold knobs on brown panel)
- Done in code: input gain, noise gate (custom SimpleGate), master volume, limiter (-1 dB)
- Scarlett is at the office; ASIO driver test pending until it's back (JUCE_ASIO enabled, builds fine)
- Also done: compressor, oversampled tube-style drive + blend, tone stack (bass/mid/treble + sweepable mid), per-module power switches, 22 factory presets in groups (Classic Rock, Soul & Funk, Rock & Metal) + user presets saved to Documents\DBass\Presets, LED in/out meters, glowing VU
- UI direction: modern dark module-card layout (Neural DSP-style, not skeuomorphic); amber accent; user wants to beat paid plugins (tired of buying them)
- Claude can compile from the terminal: MSBuild at C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe on DBass\Builds\VisualStudio2026\DBass_StandalonePlugin.vcxproj (/p:Configuration=Debug /p:Platform=x64). The app must be closed first or the .pdb is locked.
- Next: wah, cabinet IR loader, reverb, tuner, then Neural Amp Modeler support (the biggest gap vs paid plugins is amp/cab modeling)
- Later: put the project on GitHub so it can be built on the work PC (JUCE + ASIO SDK paths differ per machine)
