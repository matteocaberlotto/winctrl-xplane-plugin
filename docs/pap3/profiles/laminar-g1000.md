# Shared Laminar G1000 mapping — PAP3 binding specification

**Status: proposed contract / review pending.** Documents effective mappings of the delivered implementation, not an independently approved aircraft specification. See [review guide](../README.md) for evidence levels.

**Implementation reference:** `src/include/products/pap3-mcp/profiles/laminar-g1000-pap3-mcp-profile.cpp` (all line numbers refer to this file unless stated otherwise).

**Reviewed snapshot:** `pap3-laminar-c172-g1000-alpha1.zip`; source SHA-256: `0c8824b75a04c560aac79f2121f7c27a4420db4c9a935667811d52ed579ab81e`.

## Profile selection

See [SR22](laminar-sr22.md) and [C172 G1000](laminar-c172-g1000.md). Shared class has no independent eligibility.

Single-channel AP; LNAV and VORLOC request the same native NAV command. LVL CHG maps to FLC. Course encoders select physical NAV1/NAV2 OBS, not necessarily the currently selected GPS course. MA CAPT is repurposed as an FD indicator.

## Pushbuttons

One command on CommandBegin; no command on release. Exceptions are specified below. Unlisted pushbutton indices 0–16 have no mapping.

| Index | PAP3 / assigned function | Command | Origin | Code |
| --- | --- | --- | --- | --- |
| 2 | VNAV | `sim/autopilot/vnav` | N | L94 |
| 3 | LVL CHG / FLC | `sim/autopilot/level_change` | N | L95 |
| 4 | HDG SEL | `sim/autopilot/heading` | N | L96 |
| 5 | LNAV / NAV | `sim/autopilot/NAV` | N | L97 |
| 6 | VOR LOC / NAV | `sim/autopilot/NAV` | N | L98 |
| 7 | APP | `sim/autopilot/approach` | N | L99 |
| 8 | ALT HLD | `sim/autopilot/altitude_hold` | N | L100 |
| 9 | V/S | `sim/autopilot/vertical_speed` | N | L101 |
| 10 | CMD A / AP | `sim/autopilot/servos_toggle` | N | L102 |

## Rotary encoders

Negative detent = decrease, positive = increase. One command per step; paired button lines use the same commands as the encoder definition. Unlisted encoder IDs and paired lines have no mapping.

| Encoder ID | Assigned function | DEC / INC indices | Decrease command | Increase command | Origin | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | NAV1 CRS | 17 / 18 | `sim/radios/obs1_down` | `sim/radios/obs1_up` | N | L103–104, L121 |
| 1 | IAS | 19 / 20 | `sim/autopilot/airspeed_down` | `sim/autopilot/airspeed_up` | N | L105–106, L122 |
| 2 | HDG | 21 / 22 | `sim/autopilot/heading_down` | `sim/autopilot/heading_up` | N | L107–108, L123 |
| 3 | ALT | 23 / 24 | `sim/autopilot/altitude_down` | `sim/autopilot/altitude_up` | N | L109–110, L124 |
| 4 | VS | 38 / 39 | `sim/autopilot/vertical_speed_down` | `sim/autopilot/vertical_speed_up` | N | L113–114, L125 |
| 5 | NAV2 CRS | 25 / 26 | `sim/radios/obs2_down` | `sim/radios/obs2_up` | N | L111–112, L126 |

## Maintained switches / exceptions

| Control | Command / readback | Required behavior | Code |
| --- | --- | --- | --- |
| F/D CAPT (27) | `sim/autopilot/fdir_toggle`; `sim/cockpit2/autopilot/flight_director_mode` | Toggle only if current FD mode > 0 differs from switch state. | L157–162 |
| F/D FO, A/T, bank angle | None | No action. | Base / L157–166 |
| AP disengage (32) | `sim/autopilot/servos_off_any` | Down active line only; no reengagement on up. | L163–165 |

## Display contract

Implementation: L87–90, L131–143. All displays use the power dataref `sim/cockpit2/autopilot/autopilot_has_power`; false blanks the display. Values below are selected targets rather than measured values.

| Window | Read dataref(s) | Unit / conversion / visibility |
| --- | --- | --- |
| IAS | `sim/cockpit2/autopilot/airspeed_dial_kts_mach` | kt; visible only if > 0. |
| HDG | `sim/cockpit2/autopilot/heading_dial_deg_mag_pilot` | Degrees, round and normalize [0,359]. |
| ALT | `sim/cockpit2/autopilot/altitude_dial_ft` | ft, rounded. Always visible when powered. |
| V/S | `sim/cockpit2/autopilot/vvi_dial_fpm` | ft/min. Always visible when powered. |
| CRS L | `sim/cockpit/radios/nav1_obs_degm` | Degrees, round and normalize [0,359]. |
| CRS R | `sim/cockpit/radios/nav2_obs_degm` | Same. |

## Mode decoding

Read `sim/cockpit/autopilot/autopilot_state` as bit mask M (never write it). has(n) means (M & n) != 0; with multiple masks, any listed bit is sufficient. Compare masks against official [S1](../README.md#external-references).

- APP = has(1024 or 2048).
- GPS = `sim/cockpit2/radios/actuators/HSI_source_select_pilot` >= 2.
- NAV = has(256 or 512 or 524288) AND NOT APP.

## LED contract

Implementation: L59–85. Every LED additionally requires AP power. NAV/APP indications intentionally collapse armed and captured states into single indicators. See mode definitions above.

| PAP3 LED | Read dataref(s) | On condition |
| --- | --- | --- |
| HDG SEL | `sim/cockpit/autopilot/autopilot_state` | has(2) |
| LNAV | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/radios/actuators/HSI_source_select_pilot` | NAV AND (GPS OR has(524288)) |
| VORLOC | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/radios/actuators/HSI_source_select_pilot` | NAV AND NOT GPS AND NOT has(524288) |
| APP | `sim/cockpit/autopilot/autopilot_state` | APP |
| ALT HLD | `sim/cockpit/autopilot/autopilot_state` | has(16384) |
| V/S | `sim/cockpit/autopilot/autopilot_state` | has(16) |
| CMD A | `sim/cockpit2/autopilot/servos_on` | True |
| VNAV | `sim/cockpit/autopilot/autopilot_state` | has(131072 or 262144) |
| LVL CHG | `sim/cockpit/autopilot/autopilot_state` | has(8 or 64) |
| MA CAPT | `sim/cockpit2/autopilot/flight_director_mode` | Integer > 0 |

Always off / unsupported: N1, SPEED, CWS A, CMD B, CWS B, AT ARM, MA FO.

## Brightness

All three channels request 180 when AP powered, 0 otherwise. Menu override applies to panel backlight only. L51–57.

## Review questions

- Check whether NAV1/NAV2 OBS accurately follows selected PFD source in both aircraft; GPS course behavior is not guaranteed.
- Check whether generic FD toggle changes servo state, and test FLC speed/IAS visibility, VNAV, NAV-to-APP capture and armed vs active indications.
- Native G1000 function baseline: [S3](../README.md#external-references). SR22 and C172 tests must be recorded independently.
