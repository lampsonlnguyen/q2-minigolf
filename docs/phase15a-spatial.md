# Phase 15A — spatial correlation

Local analysis of original Mini Golf 1.0 archive, all 54 holes. Decode group-0 edges from record 329+h and placements from 348+h. Convert placement centers to hole-local coordinates using the existing renderer transform (128 + cos*rX + sin*rY, 128 - sin*rX + cos*rY), where rX/rY are world offsets in 16.16 units converted to floats. Compute minimum Euclidean point-to-segment distance for each edge with nonzero 32-bit property.

| Course | Edges | Any center <=16 | metadata[2]=2 center <=16 | metadata[2]=2 center <=8 |
|---|---:|---:|---:|---:|
| Tropical | 51 | 13 | 10 | 2 |
| Egyptian | 37 | 13 | 2 | 0 |
| Carnival | 33 | 2 | 2 | 0 |
| Total | 121 | 28 | 14 | 2 |

No edge was within 16 units of a nonzero-flag placement center. All 121 nonzero property words were distinct within their respective courses. This is a center-distance diagnostic, not a collision test: large or offset sprites can intersect edges far from their centers. Thresholds 8 and 16 are exploratory, not original game constants. Next compare transformed sprite extents and decode property words into candidate signed components. No physics changes or build/test claims.
