# CremonaSoft A310-304 — WINCTRL PAP3

## Scope

Partial PAP3 support. Standard X-Plane bindings require in-simulator verification because the aircraft can override them. The aircraft-specific speed and heading encoders and HDG SEL pull retain their tested commands. ALT and V/S rotation retain the previously tested standard commands.

## Controls

| ID | PAP3 | Command |
|---:|---|---|
| 1 | SPEED | `sim/autopilot/autothrottle_on` |
| 2 | VNAV | `sim/autopilot/vnav` |
| 3 | LVL CHG | `sim/autopilot/level_change` |
| 4 | HDG SEL / pull | `Cremonasoft/INP034_0` |
| 5 | LNAV | `sim/autopilot/gpss` |
| 6 | VOR LOC | `sim/autopilot/NAV` |
| 7 | APP | `sim/autopilot/approach` |
| 8 | ALT HLD | `sim/autopilot/altitude_hold` |
| 9 | V/S | `sim/autopilot/vertical_speed` |
| 10 | CMD A | `sim/autopilot/servos_toggle` |
| 12 | CMD B | `sim/autopilot/servos2_toggle` |
| 14 | C/O | `sim/autopilot/knots_mach_toggle` |
| 17 | CRS CAPT DEC | `sim/radios/obs1_down` |
| 18 | CRS CAPT INC | `sim/radios/obs1_up` |
| 19 | IAS DEC | `Cremonasoft/INP029_0` |
| 20 | IAS INC | `Cremonasoft/INP029_1` |
| 21 | HDG DEC | `Cremonasoft/INP033_0` |
| 22 | HDG INC | `Cremonasoft/INP033_1` |
| 23 | ALT DEC | `sim/autopilot/altitude_down` |
| 24 | ALT INC | `sim/autopilot/altitude_up` |
| 25 | CRS FO DEC | `sim/radios/obs2_down` |
| 26 | CRS FO INC | `sim/radios/obs2_up` |
| 38 | VS DEC | `sim/autopilot/vertical_speed_down` |
| 39 | VS INC | `sim/autopilot/vertical_speed_up` |

CRS L/R adjust NAV1/NAV2 OBS directly. The displays read `sim/cockpit/radios/nav1_obs_degm` and `sim/cockpit/radios/nav2_obs_degm`. Test with VOR sources. LNAV requests GPS steering. SPEED requests autothrottle speed control. C/O selects IAS/Mach.

N1, CWS A/B, SPD INTV and ALT INTV are deliberately unassigned. No verified equivalent has been identified.

## Switches and indicators

- Left and right F/D command their respective flight director bars. MA lights follow the bars.
- CMD A/B toggle channel 1/2. Indicators use flight director mode 2 on the corresponding side. The disconnect bar sends servos_off_any on DOWN only.
- Maintained A/T requests arm or hard off. The momentary profile toggles speed control or hard off according to autothrottle_enabled. The A/T lamp follows autothrottle_arm.
- HDG SEL follows active heading mode. ALT HLD and V/S require active status. APP takes precedence over lateral navigation indications. SPEED and LVL CHG use the X-Plane autopilot mode bits. VNAV follows vnav_status.
- Powered brightness is fixed at 180 with the existing panel backlight preference. The aircraft remains authoritative for mode changes.

## Known limitations

Before HDG SEL is active, the PAP3 heading may stay fixed while the cockpit selector changes. After HDG SEL engages, the two displays can synchronize again. During SPD PRESET, check the cockpit for the preset speed. The PAP3 may still show the active target. Turning a knob never forces mode engagement.

## Single-session check

With avionics powered, compare both OBS values, speed, heading, altitude and vertical speed. Verify C/O, the two F/D switches, A/T and each AP channel. In appropriate flight conditions check lateral and vertical selections and lights. Lower the disconnect bar and verify that raising it does not engage the AP. Change a mode with the mouse to verify independent lamp feedback.
