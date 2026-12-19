# Laminar Cessna 172SP (analog / S-TEC) — PAP3 binding specification

**Status: proposed contract / review pending.** Documents effective mappings of the delivered implementation, not an independently approved aircraft specification. See [review guide](../README.md) for evidence levels.

**Implementation reference:** `src/include/products/pap3-mcp/profiles/laminar-c172-analog-pap3-mcp-profile.cpp` (all line numbers refer to this file unless stated otherwise).

**Reviewed snapshot:** `pap3-laminar-c172-analog-alpha1.zip`; source SHA-256: `56a9c7108e95a79d025590721b266195b66da26bf774a42324047c0c7e516cf7`.

## Profile selection

Normalized path contains /laminar research/cessna 172sp/ or /laminar research/cessna 172 sp/; basename exactly cessna_172sp.acf (L36–51).

Single-channel S-TEC AP. LNAV and VORLOC request NAV. ALT knob trims altitude only in ALT HOLD; no preselect or IAS/FLC. No separate FD switches.

## Pushbuttons

One command on CommandBegin; no command on release. Exceptions are specified below. Unlisted pushbutton indices 0–16 have no mapping.

| Index | PAP3 / assigned function | Command | Origin | Code |
| --- | --- | --- | --- | --- |
| 4 | HDG SEL | `sim/autopilot/heading` | N | L109 |
| 5 | LNAV / NAV | `sim/autopilot/NAV` | N | L110 |
| 6 | VOR LOC / NAV | `sim/autopilot/NAV` | N | L111 |
| 7 | APP | `sim/autopilot/approach` | N | L112 |
| 8 | ALT HLD | `sim/autopilot/altitude_hold` | N | L113 |
| 9 | V/S | `sim/autopilot/vertical_speed` | N | L114 |
| 10 | CMD A / AP | `sim/autopilot/servos_toggle` | N | L115 |

## Rotary encoders

Negative detent = decrease, positive = increase. One command per step; paired button lines use the same commands as the encoder definition. Unlisted encoder IDs and paired lines have no mapping.

| Encoder ID | Assigned function | DEC / INC indices | Decrease command | Increase command | Origin | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | NAV1 CRS | 17 / 18 | `sim/radios/obs1_down` | `sim/radios/obs1_up` | N | L116–117, L132 |
| 2 | HDG | 21 / 22 | `sim/autopilot/heading_down` | `sim/autopilot/heading_up` | N | L118–119, L133 |
| 3 | ALT HOLD TRIM | 23 / 24 | `sim/autopilot/nose_down` | `sim/autopilot/nose_up` | N | L120–121, L134 |
| 4 | VS | 38 / 39 | `sim/autopilot/vertical_speed_down` | `sim/autopilot/vertical_speed_up` | N | L124–125, L135 |
| 5 | NAV2 CRS | 25 / 26 | `sim/radios/obs2_down` | `sim/radios/obs2_up` | N | L122–123, L136 |

## Maintained switches / exceptions

| Control | Command / readback | Required behavior | Code |
| --- | --- | --- | --- |
| ALT rotary (23/24; encoder 3) | `sim/autopilot/nose_down` / `sim/autopilot/nose_up`; `sim/cockpit/autopilot/autopilot_state` | Only when mask 16384 set; otherwise ignore. | L158–165 |
| V/S rotary (38/39; encoder 4) | `sim/autopilot/vertical_speed_down` / `sim/autopilot/vertical_speed_up`; `sim/cockpit/autopilot/autopilot_state` | Only when mask 16 set; otherwise ignore. | L165–175 |
| F/D both, A/T, bank angle | None | No action. | L177–181 / base |
| AP disengage (32) | `sim/autopilot/servos_off_any` | Down active line only; no reengagement on up. | L177–181 |

## Display contract

Implementation: L102–105, L141–156. All displays use the power dataref `sim/cockpit2/autopilot/autopilot_has_power`; false blanks the display. Values below are selected targets rather than measured values.

| Window | Read dataref(s) | Unit / conversion / visibility |
| --- | --- | --- |
| IAS | — | Always hidden. |
| HDG | `sim/cockpit2/autopilot/heading_dial_deg_mag_pilot` | Degrees, round and normalize [0,359]. |
| ALT | `sim/cockpit2/autopilot/altitude_dial_ft` | ft, rounded. Visible only with ALT HOLD (mask 16384); held altitude, not preselect. |
| V/S | `sim/cockpit2/autopilot/vvi_dial_fpm` | ft/min. Visible only in V/S mode (mask 16). |
| CRS L | `sim/cockpit/radios/nav1_obs_degm` | Degrees, round and normalize [0,359]. |
| CRS R | `sim/cockpit/radios/nav2_obs_degm` | Same. |

ALT and V/S visibility also reads `sim/cockpit/autopilot/autopilot_state`.

## Mode decoding

Read `sim/cockpit/autopilot/autopilot_state` as bit mask M (never write it). has(n) means (M & n) != 0; with multiple masks, any listed bit is sufficient. Compare masks against official [S1](../README.md#external-references).

- APP = `sim/cockpit2/autopilot/approach_status` > 0 OR has(1024 or 2048).
- GPS = `sim/cockpit2/radios/actuators/HSI_source_select_pilot` >= 2 OR has(524288).
- NAV = has(256 or 512 or 524288) AND NOT APP.

## LED contract

Implementation: L77–100. Every LED additionally requires AP power. NAV/APP indications intentionally collapse armed and captured states into single indicators. See mode definitions above.

| PAP3 LED | Read dataref(s) | On condition |
| --- | --- | --- |
| HDG SEL | `sim/cockpit/autopilot/autopilot_state` | has(2) |
| LNAV | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/radios/actuators/HSI_source_select_pilot`, `sim/cockpit2/autopilot/approach_status` | NAV AND GPS |
| VORLOC | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/radios/actuators/HSI_source_select_pilot`, `sim/cockpit2/autopilot/approach_status` | NAV AND NOT GPS |
| APP | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/autopilot/approach_status` | APP |
| ALT HLD | `sim/cockpit/autopilot/autopilot_state` | has(16384) |
| V/S | `sim/cockpit/autopilot/autopilot_state` | has(16) |
| CMD A | `sim/cockpit2/autopilot/servos_on` | True |

Always off / unsupported: N1, SPEED, VNAV, LVL CHG, CWS A, CMD B, CWS B, AT ARM, MA CAPT, MA FO.

## Brightness

All three channels request 180 when AP powered, 0 otherwise. Menu override applies to panel backlight only. L70–75.

## Review questions

- Confirm S-TEC altitude trim behavior and V/S step direction against [S4](../README.md#external-references) and cockpit readbacks. Do not claim altitude preselect or IAS.
- REV mode exists on S-TEC, but no dedicated PAP3 binding is provided here. Confirm omission; test GPS/GPSS and ILS capture.
- Reported hardware result: working on first iteration; exact mode traces pending.
