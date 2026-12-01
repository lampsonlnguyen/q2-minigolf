# Phase 14A — original volume menu (app-local gain)

## Source evidence

The original English manual lists Volume on both the main menu and pause menu. The original menu string table includes the Volume label (string 89). The port previously displayed both entries as unavailable even though its audio mixer already accepted the Q2 Pod launch volume and live volume messages.

## Implementation

- Enable Volume in the main menu and pause menu.
- Add a dedicated page with a 0–100 percentage meter.
- Use the click-wheel to adjust app-local output gain in 2% increments; Centre or Return returns to the parent menu.
- Apply the same soft-volume curve used by Q2 Pod for the initial grant and live volume changes.
- Keep Q2 Pod as the owner of firmware/system volume. The card page changes this app's ALSA gain only; it does not send a firmware volume command.
- The page is session-scoped. At launch it starts from the current volume grant, and live Q2 volume messages continue to synchronize the displayed value.

## Validation

Public host tests cover main-menu and pause-menu entry, wheel adjustment, Centre/Return navigation, gain clamping, the Q2 soft-volume curve, and synchronization from live volume messages. The existing strict build, ASan/UBSan suite, Q2 MIPS build, package verification, and physical-device visual/input checks remain required. No original IPG assets or proprietary media are added.
