# Binding verification record

## Recorded evidence

The contributor physically tested the six aircraft and reported successful functional iterations on the real PAP3 with X-Plane 12 on Windows, built via WSL/MinGW. The contributor subsequently reported that removing all manual PAP3 joystick bindings still left everything working. These are reported results, not cell-by-cell test recordings. Exact binary revision, simulator build, aircraft versions and firmware were not captured in the conversation. No macOS/Linux result or magnetic switch coverage is asserted.

| Aircraft | Functional report | Mapping-by-mapping review |
| --- | --- | --- |
| 737 | Successful after LED, switches, FO CRS and F/D corrections | Pending |
| Laminar A330 | Check both speed modes and ALT HLD. Test bar DOWN once each with AP1, AP2 and neither engaged. UP must never engage either AP. |
| FA A320 | Successful after A/T disarm fix; CRS intentionally absent | Pending |
| SR22 | Successful; CRS1 specifically confirmed | Pending |
| C172 G1000 | Successful first iteration | Pending |
| C172 analog | Successful first iteration | Pending |
| Citation X | Successful first iteration | Pending |

## Environment (fill for each test run)

- Contributor / date:
- Plugin Git commit and build method:
- X-Plane exact version / OS:
- Aircraft name, exact ACF path, aircraft revision:
- PAP3 model, firmware, USB VID/PID:
- A/T switch type (Standard/Magnetic):
- SimApp Pro disabled:
- All PAP3 joystick bindings removed:
- DataRefTool or other live observation tool and version:

## Mapping review

Use binding-register.csv as an index, not as a second runtime configuration. Add the exact source file, line, revision or list entry in evidence_detail and set external_status to confirmed / rejected / not applicable only after checking. Record runtime observations independently. When a reference is inherited, check it anyway. For custom references, inspect source or live registration. If source is unavailable, state that explicitly. Check types, units, valid ranges, native command semantics and alternate command availability.

For each pushbutton, both encoder directions and maintained switch edges, record:
- [ ] Expected cockpit action is appropriate to the modeled aircraft.
- [ ] Actual simulator command or read dataref agrees with the specification.
- [ ] Exactly one expected action per press/step; no spurious action on release.
- [ ] Cockpit interaction, autonomous transitions and hardware display/LED feedback agree.
- [ ] Unmapped controls do nothing; unsupported displays and LEDs remain off where specified.
- [ ] Missing references and fallback behaviors tested where feasible.

For each output test three cases where applicable: inactive, armed, active/captured. Check the actual simulator source rather than only the hardware LED. Inverse mappings and deliberately repurposed LEDs must also be checked. Test values around 0, 359/360, negative V/S, positive V/S, Mach/IAS transitions and blank/dash conditions as applicable.

## Profile-specific acceptance cases

| Aircraft | Cases requiring focused verification |
| --- | --- |
| 737 | N1 vs VNAV FMS command; right CRS; primary/alternate LED references; each F/D switch; A/T arm/disarm including after cockpit action; bar up/down; backlight index 15; Mach/C/O omission |
| Laminar A330 | Check both speed modes and ALT HLD. Test bar DOWN once each with AP1, AP2 and neither engaged. UP must never engage either AP. |
| FA A320 | Managed vs selected speed/heading/altitude; AP1 and AP2 independent; A/THR off/armed/active; TRK/FPA vs HDG/VS commands and display; LOC/APP; ALT HLD and SPD INTV, inactive N1, CWS A/B and ALT INTV, sidestick disconnect; altitude-mode values; no CRS |
| SR22 | NAV1/NAV2 indication and GPS selection; FD switch; FLC, VNAV, NAV/APP capture; AP disengage |
| C172 G1000 | Same independent tests as SR22 (do not reuse aircraft result); verify ACF discrimination from analog |
| C172 analog | ALT knob only in hold; VS knob only in VS; both OBS; NAV/GPSS/APP; REV omission; no speed/FLC; AP disengage |
| Citation X | Pilot/copilot heading source, both CRS windows; yaw damper, backcourse, VNAV; FLC, Mach toggle, both FD switches, low-bank transitions and first sample; native AP command/fallback |

## Regression and release gates

- [ ] Compare reviewed snapshot against current develop and current upstream; recheck source lines and any changed identifiers.
- [ ] Contributor reads and understands all changed lines; record review outcome.
- [ ] Compile/link on target Windows toolchain; verify Xcode file registration and Linux/macOS build when available; distinguish build-only from hardware test.
- [ ] Cold & dark, power transitions, change aircraft, reload plugin, disconnect/reconnect PAP3, shutdown and restart.
- [ ] Repeat at least one existing upstream profile (e.g. Zibo); no changes to HID report layout or other hardware protocols.
- [ ] Check brightness menu interaction/power gating and test both A/T switch hardware types if available; state untested variants.
- [ ] Record all limitations and explicit per-aircraft results in the corresponding upstream PR.
- [ ] Confirm maintainers want the documentation layout and shared G1000 mapping; keep functional PRs independent of tooling fixes.

## Test record (repeat per case)

| Field | Observation |
| --- | --- |
| Test ID / aircraft / revision | |
| Physical control or cockpit operation | |
| Expected command/ref and behavior | |
| Observed command/ref and value | |
| Observed panel state | |
| Result: pass/fail/not tested | |
| Evidence / log / reference | |
| Reviewer / date | |
