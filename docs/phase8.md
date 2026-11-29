# Phase 8 — original camera and golfer pose reconstruction (partial)

## Evidence

Each of the 54 camera/placement records (348–365) starts with a 4-byte object count and 61 camera records of 48 bytes. The first is the hole's original view, followed by 60 stored transition poses, each with eight signed 16.16 viewport-corner coordinates, signed 16.16 X and Y and a signed 16-bit rotation. The first pose retains two additional metadata fields. The last hole of each course has zero-bound sentinel records instead of a valid transition.

All 51 intra-course camera paths (3,060 transition poses) were decoded directly from Mini Golf 1.0.ipg. The starting poses match the existing hole transforms and the endpoints match the following hole within one original map pixel and exactly in rotation modulo 360 degrees. Do not replace this path with a generated interpolation.

Shared sprites 20 and 21 contain the original female and male golfer directional strips (eight logical cells, each 25 pixels wide). Tests render 16 distinct poses. The angle-to-pose mapping and feet anchor are inferred from the artwork.

## Runtime

- Natural completion followed by Centre plays the stored path to the next hole in the same course. Centre or Return can skip it; course changes and development menu jumps are immediate.
- Retain the current compressed course resources (roughly 3 MB) during gameplay for transitions; release before loading the next hole and on exit. Trigonometry is calculated once per map frame instead of once per pixel.
- The scene is composited with original first-frame objects; placement lists switch at the midpoint. This is provisional; the original layering and object animation timing remain unresolved.
- Preserve the original 320x240 logical viewport and proportional Q2 scaling.
- Golfer direction follows aim in eight steps using original male sprites. The female rendering path is available but the original character selection menu is not yet implemented.
- Transition playback uses a provisional 30 poses/second. Actual iPod cadence, skip behavior and end-of-hole timing are not verified. No original swing animation mapping or in-shot camera tracking is claimed.

## Validation

Run from the repository root with a local legally obtained IPG:

    python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
    make test original-preview obstacle-preview
    ./test-camera assets
    ./original-preview assets
    ./obstacle-preview assets

Host compilation with strict warnings, Q2 input tests, all 51 path endpoint checks, 153 rendered camera samples, 16 directional poses, original 216 gameplay-state renders and obstacle resource tests passed. New camera and art tests were also exercised under address/undefined-behavior sanitizers on the local Phase 6 engine; the Phase 7 game.c was separately restored byte-for-byte for the host and original-resource checks. No physical device, MIPS build or frame-rate measurement. Phase 7 slopes, hazards and trap behavior remain unresolved.
