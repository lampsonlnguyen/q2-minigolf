# Phase 10 — original audio (partial)

## Verified assets

Mini Golf 1.0.ipg includes six stereo 44.1 kHz AAC files. Their embedded titles identify m0/m1/m2 as Menu/Menu 2/Menu 3 and a0/a1/a2 as Tiki Amb Loop/Egypt Amb Loop/Sideshow Amb Loop. All 30 WAV files are stereo signed 16-bit PCM at 11025, 12000 or 22050 Hz. The first six files are byte-identical across the three banks; files 6–9 differ. The WAV IDs have no names or event mapping in the archive.

## Preparation and runtime

    python3 tools/import_ipg.py '/path/Mini Golf 1.0.ipg' assets
    python3 tools/prepare_audio.py assets
    make test
    ./test-audio assets

FFmpeg runs only on the host, converts the original tracks and effects to 44.1 kHz stereo S16LE PCM and atomically replaces each complete output. The 36 files occupy approximately 91 MiB; nothing proprietary is committed or included in the app ZIP. Copy the resulting assets directory to .mini-golf/assets. The player streams blocks of 256 frames from SD, one looping music stream and up to four one-shot streams, with clipping and independent music/effect toggles. It does not load complete tracks into RAM.

The card declares audio=1, consumes the Q2 Pod launcher device/volume arguments, accepts the headphone, BlueALSA and uniquely identified USB-Audio routes, and stays silent without a grant. A dedicated worker owns ALSA and files, retries busy output, preserves partial writes, uses the known Q2 soft-volume curve, and releases PCM and DAC on exit. Q2 mono and swap flags are read if present at startup. Host 'null' is allowed for testing. Q2 volume messages with an explicit gain argument are handled; system volume UI is still deferred.

Menu selection plays the corresponding menu track; gameplay and pause retain the current course ambience. Music/FX controls use original ON/OFF strings. Exact menu/ambience transition timing and gain are provisional. Phase 11 will persist options.

## Effects and outstanding fidelity

Putt, bounce, cup and hazard events are emitted by the physics engine. Samples 0 and 1 are provisional candidates for putt and rebound, based on the short shared samples, not verified original triggers. Cup/hazard are intentionally unmapped by default. All samples are playable through the mixer; to experiment, create assets/audio-cues.txt containing three rows (Tropical, Egypt, Carnival), four integers per row (putt, bounce, cup, hazard); each ID 0–9, or -1 to disable. Default rows are 0 1 -1 -1. This does not establish obstacle triggers or original effect selection. Fast-forward may coalesce repeated effects. No claim of exact original sound timing or volume.

## Validation

Strict host compilation of audio.c and test_audio.c, synthetic looping/mixing/stereo/mute/map/volume tests, ALSA null-device lifecycle smoke test, and opening/mixing all 36 original prepared streams passed. The same test passed under ASan/UBSan. The full integrated current branch and actual Q2 ALSA/DAC/Bluetooth/USB routes have not yet been tested. Phase 7–9 fidelity limitations remain. No MIPS release.
