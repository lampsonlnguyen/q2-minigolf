# Phase 15A — edge property components

Read original Mini Golf 1.0 IPG course records 329–346 directly. For each of 121 nonzero group-0 edge properties, unpack the little-endian word as four signed bytes and compare against directed endpoint displacement (b.x-a.x, b.y-a.y).

| Byte (zero-based) | Pearson r with dx | Pearson r with dy | Range | Zero count |
|---|---:|---:|---|---:|
|0|0.429|-0.034|-69 to 58|11|
|1|0.072|0.615|-44 to 36|38|
|2|-0.467|-0.190|-87 to 47|25|
|3|-0.186|-0.663|-41 to 57|36|

101 of 121 edges have material pairs 0x0201, 0x0102, 0x0106 or 0x0601 (31,25,27,18 respectively). Other pairs: 0x0603 (10), 0x0306 (5), 0x0206 (2), 0x03f0, 0x0301, 0x0303 (one each). This distribution includes ordinary rim/exterior and water boundaries, so nonzero properties cannot be assumed to identify moving traps. Opposing correlations are consistent with endpoint-relative geometry parameters, but neither semantics nor causation is established. Next test candidate curve control offsets and neighboring edge continuity. No physics change or build/device test performed.
