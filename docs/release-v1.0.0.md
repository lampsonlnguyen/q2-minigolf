## Mini Golf 1.0.0

First full release of the native Mini Golf recreation for Q2 Pod: all three courses (Tiki, Egypt, Sideshow), 54 holes, Single Player with unlocks, Pass 'n Play, Practice, saves and statistics, original music and effects.

### Changes
- Course scenery now lines up with the background: placed sprites (rivers, waterfalls, torches, palms, animals) were drawn upside down.
- The Tiki windmills' sails are solid and rotate with the original animation, blocking or knocking the ball.
- The app id is now `minigolf` (`.minigolf/q2-minigolf`), matching the repository name for Q2 Pod's App Store.

### Install
Extract `q2-minigolf.zip` to the SD card root. Prepare the original resources from your own `Mini Golf 1.0.ipg` on a desktop with `tools/import_ipg.py` (and optionally `tools/prepare_audio.py`, which needs FFmpeg), then copy the `assets` folder to `.minigolf/assets`. Upgrading from a development build: move `assets` and `state.dat` from `.mini-golf` to `.minigolf`.

### Validation
Host unit and sanitizer suites, the 54-hole original-asset checks, and a brute-force shot search that completed every hole through the game's own physics. The MIPS build is checked by CI. Not yet tested on physical Q2 hardware; physics is reconstructed, not recovered from the original executable.

No original game resources are included.
