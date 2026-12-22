# Laminar Airbus A330-300 — PAP3 alpha 1

Install the source files over the repository root on `feature/laminar-A330`, rebuild WINCTRL and replace the installed plugin binary with X-Plane closed. Keep SimAppPro closed and remove duplicate joystick bindings. Load the stock aircraft with engines running. Check Log.txt for `[PAP3 Laminar A333] Profile active`.

## Selection and implementation

The normalized aircraft path must end in `/laminar research/airbus a330-300/a330.acf`. The plugin selects this profile before FA. The stock path avoids claiming other aircraft that expose A333 datarefs.

Shared implementation in `src/include/products/pap3-mcp/profiles/fa-a320-pap3-mcp-profile.cpp`, SHA-256 `152d414f3424500b5d8ed331e80a78d1ba8a3b33581c98f92e0b8d3095b9457f`. The [FA mapping tables](fa-a320.md) define the shared physical controls, indices, window flags and LED proxies. Apply the following A333 overrides. Historical FA line references belong to the FA snapshot.

| Item | A333 behavior |
| --- | --- |
| HDG / TRK | `sim/cockpit/autopilot/heading_mag` in degrees |
| ALT | `sim/cockpit/autopilot/altitude` in feet |
| V/S | `sim/cockpit/autopilot/vertical_velocity` in ft/min. TRK/FPA uses the shared FPA path. |
| ALT INTV (16) | `sim/autopilot/altitude_hold` as in the Laminar FCU profile. Verify EXPED behavior before relying on this assignment. |
| CMD A/B, A/T, LOC, APP | Float annunciators under `laminar/A333/annun/autopilot/` named `ap1_mode`, `ap2_mode`, `a_thr_mode`, `loc_mode`, `appr_mode`. On above 0.001. |
| Maintained A/T | Compare the requested position with the A/THR lamp before toggling. The spring-return version sends one toggle per press. |

## Simulator checks

1. Confirm power and ALT. Turn SPD, HDG, ALT and V/S in both directions. Check cockpit-to-panel changes too. Both CRS windows stay blank.
2. Check N1/SPEED and LNAV/HDG SEL in managed and selected modes. Closed windows show dashes. Test C/O and CWS A (TRK/FPA), then the vertical wheel and CWS B (level off).
3. Compare FD, AP1/2, A/THR, LOC and APP lights with the cockpit. Verify AP disconnect and the menu brightness override.
4. Switch to FA A320 and back. Check the activation log and repeat ALT.

Reference for the stock commands and targets is `src/include/products/fcu-efis/profiles/laminar-a333-fcu-efis-profile.cpp`. Simulator and physical hardware results are pending. The initial brightness is fixed at 180 when powered.
