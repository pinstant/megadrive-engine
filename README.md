# Mega Drive Engine for Pinstant

An experimental bare-metal Pi 400 cartridge engine using ClownMDEmu.
Supports raw big-endian `.bin`, `.md` and `.gen` cartridges up to 4 MiB,
NTSC and PAL pacing, two six-button controllers, FM/PSG stereo audio,
battery SRAM and four compressed save-state slots in the system overlay.
Sega CD, 32X, interleaved SMD and archive files are unsupported.

Keyboard player one: arrows; Z/X/C = A/B/C; A/S/D = X/Y/Z;
Enter = Start; right Shift = Mode. Gamepads: X/A/B = A/B/C;
LB/Y/RB = X/Y/Z; Start and Back = Start and Mode. D-pad or left stick
moves. Connect a second pad for player two. Home remains the system menu.

Build from the project root with Python 3.8+, LLVM/Clang 15+, and zstandard:

```
python tools/bundle_source.py
python pinstant-sdk/tools/pin.py doctor
python pinstant-sdk/tools/pin.py package .
```

The engine package contains complete Corresponding Source in
`source/engine-source.zip`, including the SDK, upstream core and dependencies,
project changes, build scripts, licences and the finished store art.
Unpack that ZIP and run the commands above to rebuild. No upstream checkout
or private repository access is needed. The engine is AGPL-3.0-or-later.
Copyright (c) 2026 Pinstant contributors for the Pinstant adapter; upstream notices remain
in their source files. See THIRD_PARTY.md.

`python host/check.py` builds the same emulator adapter as a native host
executable and boots six MIT homebrew ROMs, checks frame dimensions, audio
sample counts and deterministic save-state restore, then renders actual
screens. Requires a host C compiler (`clang`; MSVC on Windows).
`python tools/art.py` fits the original ImageGen illustrations in `artwork/`
to all store formats and adds title typography (Pillow and a monospace font
required). Exact prompts are recorded in `artwork/prompts.json`.

The six game packages under `games/` contain Luis Montes's homebrew release
`build-27`. ROM-PROVENANCE.json records sources and SHA-256 hashes.
Each package includes the MIT notices for the games and SGDK runtime.
They remain separate works from the AGPL emulator.

Validation is on the development host. Console speed, HDMI output, physical
controllers, system overlay and suspension require Pi 400 acceptance testing.
Audio uses a simple per-frame nearest-sample conversion; it is not a
band-limited resampler. Queue saturation drops samples to keep input responsive.
Save states are specific to this engine build and ROM; battery.sav is raw SRAM.

SDK ISSUE: SDK 1.0.0's inttypes.h lacks least/fast PRI macros. The project
adds them through src/inttypes_compat.h using Clang's target type macros.
The vendored SDK itself is unchanged.
