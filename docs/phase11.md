# Phase 11 — scoring, progression, multiplayer and saves

## Evidence from Mini Golf 1.0.ipg

The embedded English help (record 14) specifies making par or better to unlock subsequent courses and explicitly excludes Pass 'n Play and Practice Hole from statistics. The course resources contain 18 pars per course, totaling 55 (Tropical), 53 (Egypt) and 49 (Carnival). The illustrated manual's Courses section confirms par or better, although its Single Player summary says under par; the detailed help and Courses rule are used. Original strings identify the continue, scorecard, player turn, winner/tie, unlock, save, abandon and reset flows.

## Implementation

- Begin with only the first course unlocked. Complete all 18 holes in Single Player at or below their actual combined par to unlock the next course. Record total completed holes, sunk one-stroke shots and per-course best completed rounds. No progression or statistics updates in Pass 'n Play or Practice.
- Two players keep independent hole scores and character choices (the Random preference is sampled for each player at round start). Each player finishes a hole before passing to the other; the exact original handoff timing is not recoverable from the help alone. A winner or tie is based on total strokes. Practice repeats the selected unlocked hole.
- Continue Game restores the saved course, hole, player and shot after rebuilding the original hole geometry. Save and Exit quits only after a successful write; Return to Menu supports saving or abandoning. Reset clears round, statistics and unlocks, retaining preferences. New Game confirms replacement of an existing checkpoint before selection.
- Persist settings and completed-hole/start checkpoints. On normal Q2 termination, capture the active shot (including a rolling ball); during an inter-hole camera transition, retain the next hole checkpoint instead. Mid-shot progress can be lost on abrupt power loss before a checkpoint.
- The versioned 240-byte Q2-specific save stores explicit little-endian fields and binary64 shot values, a checksum, validated ranges and scores, and no pointers. Writes use a same-directory temporary file, fsync and rename; this is not a guarantee against physical SD card or FAT power-loss failures. Invalid or truncated input is rejected. This does not import original iPod save files.
- Music/FX and character preferences are persistent. Original Auto/system-music routing, volume, clock/battery and brightness options remain pending. The menus use original text/art but layouts remain reconstructed. Earlier physics, obstacle, camera and audio limitations still apply.

## Validation

Host strict compilation, progression and session tests, save/restore and corrupt-save checks, 18-hole single-player and two-player menu-dispatch simulations, save and abandon confirmation paths, and 20 original-resource menu renders passed. The session and menu tests also passed ASan/UBSan. Tests used the Phase 6 art/game modules with the existing exported text and Q2 UI APIs adapted locally; complete current-tree build and physical device verification remain required. Run:

    make test
    ./test-menu assets

Original resources remain local. No MIPS release or physical hardware testing.
