# Rotated extent correlation

Original Mini Golf 1.0 IPG inspected locally. For each hole transform placement centers to hole-local coordinates using the renderer's camera rotation, then transform each group-0 edge endpoint into placement-local coordinates using inverse relative rotation. Clip the segment against the recorded rectangle (corners 0,1,6,4). Count each nonzero-property edge once per category.

| Course | Unknown edges | Any extent | metadata[2]=2 extent | Nonzero flag extent |
|---|---:|---:|---:|---:|
| Tropical |51|25|11|0|
| Egyptian |37|26|14|0|
| Carnival |33|23|9|0|
| Total |121|74|34|0|

All property words are distinct within each course. Examples: 0x00000500, 0x00e5f001, 0x0e00001e, 0xf0f2eb13, 0x00dc1fde. These are compatible with packed signed bytes but do not prove movement vectors. Compare components against edge endpoints and normals next. Rectangle intersection is only a candidate filter; it does not establish collision or timing. No physics changes, build or device validation performed.
