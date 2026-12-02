# Phase 15A — moving obstacle collision and timing (investigation)

Phase 13A implements visual animation with a provisional 60 Hz clock. Phase 13C establishes water and object-slot links, but not moving obstacle collision. The two systems must not be conflated.

## Implementation gates

1. Enumerate nonzero edge properties and material-0 boundaries by hole. Correlate original slot positions and placed animation world transforms in the same hole-local coordinate system. Preserve raw metadata and report ambiguous matches.
2. Capture original-device traces for moving bridges, blades and traps at multiple animation phases, including stationary ball contact. Determine whether collision uses a moving boundary, a phase-gated static boundary, or a trigger.
3. Introduce a shared simulation tick for verified collision state and rendering. Preserve phase through same-course hole changes and freeze during menus, matching the current provisional presentation policy until original evidence contradicts it. Fast-forward must advance both systems consistently.
4. Evaluate moving contacts over each physics substep, including obstacle movement against a stationary ball. Resolve earlier solid contacts before later hazards; retain existing water recovery and stroke cap unless original evidence requires changes.

## Acceptance tests

- Static and decorative animations never acquire collision merely from their sprite rectangles.
- Equivalent elapsed simulation ticks yield identical contact results regardless of rendering cadence.
- Test both sides of each verified phase transition, grazing contacts, stationary-ball contact, pause/resume, fast-forward and course changes.
- Preserve all existing 54-hole asset checks and shot regressions; run host sanitizer and MIPS packaging checks before release.

No new collision behavior is enabled by this investigation. Original collision geometry, trigger timing and penalty semantics remain blockers. Physical Q2 testing is still required.
