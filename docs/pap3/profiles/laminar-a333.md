# Laminar Airbus A330-300 — PAP3 Airbus alignment

Install the source files over the repository root on `feature/airbus-binding-alignment`, rebuild WINCTRL and replace the installed plugin binary with X-Plane closed. Keep SimAppPro closed and remove duplicate joystick bindings. Load the stock aircraft with engines running. Check Log.txt for `[PAP3 Laminar A333] Profile active`.

## Selection and implementation

The normalized aircraft path must end in `/laminar research/airbus a330-300/a330.acf`. The plugin selects this profile before FA. The stock path avoids claiming other aircraft that expose A333 datarefs.

Shared implementation in `src/include/products/pap3-mcp/profiles/fa-a320-pap3-mcp-profile.cpp`, SHA-256 `f31e4b327ce4c8e052d6480318a0fe202964c73a6338382771ee1b5d8b86843a`. The [FA mapping tables](fa-a320.md) define the shared physical controls, indices, window flags and LED proxies. The following table covers A333 overrides and the vertical controls. The A330 uses its own disconnect command.

| Item | A333 behavior |
| --- | --- |
| HDG / TRK | `sim/cockpit/autopilot/heading_mag` in degrees |
| ALT | `sim/cockpit/autopilot/altitude` in feet |
| V/S | `sim/cockpit/autopilot/vertical_velocity` in ft/min. TRK/FPA uses the shared FPA path. |
| N1 (0), CWS A/B (11/13), ALT INTV (16) | Unassigned. Their LEDs remain off. Use the cockpit for 100/1000 ft and TRK/FPA selection. |
| SPEED (1) | Pull the speed knob for selected speed. SPEED follows the speed window. |
| SPD INTV (15) | Read `sim/cockpit2/autopilot/vnav_speed_window_open` on each press. Open sends `laminar/A333/autopilot/speed_knob_push` for managed speed. Closed sends `laminar/A333/autopilot/speed_knob_pull` for selected speed. No command if unavailable. |
| ALT HLD (8) | `sim/autopilot/altitude_hold` for immediate altitude hold. |
| VNAV (2) / LVL CHG (3) | Managed ALT push / selected ALT pull. |
| V/S (9) | Pull the vertical knob. The wheel follows V/S or FPA as selected in the cockpit. |
| CMD A/B, A/T, LOC, APP | Float annunciators under `laminar/A333/annun/autopilot/` named `ap1_mode`, `ap2_mode`, `a_thr_mode`, `loc_mode`, `appr_mode`. On above 0.001. |
| AP disconnect (32) | `sim/autopilot/servos_off_any` once when the bar goes down. Release and UP do nothing. FA retains its captain sidestick command. |
| Maintained A/T | Compare the requested position with the A/THR lamp before toggling. The spring-return version sends one toggle per press. |

## Simulator checks

1. Confirm power and ALT. Turn SPD, HDG, ALT and V/S in both directions. Check cockpit-to-panel changes too. Both CRS windows stay blank.
2. Test SPEED and SPD INTV in both directions. Change the mode in the cockpit and repeat. Check C/O, LNAV and HDG SEL. Select TRK/FPA with the mouse and check the vertical wheel.
3. Compare FD, AP1/2, A/THR, LOC and APP lights with the cockpit. Test AP1 and AP2 separately. Lower the bar and check the cockpit AP indication and corresponding CMD lamp. Raising the bar must leave the AP off. Repeat with AP already off. Check the menu brightness override.
4. Switch to FA A320 and back. Check the activation log and repeat ALT.
5. During V/S, press ALT INTV, N1 and both CWS buttons. Verify no change in guidance or altitude step. Test ALT HLD separately for immediate level-off. Verify VNAV and LVL CHG still request managed and open climb/descent.

Reference for the stock commands and targets is `src/include/products/fcu-efis/profiles/laminar-a333-fcu-efis-profile.cpp`. Simulator and physical hardware results are pending. The initial brightness is fixed at 180 when powered.
