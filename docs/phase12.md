# Phase 12 — build and hardware readiness

The public workflow runs the complete integrated host test suite, a second ASan/UBSan build, and a target build against the pinned Q2 Pod 1.9.5 runtime. The Q2 toolchain follows the q2-flappybird Clang/LLD startup and firmware sysroot method, using the stock NaN2008 loader rather than the default Debian MIPS loader. The firmware and header package downloads have pinned SHA-256 checksums. The target uses the firmware's libc, libm, libpthread, ALSA and libgcc runtime. No firmware is bundled.

## Build and install

On Ubuntu/WSL: install clang, lld, make, gcc, python3, squashfs-tools, curl, xz-utils, ffmpeg and libasound2-dev. Run:

    make test
    python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
    python3 tools/prepare_audio.py assets
    make test-original
    sh tools/sysroot.sh
    make package

Alternatively set SYSROOT to an equivalent Q2 runtime and headers directory. Clean before changing sysroot or target flags. The package check verifies architecture, NaN2008, interpreter, executable mode, manifest, icon dimensions and an exact file allowlist. Unzip dist/q2-mini-golf.zip onto the SD card root; copy local assets to .mini-golf/assets. The ZIP intentionally does not include the IPG, game media, extracted resources or state.dat.

## Physical Q2 acceptance checklist (not yet performed)

- Q2 Pod 1.9.6: launch through Games, verify title, aspect ratio, Return/Centre/wheel and long-Return exit.
- Exercise all three courses with a local test profile, practice, both characters, and inter-hole transitions; compare to original iPod screenshots and actual shot behavior.
- Validate save/continue after normal exit, firmware termination during a shot and during camera transition; test save failure and corrupted state.
- Test wired, Bluetooth and USB audio, mute/volume, route restoration on exit, and missing-audio fallback.
- Measure peak RSS (/proc/PID/status VmHWM), CPU and frame pacing during launch, camera and rolling ball, and sustained audio; repeat several round transitions and exits.
- Confirm no regressions in music playback or card launcher, and check thermal/battery impact.

Public CI cannot exercise proprietary assets; local original-resource tests are separate. Host and target build results are not evidence of on-device execution. No production release until hardware validation and outstanding physics/animation fidelity work.

`q2-host --self-test --assets assets` uses the real runtime asset loader and renderer for all 54 holes, 216 gameplay renders and 153 camera samples. It never opens the device or changes state.dat. It reports mean load/render time and peak process RSS. The corresponding Q2 binary accepts the same flag for device-side measurements. Public CI exports host-validation tools for offline testing with a locally owned IPG. Host timings do not predict Q2 frame rates.
