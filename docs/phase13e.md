# Phase 13E — original putting presentation (partial)

## Evidence from the reuploaded Mini Golf 1.0 IPG

Shared sprite descriptors 20 and 21 point to opaque female/male eight-direction strips, each 196x42 within a 200x45 logical canvas. Records 22/23 have the same logical dimensions and identify x=24, y=0/42, but specify sheet 0. Those rectangles in sheet 0 overlap the logo. Sheet 3 is exactly 220x84; its rectangles at those coordinates contain the matching golfer strips. All 5,047 visible female pixels and 4,917 visible male pixels have identical RGB values and identical transparency masks to the opaque strips, but alpha 128 rather than 255. These are translucent variants, not additional swing frames. The correction is limited to the observed descriptor and atlas dimensions.

Sprite 18 is the original 105x40 power ramp (colored and gray halves); sprite 19 is a separate 8x30 club-shaped indicator. The embedded English manual shows a bottom-centered meter with that indicator and the translucent golfer during power selection, and an opaque golfer standing left of the ball for an upward aim. It specifies Centre to hit at the selected power and a second Centre press to fast-forward. It does not establish a separate backswing/contact/follow-through animation or delay.

## Changes

Use original half-alpha golfer artwork for POWER and correct RGB565 alpha compositing. Use the original meter cursor and bottom-centered power meter, with the clear circular focus around the meter. Face the golfer toward the ball, offset to the side consistent with the upward-aim manual sample. The offset, exact focus radius, other direction anchoring and meter timing remain reconstructed. Ball physics, power sampling, immediate release, stroke count, sound-event emission and the save format remain unchanged. Do not invent a full body swing or add a delay to ball release without original reference evidence.

## Validation

Public regression tests now cover stroke/audio event emission on contact, cancellation and fast-forward not duplicating the putt. Local test-camera validates the original alternate atlas pixel-by-pixel and renders 16 opaque and 16 half-alpha directional poses, comparing the composited pixels. Existing original-resource checks and MIPS build remain required. No original art is committed.

Still unresolved: any procedural original club or body motion after power selection, exact timing of the meter and sound samples, original gameplay trajectories, and physical Q2 verification. This is not a completed swing-animation reconstruction.
