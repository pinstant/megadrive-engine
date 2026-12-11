## Console wordmark

`megadrive.png`, provided by the project owner, supplied on 6 December 2026 for this engine and console branding. Original bytes are retained as `media/wordmark-original.png`; `python tools/wordmark.py` creates the trimmed transparent listing and system logos. Console names and marks identify the emulated hardware; they remain the property of their respective owners. No endorsement is claimed. This artwork is separate from the emulator source licence.

## ROM artwork collection, December 2026

`python tools/homebrew_art.py` renders each game from its retained `artwork/layout.json`, illustration and transparent title. Cover, card, icon, hero and logo share a console-specific template; heroes carry no text. Original game artwork and wordmarks take priority when usable source artwork can be found. Missing illustrations/titles are made with the built-in ImageGen tool, with prompts retained beside the masters. Each game ships `artwork/provenance.json`, the retained inputs, layout and renderer. ROM and source licences remain separate from generated presentation artwork.

Styles: NES black label and red rule; SNES grey shell with purple accents; Mega Drive black grid and silver console header; Master System white grid; Game Gear black with three colour slashes; 32X black and yellow spine. No official approval seal is reproduced. Game Boy, Game Boy Color and Atari packages retain their already consistent published sets.

Research: upstream repositories and source archives were inspected, plus web searches for original covers and wordmarks. Author links are retained in each game's artwork provenance. Lander1 uses jmimu's original GPL cover illustration and title; Petris uses bbbbbr's CC-BY-NC-SA cartridge illustration and title; Noudar retains the BSD source logo with a generated illustration. Existing Mega Drive ImageGen scenes and the licensed Kid Chameleon artwork/wordmark are retained. Kid Chameleon remains labelled licensed rather than homebrew.
