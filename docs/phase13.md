# Phase 13A — animated original scene playback (partial fidelity milestone)

## Observed IPG structure

The original 131 animation sequences contain 20 static sequences (one frame, metadata 0/0/0/-1), multi-frame type 2 sequences with hold fields 3–9, and one unplaced type 1 sequence. Every multi-frame placement references type 2. Repeated frame IDs in the records are intentional and retained. Fields 2 and 3 (0/-1 or 2/positive) are not decoded: they might control an independent periodic event rather than visual playback. The 25 nonzero placement flags are also unresolved.

The 1,935 placement records contain 406 exact distinct placements: 166 Tropical, 127 Egyptian, 113 Carnival. Eight exact repeats occur inside Egyptian views. All original per-hole order constraints after deduplication admit a consistent world order. Adjacent hole-list unions can omit other potentially visible objects during 24 camera poses (conservative bounding-box checks). The runtime now builds a full-course deduplicated list with stable topological ordering; ties use first occurrence. This replaces the old abrupt midpoint list switch. No new artwork or obstacle trajectories are invented.

## Runtime

- Animate type 2 sequences using the recorded frame order and relative hold values. The interpretation of field 1 as a frame hold and 60 ticks/sec as the clock are provisional, not measured on the iPod. Static and unverified type 1 sequences retain their first frame. No new collision rules are assigned based on art.
- Advance the scene clock in gameplay and camera transitions; freeze in menus. Retain phase across same-course holes. Restarting the app or changing course resets the visual clock; original persistence is unknown.
- Keep the original static map separately and only rebuild the object composite when at least one selected sprite changes. Render moving ball/power states independently. Idle aiming/placement polls at about 30 Hz without forcing redraws on unchanged frames.
- Draw all world objects during transitions, clipped to the view. Original per-hole lists remain the gameplay render order. The world ordering respects observed constraints but is not proof of exact original layering in unobserved combinations.

## Tests

make test includes synthetic clock/static/repeated-frame tests. With locally imported original IPG resources, make test-original additionally verifies all 406 world identities and all 1,935 placement order constraints, 1,134 timed gameplay background renders, 357 full-world camera samples, and previous integrated regression checks. CI excludes original files.

## Remaining fidelity work

Actual original clock and periodic-event semantics, object triggers and their interaction with the ball, slope/friction constants, secret paths and trap behavior, swing animation, exact original menu layout, sound-event mapping and physical Q2 performance are still unresolved. This is not a completed exact port. No production release.

## Verified results

Code commit f3503d4972fd6ba125f00ac20d46556c69ac99ad passed [GitHub Actions run 46327757033](https://github.com/lampsonlnguyen/q2-minigolf/actions/runs/46327757033), including GCC, Clang ASan/UBSan, MIPS and ZIP verification. The downloaded host artifact from that exact commit was run locally against original archive resources: 406 objects, 1,935 placements, 1,134 timed scene frames (915 visibly changed), 357 full-world camera frames; previous 432 shot traces, 216 game renders, 153 camera samples, 20 menus and 36 audio streams also passed. Integrated benchmark: 6,400 KiB peak host RSS, mean setup 1.21 ms, gameplay 0.46 ms and camera 1.20 ms. These are desktop measurements, not physical Q2 results.
