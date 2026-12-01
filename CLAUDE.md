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
- Also done: wah (resonant lowpass, manual position + envelope auto), cabinet (4 built-in voicings + load your own IR .wav via juce::dsp::Convolution, low/high cut), stereo reverb, tuner (YIN pitch detection in Tuner.h; mutes output while open)
- Build gotcha: building DBass_StandalonePlugin.vcxproj alone only relinks; build DBass_SharedCode.vcxproj FIRST (that's where the Source code compiles), then Standalone. Verify by checking DBass.exe LastWriteTime.
- GitHub: https://github.com/bingusxz/DBass (branch main). Builds/ and JuceLibraryCode/ are gitignored; on another PC open DBass/DBass.jucer in Projucer, set global module path, save, open in VS. Git is the copy bundled with Visual Studio unless the user installed their own. Commits use a noreply identity set in the repo-local git config.
- Release/deploy: build `DBass.sln` with /p:Configuration=Release /p:Platform=x64. For a standalone exe with no VC++ runtime needed, the generated *.vcxproj (Builds\, not in git) were patched Release RuntimeLibrary MultiThreadedDLL -> MultiThreaded (re-apply after any Projucer resave, or set "Runtime Library: Use static runtime" in Projucer). Package to release\DBass-win64.zip (gitignored), then upload to a GitHub Release so it can be downloaded on other PCs.
- Also done: retro Marshall-style skin on the AMP tab (tolex, brushed gold faceplate, knurled knobs with 0/5/10 scale, jewel lamps); LEARN tab (fretboard, scales, arpeggios, PLAY lights up, single glowing spot); preset PREVIEW switch plays a synthesized demo riff through the amp when a preset is picked
- Published: GitHub release v0.1 (pre-release) with DBass-win64.zip, repo is PUBLIC. gh CLI installed and logged in as bingusxz (C:\Program Files\GitHub CLI\gh.exe). Not yet tested on the other PC or with the Scarlett.
- Where we left off (ask the user which next): (1) restyle LEARN + Tuner screens to match the retro look, (2) Neural Amp Modeler support, (3) LEARN stage 2: metronome, backing tracks/progressions, play-along trainer that listens via the tuner, (4) fix anything found on the other PC, (5) maybe a second Vox-style skin / real bass sample for preview instead of the synthesized riff
- Next: Neural Amp Modeler (NAM) support = biggest gap vs paid plugins (needs NeuralAmpModelerCore + Eigen added to the project)
- Idea from user: an all-in-one learning section (bass theory, scales, chords/arpeggios, fretboard, ear/rhythm practice, play-along backing tracks) inside the app
- Idea from user: tutorial/learning mode so they can learn bass theory, chords, lines while using the amp
