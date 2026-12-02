# Candidate cubic geometry deviation

Recomputed from Mini Golf 1.0 IPG c00/c01/c02 and their indexes, records 329–346. Decode group-0 nonzero edge property as four signed bytes u.x,u.y,v.x,v.y. Evaluate cubic A,A+u,B+v,B at 101 uniformly spaced parameters. Measure perpendicular distance to infinite chord and negative increments of normalized chord projection.

| Course | Count | Median max deviation | Largest sampled deviation | Nonmonotonic projection count |
|---|---:|---:|---:|---:|
| Tropical |51|8.273|29.058|5|
| Egyptian |37|2.326|15.102|3|
| Carnival |33|6.998|50.159|0|

Median control offset/chord length ratios (both endpoints pooled): 0.379, 0.431, 0.417 respectively. Eight candidates show negative projection increments below -1e-8. A flattening algorithm must not assume monotonic chord projection; use bounded recursive subdivision and account for control points beyond endpoints. These are sampled geometric properties of a hypothesis, not proof of original collision behavior. Artwork alignment remains untested. No runtime changes, build or device tests.
