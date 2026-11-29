# Phase 7 — collision and hazard reconstruction (partial)

## Evidence from the original Mini Golf 1.0 IPG

- Group 0 geometry contains directed material pairs. The low/high bytes correspond to opposite sides of an edge. A horizontal crossing from left to right identifies the material entered from the edge direction. The tee-center sample enters material 4 in all 54 holes; visual alignment supports material 1 as exterior, 2 as rim, and 3 as green. Other values are not assigned semantics yet.
- Group 1 contains 3,504 edges (1,752 consecutive pairs). Many pairs have identical flags, material and property, with the second segment offset diagonally (+5,-5), (+6,-6), or other similar values. The first tropical hole also demonstrates reflection of group 0 coordinates (y maps to 255-y) for several edges. These may be rendering or shadow geometry; do not make them extra collision walls without verification.
- The first five header words after the length are 16.16-compatible values. Tropical: 12, 63897/65536, 52428/65536, 6553/65536, 19660/65536. Egypt and Carnival: 11, 63897/65536, 58982/65536, 6553/65536, 19660/65536. These are candidates for game parameters, not verified speed, damping, friction or gravity constants.
- Many other material bytes and nonzero edge properties remain unclassified. The IPG manual confirms hazardous obstacles and secret shortcuts but does not specify their physics or triggers. The shipped executable does not expose readable code or an identifiable ordinary executable header in the inspected prefix.

## Engine changes

- Sweep a finite-radius ball against the first edge group's provisional walls, including endpoint contacts, and reflect velocity at the earliest approaching collision.
- Consume remaining substep time after a collision (bounded to four contacts per substep).
- Test cup proximity over the swept path before a wall collision, subject to the provisional capture-speed limit.
- Use agreement between left and right horizontal material queries to recognize exterior transitions. Reset to the pre-shot position on transition to material 1, retaining the stroke and ten-stroke limit. This is a provisional interpretation, not a verified original hazard penalty.
- Leave unresolved material, slope and object behavior unassigned. Keep original geometry and placement resources unchanged. Radius, friction, restitution, speed, and time scale are tuning defaults; no behavioral parity claim.

## Validation

Run with locally imported original assets:

    python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
    make test original-preview obstacle-preview
    ./test-game assets
    ./original-preview assets
    ./obstacle-preview assets

Strict host compilation and existing tests passed. Added tests cover finite radius, corner contacts, exterior recovery, tenth-stroke recovery, unknown material handling and fast-forward equivalence. 432 trial shots (eight per hole, two powers) reached a finite resting/finished state across all 54 holes; the same test passed with address and undefined-behavior sanitizers. The original art and obstacle regressions passed. These are stability checks, not proof that every hole can be completed or behaves like an iPod.

Remaining Phase 7: recover material/edge-property semantics, slope acceleration, physical trap and shortcut triggers, original timing and constants. Compare against original-device shot traces before claiming parity. No MIPS or physical Q2 validation.
