# Phase 13B — directed terrain and slope reconstruction (partial fidelity)

## Evidence
All 54 hole records retain five raw 16.16-compatible words at offsets 4–23. The Tropical tuple is (786432,63897,52428,6553,19660); Egypt and Carnival use (720896,63897,58982,6553,19660). These correspond to 12/11, approximately .975, .8/.9, .1, .3, but their physical meanings and time units remain unverified. Expose them for analysis, not as asserted speed, friction, bounce, gravity or cup constants.

50 of 54 holes contain high-bit terrain values. Across the original archive there are exactly 24 such byte values: 0x80 through 0xff with low nibble 0, 8 or 15, and all eight high-nibble direction variants for each grade. Egypt hole 1, PYRAMID, has four triangular faces with 0x8f on the right, 0xaf above, 0xcf left and 0xef below the apex. Egypt hole 6, STAFF OF RA, contains an eight-sided shape using 0x80 through 0xf0. Hole 13, DUNE, has the corresponding eight directions with low nibble 8. Their original art and polygon geometry align. This supports an eight-direction downhill interpretation in local screen coordinates (right, upper-right, up, upper-left, left, lower-left, down, lower-right). Low nibble plausibly encodes grade; its exact meaning and force are not recovered.

## Engine
Use directed region classification with horizontal and vertical half-open crossings, handling coincident conflicting labels and abstaining on contradictory axes. Interior evidence from one axis is allowed when the other is inconclusive; exterior requires both. Keep unknown materials unassigned. Recognized slope/rim edges are walls; slope/green and slope/slope remain open. Apply direction-dependent acceleration before each fixed physics substep and do not stop a ball just because it momentarily has low speed on a slope. The 15-second safety limit remains.

Acceleration uses a deliberately provisional scale of 12 + 4 * grade code original logical pixels per second squared. This is not claimed to match the iPod; rolling drag, restitution, maximum putt speed, ball radius, cup radius and timing are unchanged provisional constants. No original runtime trajectory or force magnitude is available. Special material codes 0, 6 and 0x30–0x33, four-byte edge properties, object slots, traps and shortcuts remain unclassified.

## Validation
Public CI runs synthetic tests of all 24 slope encodings, gravity from rest, uphill reversal, rim classification, unknown terrain and fast-forward equivalence. The original-resource suite checks both header tuples, the four pyramid face samples, all 24 slope values in 50 holes, and 432 simulated shot traces. Run make test-original with locally imported resources. No proprietary media is committed. See CI results for actual test status.

Still pending: recover slope strength, surface-specific friction and original speed/time constants; compare actual iPod shot traces; map the special terrain and moving obstacle collision events. The port is not yet original gameplay parity.
