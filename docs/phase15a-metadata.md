# Phase 15A — metadata correlation

Direct inspection of Mini Golf 1.0 IPG, records 347, 348–365 and 329–346, using the existing little-endian record layout and 16-slot tail format:

| Course | Placements with metadata[2]=2 | Holes with nonempty slots | Holes without slots |
|---|---:|---:|---:|
| Tropical | 529 | 11 | 7 |
| Egyptian | 348 | 8 | 10 |
| Carnival | 250 | 12 | 6 |

All 54 holes have at least one placement referencing metadata[2]=2. All 25 placements with flag 0x100 are Tropical and reference metadata[2]=2. The other 1,102 placements referencing that metadata value have zero placement flags. Counts include repeated placements, not unique world objects.

This excludes a universal per-hole requirement for nonempty object slots for these animations. It does not establish which animations collide, whether slots link to neighboring holes, or whether 0x100 controls collision. Slot metadata includes repeated 0x40, 0x4c, 0x4f and other values, as well as nonzero fixed-point-looking words. Next: correlate group-0 edge properties with transformed placement coordinates and distinguish static, moving and decorative candidates. No physics changes or tests claimed.
