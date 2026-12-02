# Artwork alignment diagnostic

Decode c00/c01/c02 map tiles into RGB, compute central-difference image gradient magnitude, and sample nearest pixels along each straight chord and candidate cubic at 91 equally spaced parameters from .05 to .95. Use course_world camera transform. Candidate controls A, A+signed byte pair 0, B+signed byte pair 1, B. No threshold tuning.

| Course | Edges | Mean straight gradient | Mean cubic gradient | Cubic wins |
|---|---:|---:|---:|---:|
| Tropical |51|32.405|47.590|36|
| Egyptian |37|32.358|38.763|21|
| Carnival |33|44.914|53.137|20|

All 121 edges sampled; 77 improve. Gradient is a proxy, not ground truth: decorative texture, hidden collision boundaries, nearest-pixel sampling and unequal arc-length weighting can bias results. Do not enable runtime curves solely on this evidence. Next compare alternative control scales and normal-offset alignment, then implement independently tested bounded subdivision. No runtime changes or hardware tests.