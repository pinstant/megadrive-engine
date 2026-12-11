# Redistribution notices and pinned inputs

- ClownMDEmu: https://github.com/Clownacy/clownmdemu-core,
  commit f6af78d392f0068f4fb5ac066a7df0c1fb081e48, AGPL-3.0-or-later.
- clown68000: d1fc5e36e47cf2e288d8eda4e82a1e500e8a0f92.
- clownz80: 8217d3ff41dc180e10d38f9902ff13ba71000d61.
- clowncommon: db1bb0cfd4399e734687dd95b16183301bba828f.
  See the accompanying original licence files in licenses/ and source trees.
  No proprietary console BIOS is required. The upstream embedded CD boot
  stub is Clownacy's replacement, not Sega firmware; CD support is disabled.
- Pinstant SDK 1.0.0: MIT, vendored from the Pintube project SDK inspected
  in SDK-REQUEST.md (source commit 2ecf90423066343630deb81c1c6f4167321e3fb3).
  SDK THIRD_PARTY.md documents its additional components.
- Six ROMs: Luis Montes, MIT, https://github.com/monteslu/retro-homebrew-games,
  release build-27, source eb7dc3044f9d2f76047f3b3573971bf86575ca52.
  Repository README explicitly licenses all games under MIT unless overridden;
  no game-specific override or external art/music was found. Graphics are
  defined programmatically in the game source. Each ROM package carries the
  game's MIT notice and SGDK's MIT runtime notice. No commercial ROMs included.
- Store identity, version 2: original illustrations generated with the built-in
  ImageGen tool. Masters and exact prompts are in artwork/. These are cover
  illustrations, not gameplay screenshots. tools/imagegen_art.py fits the
  originals to store sizes and adds title typography. No official Sega logo,
  product photography or third-party character art is used. Game package
  illustrations are distributed under the package's MIT licence; engine art
  accompanies the AGPL source package.
