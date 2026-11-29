# Phase 9 — menu reconstruction (partial)

The original English language index jdmg0.en has a four-byte directory length and 98 sixteen-byte records. Four records reference the two 91-byte font-width tables; 94 refer to NUL-terminated strings. Parse and bounds-check the directory rather than copying original text into the executable. Retain the language data while the menu uses its pointers.

The original illustrated manual and text resources establish the main and pause menu order, game mode names, course names, player options and help text. The port uses original title and course backgrounds, logo, arrow sprites, and font. The panel placement, colors, highlighting, hole grid and scorecard layout are reconstructed, not verified pixel-identical to an original menu screenshot.

Implemented: title and main menu, mode/course/hole selection, single-player round progression, repeated practice hole, pause/resume, in-memory stroke/par scorecard, round-end scorecard, male/female/random choice, Help text scroll and confirmations. Natural single-player advancement retains the Phase 8 camera path. An unfinished round can be abandoned after confirmation. The development menu remains available in older preview tools but is bypassed by card dispatch.

All three courses are accessible for development testing. Unlock conditions, saved-game continuation, statistics, reset, Pass 'n Play, save-and-exit, audio settings, volume, clock/battery and brightness are deferred and visibly unavailable rather than simulated. Session scores are not saved. The original game manual describes these functions; the current port does not yet implement them. Phase 7/8 physics and animation fidelity limitations remain.

## Host validation

Re-import original assets to obtain the newly required language directory:

    python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
    make test
    ./test-menu assets

The menu module, navigation/dispatch tests, resource parsing and 12 rendered menu screens passed strict host compilation and ASan/UBSan with locally available Phase 6 art/game modules and exported text helper. Integrated Phase 8 card changes require a full current-tree build; no device or MIPS validation in this phase. No original proprietary resources are committed.
