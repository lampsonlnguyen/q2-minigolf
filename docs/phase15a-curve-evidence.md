# Endpoint-relative curve hypothesis

Direct analysis of the original Mini Golf 1.0 IPG: all 54 hole records, group-0 edges, 121 nonzero property words. Decode each little-endian property as four signed bytes forming vectors u and v. Compare with directed chord d=B-A.

- u dot d > 0 in 117/121 cases; mean normalized dot 0.757658.
- v dot d < 0 in 117/120 nonzero cases; mean normalized dot -0.751723. One v is zero.
- Among 40 directed joins of consecutive nonzero-property edges sharing a vertex, 16 have exactly opposite incoming/outgoing offsets; none have identical offsets.

These observations support the candidate cubic control points A, A+u, B+v, B. They do not establish scale, exact curve type, or original collision sampling. Next validate against map imagery and test curve flattening independently before enabling collision changes. No physics changes or build/device tests performed.
