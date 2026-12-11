# Kid Chameleon store package

Free-of-charge package prepared under the Sega permission reported by the
publisher. See DISTRIBUTION-NOTICE.txt. The ROM remains proprietary.

Source payload: the publisher's Downloads/Kid Chameleon (USA, Europe).zip,
entry Kid Chameleon (USA, Europe).md. Raw big-endian cartridge, 1,048,576 bytes.
SHA-256: bc08b0188fb715ae469806843a8418d4937d2098b66d04227668865b3d4d5baa

The ROM is excluded from git and the engine's source archive. To package,
restore the publisher's authorised file as content/kid-chameleon.md, then run
`python pinstant-sdk/tools/pin.py package licensed-games/kid-chameleon` from
the repository root.

Host check: booted the ROM for 900 emulated frames with repeated Start inputs,
verified nonblank rendering and deterministic save-state replay. This is a
host compatibility check, not a Pi 400 performance or full-game completion test.

The built-in ImageGen tool produced artwork/key-art.png. Exact prompt:
artwork/prompt.txt. Store assets are sized with the shared typography layout.

Version 2 replaces the plain title typography with the European Kid Chameleon
wordmark from the LaunchBox game-art archive. The transparent original and
provenance are in artwork/wordmark-original.png and artwork/WORDMARK-SOURCE.md.
Run `python tools/kid_wordmark.py` to reproduce the current logo, card, cover
and icon. The original game ROM is unchanged.
