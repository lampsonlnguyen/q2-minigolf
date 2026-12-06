# Q2 Mini Golf

Native C recreation of the iPod game *Mini Golf* (EA, 2006) for Shanling Q2 Pod. All three original courses (Tiki, Egypt, Sideshow), 54 holes, Single Player with course unlocks, Pass 'n Play, Practice, saves, statistics, original music and effects. The game reads its artwork, course geometry and audio from your own copy of the iPod game; nothing from the original is distributed here.

## Install

1. Download `q2-minigolf.zip` from the [latest release](https://github.com/lampsonlnguyen/q2-minigolf/releases/latest) and extract it to the SD card root (it creates the hidden `.minigolf` folder).
2. On a desktop (Linux, macOS or WSL), prepare the original resources from your own `Mini Golf 1.0.ipg`:

   ```sh
   python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
   python3 tools/prepare_audio.py assets   # optional, needs FFmpeg; without it the game is silent
   ```
3. Copy the resulting `assets` folder to `.minigolf/assets` on the SD card.
4. Open Library > Games > Mini Golf.

Controls follow the original manual: the wheel moves the ball on the tee, then aims; Centre confirms placement, then aim, then stops the power meter; Centre during a roll fast-forwards; Return undoes aiming or opens the pause menu. Hold Return to quit.

**Upgrading from a development build:** the app folder is now `.minigolf` (it was `.mini-golf`), so Q2 Pod's App Store can manage it. Move `assets` and `state.dat` from `.mini-golf` into `.minigolf` and delete the old folder. Until you do, the new build still finds assets left in `.mini-golf/assets`.

## 1.0.0

- **Scene artwork orientation fixed.** Placed course sprites (rivers, waterfalls, lava, torches, palms, animals, signs) were drawn upside down relative to their placement, which left mismatched water blocks over the rivers and inverted torches. They now line up with the course background.
- **Windmill sails collide.** The rotating Tiki windmills are solid: their four sails sweep at the speed of the original animation (22.5 degrees per frame, 12 frames per second) and block or knock the ball, including a resting ball. Sail phase is measured from the original artwork; the original engine's exact sail shape cannot be recovered, so the sails are modelled as thin arms.
- **App id is `minigolf`.** The package installs to `.minigolf/q2-minigolf` and uses `/tmp/q2-minigolf.*` sockets, matching the repository name as Q2 Pod's App Store expects.
- Host validation: every one of the 54 holes was completed by a brute-force shot search through the game's own physics (most within 1-2 strokes; the windmill hole at several sail phases).

### Known limitations

- Physics constants, slopes, water and shortcuts are reconstructed from the course data, not recovered from the encrypted original executable; ball feel will differ from the iPod.
- Other animated scenery (mimes, buzz-saw rigs, snakes, Egyptian statues) is decorative and does not collide.
- Not yet tested on physical Q2 hardware. Report issues with your Q2 Pod version and the output of a launch from a shell if possible.

## Development history

The phase notes below describe earlier development snapshots, not current feature availability.

## Test
```
make test
python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
./resource assets/c00 assets/c000 0 tile.ppm
```
The importer extracts locally supplied resources; no original assets are bundled. Do not commit `assets/`.

## Findings
Three courses each have 18 localized hole names and par values. Course indexes contain 288 initial 16-byte records after a 12-byte header. Record fields are tagged little-endian offset, length, unknown word, width/height. Type 0x20 images use a 1024-byte palette and one byte per pixel. All 864 initial 80x60 images decoded successfully on host. This does not establish tile ordering, palette alpha semantics, or course collision geometry. Type 0x30 and remaining metadata are unresolved.

Original controls: wheel moves placement or aim, centre confirms placement then aim then timed power, menu undoes or pauses, centre during roll fast-forwards. Ten-stroke limit. Original modes: single player with course unlocks, pass-and-play, practice. Current core implements only aim, timed power, undo/pause, provisional drag and stroke limit. Placement movement, fast-forward, cup detection, obstacles, original map composition, UI, audio, saves, Q2 framebuffer and input adapter, card manifest/icons, MIPS build and hardware tests remain outstanding.

Next: decode type 0x30 records and tile map ordering; establish tee/cup and collision metadata; integrate Q2 platform adapter from a verified existing card; test all holes, then package. Build with the existing Q2 MIPS sysroot once platform integration is complete.

## Phase 2 — map and geometry decoding

`make test` now also checks synthetic geometry, truncated files, invalid vertex references and RGB565 tile decoding. The native `course.c` reader supports the supplied IPG's three courses without dependencies. There are **320** background tiles per course (not 288): a 16 by 20 grid of 80 by 60 pixel tiles, stored in bottom-to-top tile-row order, with top-down pixels inside each tile. The 1280 by 1200 map is decoded one scanline at a time into a 2560-byte RGB565 buffer. Only one original course data file (about 2 MB) and its index are needed in memory. No expanded map need be retained.

```
python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
make test
for c in 00 01 02; do
  ./course-dump assets/c$c assets/c${c}0 --check
  ./course-dump assets/c$c assets/c${c}0 --map course-$c.ppm
  ./course-dump assets/c$c assets/c${c}0 --geometry geometry-$c.json
done
```

Type 0x30 records 329–346 (zero-based) contain 18 individual hole geometry records for each course. Each has a 104-byte header, a 32-bit vertex byte length, signed little-endian 16-bit coordinate pairs, and two groups of 12-byte indexed edges. The first group is detected by valid vertex indices and the observed 0x0800 flag; the second begins with its inclusive byte length. The decoder preserves edge properties, material words, flags, the raw header and the offset of the undecoded tail. The first group delimiter is an observed structural heuristic for this IPG, not a general specification. Across all 54 records: 8,602 vertices, 4,839 first-group edges, 3,504 second-group edges. Geometry previews show recognizable putting-green shapes. The groups may represent different collision or surface systems; their semantics, hole-local-to-world transformation, tee/cup identity, special obstacles and camera path behavior are unverified. Do not treat every edge as a solid wall. The original physics engine has not been reconstructed and the C gameplay core does not yet use these edges. No Q2 binary, device test, or GitHub push has been performed.

## Phase 3 — original map alignment, native physics, desktop preview

This section supersedes Phase 2's vertex-count and delimiter assumptions. The vertex block length includes its four-byte length word; so do both edge-group lengths. The corrected parser validates explicit boundaries rather than scanning for a sentinel. Exactly 8,548 actual vertices, 4,839 first-group edges and 3,504 second-group edges are present across the 54 holes. Two length-prefixed object lists repeat the cup coordinates (type 0/flag 1 and type 1/flag 0). The decoder cross-checks both. Region-4 edges identify candidate tee boundaries; the midpoint and restricted horizontal range approximate the starting area, including irregular tees. Tee placement is not a verified original algorithm.

Records 348–365 contain world position in signed 16.16 fixed-point at offsets 36 and 40, and signed rotation in degrees at offset 44. With local origin (128,128), rotate the y-up coordinates by that angle, translate by (640+world_x,600-world_y), and invert the rotated y component. Visual overlays on all three original backgrounds confirm alignment. This is sufficient for a fixed, canonical hole view, not the original animated camera path.

The native renderer caches a rotated 320x375 RGB565 background once per hole, then composites a ball, cup marker, aiming line and power meter. Each buffer uses 240,000 bytes. The original course data remains about 2 MB; no expanded full-course image is required. The prototype has bounded tee placement, wheel aiming, timed power, swept point/segment rebounds, drag, cup capture, fast-forward, pause and a ten-stroke limit. The wall classifier is provisional: material transitions 1/2, 1/4, 2/3 and 2/4 are treated as walls, whereas 3/4 is open. Visual alignment supports the interpretation on hole 1, but the original collision/material rules, slopes, ball radius, obstacles, water/lava and exact physics remain unverified. Out-of-view shots reset to their previous position. Several holes may not yet be completable.

### Run on a desktop (Linux/WSL with X11)

```
python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
make test
# Debian/Ubuntu: install libx11-dev if necessary
make desktop-preview
./desktop-preview assets/c00 assets/c000 1 --play
```

Use arrow keys as the wheel, Enter/Space as Centre, Esc as Menu, N/P for next/previous hole, R to restart, Q to quit. Substitute `c01 c010` or `c02 c020` to change course. Desktop UI is only a debug harness, not the final Q2 menu. For a headless render and real-asset regression:

```
./preview assets/c00 assets/c000 1 hole.ppm
for c in 00 01 02; do
  ./course-dump assets/c$c assets/c${c}0 --check
  ./preview assets/c$c assets/c${c}0 all --check
done
```

Validation: strict host build and unit tests (including wall bounce, cup capture, stroke cap, fast-forward and placement bounds); 54/54 original geometry decodes and 54/54 RGB565 background renders; AddressSanitizer/UndefinedBehaviorSanitizer physics and asset-renderer checks passed. Desktop X11 build succeeded; no physical Q2 hardware or MIPS sysroot validation. Original sprites/audio are not yet integrated, and full course progression, saves, device input/display and packaging are still outstanding. No copyrighted artwork or IPG is distributed in the source archive. Next: verify material/obstacle rules and add the Q2 card platform adapter, then test real hardware.

## Phase 4 — native Q2 platform adapter and alpha packaging

The new Linux adapter (`src/q2_main.c`) targets Q2 Pod's existing full-screen card protocol. The reference is [q2-2048 platform](https://github.com/lampsonlnguyen/q2-2048/blob/main/src/platform_q2.c) and [input parser](https://github.com/lampsonlnguyen/q2-2048/blob/main/src/input.c). It uses `/dev/fb0` and `/tmp/q2-mini-golf.input.sock` (text datagrams `w N`, `k u 218`, `k u 170`; presses and touch are deliberately ignored in this alpha). Wheel deltas are inverted and accumulated at 13 units per step, matching the reference. The logical 375x320 landscape view is copied to the physical 320x375 BGRA framebuffer with opaque alpha, correct rotation and driver-provided stride. Double buffering is used when available; rejected flips fall back to the visible page. The initial display page is restored on clean exit. Input is polled with a 16 ms active-game timeout; idle frames are only redrawn after input. SIGTERM/SIGINT trigger cleanup. The socket is not forcibly unlinked at startup: if a forced termination leaves a stale path, remove it only after confirming the old app is no longer running.

The landscape HUD uses the existing 320x320 course artwork without distortion. Centre confirms placement/aim/power and fast-forwards a shot. Return opens a pause overlay (Resume, Restart Hole, Next Hole, Next Course, Exit). Centre on a finished hole advances to the next hole; after hole 18, the next course loads. All courses are available in this development alpha; original unlock progression, par scoring, saves, music, moving obstacles, and original UI still need implementation. The firmware's hold-Return behavior has not been tested. The original collision classifier remains provisional.

### Host verification

```sh
make test
for c in 00 01 02; do
  ./preview assets/c$c assets/c${c}0 all --q2-check
done
./preview assets/c00 assets/c000 1 --q2 landscape.ppm
```

`make test` now also compiles the Linux platform adapter and checks key releases, wheel accumulation, malformed input, menu selection, course rollover, screen orientation, alpha and stride padding. All 54 original holes passed the Q2 composition and opacity checks with the supplied IPG. Host ASan/UBSan input/render tests passed. This does not test Linux framebuffer ioctls or firmware socket delivery on actual Q2 hardware.

### Build and install (requires a matching Q2 toolchain)

The core uses libc and libm, so unlike freestanding q2-2048 it requires a matching MIPS32r2 little-endian o32 FR=1 NaN2008 toolchain and libraries. Use the same stock-firmware sysroot and compiler setup as your existing Q2 ports. A generic legacy-NaN sysroot is not interchangeable. `Q2_CC`, `Q2_FLAGS`, `Q2_CFLAGS` and `Q2_LDFLAGS` are overridable. Example if your existing Q2-compatible GCC is already on PATH:

```sh
make package Q2_CC=mipsel-linux-gnu-gcc
readelf -h -l -A q2-mini-golf
```

If using Clang, pass your already-working Q2 cross-compile/sysroot flags in `Q2_FLAGS` and linking flags in `Q2_LDFLAGS`; verify the interpreter, libc/libm versions and NaN2008 ABI before running on device. `tools/package.py` refuses non-MIPS, non-little-endian, non-MIPS32r2 and non-NaN2008 ELF headers, but does not establish dependency compatibility. The current build environment lacks the MIPS compiler and Q2 sysroot; no actual device executable or install ZIP has been produced. The package recipe creates `dist/q2-mini-golf.zip` with `.mini-golf/q2app`, executable and 52px/40px/96px icons. The manifest follows q2-2048's `name`/`game` format; the executable name/socket dispatch are not yet validated on hardware.

After a successful cross-build, extract the install ZIP to the SD root, then use the supplied original IPG locally to prepare the required assets:

```sh
python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' '/path/to/sd/.mini-golf/assets'
```

Eject and open Mini Golf in Q2 Pod's Games list. If it fails to launch, check the executable's interpreter and libraries, card discovery, framebuffer layout and socket path first. No original copyrighted assets are included in the distributable source or package. Original 1.9.6 shortcut pane icon is white with transparency. No GitHub repository was changed.

## Phase 5 — IPG-led presentation restoration

The English illustrated manual (`Resources/en/minigolf.jpg` inside the supplied IPG) is now the visual and control reference. The screenshots show a 320x240 landscape scene, tee below cup on the first hole, dimmed surroundings with a circular clear region in placement/aim, a golfer and dotted aim guide, a colored power ramp, and par/strokes at lower left. The earlier custom Q2 sidebar is no longer used by `q2-host` or `q2-mini-golf`. The full 4:3 scene is uniformly fitted to 375x281 with black bars on the Q2's logical 375x320 display; no distortion or cropping. The old debug preview remains available for comparison.

`src/original.c` decodes the four `jdmgsheets` atlases (594x482, 640x482, 640x482, 220x84) using the original indexed palettes, including transparent palette entries and bottom-up row order. It validates and decodes 26 nine-word sprite descriptors in `jdmg`/`jdmg0` (atlas ID, source rectangle, trim offset, logical canvas size). The original menu/course backdrop, title graphic, player strip, meter and scorecard artwork can be extracted from these records. The Latin font uses the original 1980x47 bitmap atlas, fixed 22/14-pixel glyph cells, and English glyph advances from `jdmg.en`. ASCII labels now use actual IPG glyphs. Par is loaded from each hole's original localized metadata. The original art is loaded from the user's extracted IPG; none is added to the source archive.

The runtime uses `original_background` and `original_frame` for every hole, with original artwork and source-coordinate orientation based on the manual. The exact camera position, zoom, motion, spotlight radii/fade, alpha blending, golfer facing and animation frames, small-ball sprite, power meter timing/club indicator and HUD panel geometry are still provisional. The menu is still a debug menu (with original font and arrow); the three original title backgrounds and logo are decoded and rendered by the preview, but not yet connected to startup or full menu navigation. The Q2 Return button now undoes power selection or initial aim before opening the debug pause menu, matching the documented basic input behavior. Tee boundary movement and post-shot undo semantics need additional verification. Existing provisional physics, hazards, audio, scoring progression, saves and multiplayer remain to be reconstructed. Do not describe this as gameplay parity or a finished port.

### Test this phase

```sh
python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
make test original-preview
./original-preview assets /tmp/mini-golf
```

The host preview checks 26 sprite records, four shared atlases, Latin font metadata, the three title compositions, par values, and all 54 holes in four gameplay states (216 frames), plus malformed resource cases. ASan/UBSan runs passed for these checks. The Linux runtime compiled with strict warnings; no MIPS sysroot or physical Q2 validation was available. No GitHub changes or installable release have been made. Next: decode course-specific sprite descriptors and placement/animation data, then special hazard/physics behavior; compare original manual and original-device footage or shot traces rather than inventing replacement mechanics.

## Phase 6 — course-specific animation and placement decoding

The supplied Mini Golf IPG is still the source of truth. `src/obstacles.c` and `.h` add a native C decoder for the three course sprite banks. Course index records 366 onward are 36-byte sprite descriptors, with the same nine-word crop/trim/canvas format as the shared artwork. The course banks contain 392, 276 and 228 descriptors (896 total, including one explicitly empty Carnival frame) and 2, 3 and 3 indexed atlases. Record 347 consists of fixed 148-byte animation records: four signed metadata words, a count, and 32 frame-reference slots padded with -1. There are 43, 57 and 31 sequences with 850 total frame references. Original repeated and reversed frames are retained; metadata words are deliberately preserved without assigning unverified timing or trigger meanings.

Records 348–365 consist of a 32-bit count, 61 48-byte records (the initial view and 60 apparent transition transforms), then exactly `count` 48-byte scene placement records. Each placement stores four x and four y signed 16.16 corner coordinates, signed 16.16 world center, signed 16-bit rotation, 16-bit animation index and 32-bit flags. All 1,935 placement entries reference valid course animation indices (857/606/472). Entries can repeat between holes; these are not 1,935 distinct physical obstacles. The placement flag 0x100 occurs in the Tropical course and is preserved without assigning behavior. The hole geometry tail has an 8-byte object list (one cup and 31 additional objects across 54 holes), a repeated cup record, a 260-byte block containing 16 16-byte slots (58 nonzero slots), and a final 12-byte trailer. The object type, flags and slot payloads are preserved for future physics analysis; no claim is made that those objects correspond one-to-one to scene placements.

The Q2 runtime now loads the current course sheets and composites the first frame of each original sequence into the cached 320x240 scene at its decoded position, extent and rotation. It frees the course source blobs after composition; there is no added per-frame cost during play. Sprite placement uses an inverse transform and indexed-palette transparency; exact orientation, draw order, alpha behavior and original camera still require visual comparison. `course_scene` can also render an explicit sequence step for developer inspection, but it deliberately does not set a gameplay clock. Static first frames in the device runtime are **not** original animated obstacle behavior. Do not infer collision/hazard semantics from decorative animation IDs. No collision rules were changed in Phase 6; original hazard interaction and timing remain the next priority.

```sh
python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
make test original-preview obstacle-preview
./original-preview assets
./obstacle-preview assets /tmp/golf-seq
```

`obstacle-preview` validates all atlases, descriptors, sequences, placements, object lists and slots against the supplied version, checks malformed resources, and renders sequence contact sheets plus the first hole scene for each course. Host strict builds, existing unit tests, original 216-state regression and new obstacle checks passed. The new checks also passed with AddressSanitizer and UndefinedBehaviorSanitizer. A matching Q2 MIPS sysroot and physical device were unavailable. No release or GitHub push. Source ZIP excludes all original assets, extracted data and test renders. Next: resolve animation metadata and object/material semantics, enable timed playback and original collision events only as evidence permits; compare against original device gameplay.

## Phase 7 — collision and hazard reconstruction (partial)

See [Phase 7 notes](docs/phase7.md) for the original resource analysis, collision solver, 432-shot regression suite, and unresolved physics/obstacle semantics. This is a partial physics milestone, not a gameplay-parity release.

## Phase 8 — original camera and golfer poses (partial)

See [Phase 8 notes](docs/phase8.md) for decoded camera paths, directional golfer sprites and host validation. Original swing timing and menu selection remain unfinished.

## Phase 9 — reconstructed original menu flow (partial)

See [Phase 9 notes](docs/phase9.md). Re-import the IPG to include `jdmg0.en`. The card now opens the title menu rather than jumping directly into a hole. Persistent saves, multiplayer, unlocks, audio and system options are not implemented yet; unavailable actions are marked in the menu.

## Phase 10 — original audio (partial)

Run `python3 tools/prepare_audio.py assets` on the host after importing your IPG. It requires FFmpeg and writes local streamed PCM under `assets/audio/`. Copy the assets directory to the card. The Q2 build links the stock ALSA runtime (`libasound.so.2`) and uses Q2 Pod's audio route grant. See [Phase 10 notes](docs/phase10.md) for sound mapping limitations, tests and device requirements.

## Phase 11 — scoring, Pass 'n Play and persistence

Courses now unlock sequentially by completing all 18 holes at par or better in Single Player. Practice and two-player rounds do not affect statistics. The card stores progress and music/FX/player preferences in `.mini-golf/state.dat` and supports Continue Game, Save and Exit, save/abandon on Return to Menu and Reset Game. See [Phase 11 notes](docs/phase11.md) for the save format, reconstructed turn sequence and validation limitations.

## Phase 12 — integrated validation and Q2 packaging

Host: `make test`. Original assets (local only): import and prepare audio, then `make test-original ASSETS=assets`. Target: `sh tools/sysroot.sh && make package` (Clang/LLD, pinned Q2 1.9.5 runtime, MIPS32r2 NaN2008). See [Phase 12 checklist](docs/phase12.md). CI publishes a card archive only after host and target checks pass; tag builds publish prereleases, not production releases.

## Phase 13A — original scene animations

See [Phase 13A notes](docs/phase13.md). Original placed sprite sequences now animate using an inferred clock; camera transitions use the reconstructed full-course object order. Original physics and trigger semantics remain unresolved.

## Phase 13B — terrain and slope reconstruction

See [Phase 13B notes](docs/phase13b.md). The original terrain encodes 24 directional slope values across 50 holes; the engine uses inferred direction and provisional acceleration. Original friction and trigger semantics remain unresolved.

## Phase 13C — water hazards and object-trigger links (partial)

See [Phase 13C notes](docs/phase13c.md). Swept water recovery is implemented, and original object-slot links are validated during hole loading. Moving trap collision timing and shortcut behavior remain unresolved.

## Phase 13D — shortcut transport (partial)

See [Phase 13D notes](docs/phase13d.md). Simple original slot destinations and relative passages now drive guarded ball transport. Advanced flags, launch timing and exact original motion remain unresolved.

## Phase 13E — original putting presentation (partial)

See [Phase 13E notes](docs/phase13e.md). Restores the original translucent golfer variants and club-shaped power cursor. Separate swing frames and original contact timing are not established.


## Phase 14A — original volume menu (app-local gain)

The original manual lists Volume on both the main and pause menus. Those entries were previously disabled. They now open a dedicated wheel-controlled page with a percentage meter. The setting adjusts Mini Golf's ALSA output gain using the same Q2 soft-volume curve; Q2 Pod remains the owner of system volume and its live volume messages continue to update the app. The menu value starts from the volume grant passed at launch and is session-scoped. This does not claim to change the firmware's global volume.

Host regression tests cover both menu entry points, wheel adjustment, return navigation, gain clamping, the Q2 volume curve and synchronization with incoming volume messages. MIPS packaging and physical Q2 rendering remain subject to the current CI/device checks.

## Phase 14B — clickwheel menu focus restoration

Returning from Volume, Options, Help, scorecard, course selection and cancelled confirmations now restores the originating row rather than jumping to row zero. New confirmation pages retain their existing default No selection. Help scrolling and partial wheel input reset on page changes. Regression coverage is in `tests/test_menu.c`; run `make test`. This is a usability refinement, not a verified reconstruction of original iPod menu behavior. Physical Q2 validation remains outstanding.
