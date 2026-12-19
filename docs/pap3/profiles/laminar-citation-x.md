# Laminar Citation X — PAP3 binding specification

**Status: proposed contract / review pending.** Documents effective mappings of the delivered implementation, not an independently approved aircraft specification. See [review guide](../README.md) for evidence levels.

**Implementation reference:** `src/include/products/pap3-mcp/profiles/laminar-citation-x-pap3-mcp-profile.cpp` (all line numbers refer to this file unless stated otherwise).

**Reviewed snapshot:** `pap3-laminar-citation-x-alpha1.zip`; source SHA-256: `86b028210019408debafe6f7a0ca05f21339f8895a46032016662f556e061e63`.

## Profile selection

Normalized path must contain /laminar research/cessna citation x/ (L49–58).

Single AP channel; LVL CHG = FLC, LNAV/VORLOC = NAV, CWS A = yaw damper, CWS B = backcourse. MA CAPT/FO display flight director command bars, not actual master annunciations. No autothrottle or second AP channel.

## Pushbuttons

One command on CommandBegin; no command on release. Exceptions are specified below. Unlisted pushbutton indices 0–16 have no mapping.

| Index | PAP3 / assigned function | Command | Origin | Code |
| --- | --- | --- | --- | --- |
| 2 | VNAV | `sim/autopilot/vnav` | N | L123 |
| 3 | LVL CHG / FLC | `sim/autopilot/level_change` | N | L124 |
| 4 | HDG SEL | `sim/autopilot/heading` | N | L125 |
| 5 | LNAV / NAV | `sim/autopilot/NAV` | N | L126 |
| 6 | VOR LOC / NAV | `sim/autopilot/NAV` | N | L127 |
| 7 | APP | `sim/autopilot/approach` | N | L128 |
| 8 | ALT HLD | `sim/autopilot/altitude_hold` | N | L129 |
| 9 | V/S | `sim/autopilot/vertical_speed` | N | L130 |
| 10 | CMD A / AP | `sim/autopilot/servos_toggle` | N | L131 |
| 11 | CWS A / YD | `sim/systems/yaw_damper_toggle` | N | L132 |
| 13 | CWS B / BC | `sim/autopilot/back_course` | N | L133 |
| 14 | C/O | `sim/autopilot/knots_mach_toggle` | N | L134 |

## Rotary encoders

Negative detent = decrease, positive = increase. One command per step; paired button lines use the same commands as the encoder definition. Unlisted encoder IDs and paired lines have no mapping.

| Encoder ID | Assigned function | DEC / INC indices | Decrease command | Increase command | Origin | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | CAPT CRS | 17 / 18 | `sim/radios/obs_HSI_down` | `sim/radios/obs_HSI_up` | N | L135–136, L153 |
| 1 | IAS | 19 / 20 | `sim/autopilot/airspeed_down` | `sim/autopilot/airspeed_up` | N | L137–138, L154 |
| 2 | HDG | 21 / 22 | `sim/autopilot/heading_down` | `sim/autopilot/heading_up` | N | L139–140, L155 |
| 3 | ALT | 23 / 24 | `sim/autopilot/altitude_down` | `sim/autopilot/altitude_up` | N | L141–142, L156 |
| 4 | VS | 38 / 39 | `sim/autopilot/vertical_speed_down` | `sim/autopilot/vertical_speed_up` | N | L145–146, L157 |
| 5 | FO CRS | 25 / 26 | `sim/radios/copilot_obs_HSI_down` | `sim/radios/copilot_obs_HSI_up` | N | L143–144, L158 |

## Maintained switches / exceptions

| Control | Command / readback | Required behavior | Code |
| --- | --- | --- | --- |
| CMD A | `laminar/CitX/autopilot/cmd_ap_toggle` / `sim/autopilot/servos_toggle` | Prefer aircraft command if registered; otherwise generic command. | L178–191 |
| HDG rotary | `sim/cockpit2/autopilot/autopilot_source`; `sim/autopilot/heading_copilot_down` / `sim/autopilot/heading_copilot_up` | Substitute copilot commands only if AP source == 1. | L185–190 |
| F/D CAPT (27) | `sim/autopilot/fdir_command_bars_on` / `sim/autopilot/fdir_command_bars_off` | True ON, false OFF. | L201–204 |
| F/D FO (29) | `sim/autopilot/fdir2_command_bars_on` / `sim/autopilot/fdir2_command_bars_off` | True ON, false OFF. | L204–205 |
| Bank angle (33–37) | `sim/cockpit2/annunciators/autopilot_bank_limit`; `sim/autopilot/bank_limit_toggle` | Bits 0x02/0x04 (10/15°) request low bank; others (20/25/30°) normal. First sample records position only; later changed position toggles iff annunciator exists and differs. No exact five-position limiter. | L211–221 |
| A/T | None | No action. | Base / L201–209 |
| AP disengage (32) | `sim/autopilot/servos_off_any` | Down active line only; no reengagement on up. | L206–208 |

## Display contract

Implementation: L116–119, L163–176. All displays use the power dataref `sim/cockpit2/autopilot/autopilot_has_power`; false blanks the display. Values below are selected targets rather than measured values.

| Window | Read dataref(s) | Unit / conversion / visibility |
| --- | --- | --- |
| IAS/Mach | `sim/cockpit2/autopilot/airspeed_dial_kts_mach`, `sim/cockpit/autopilot/airspeed_is_mach` | kt or Mach, 2 decimals; visible only if speed > 0. |
| HDG | `sim/cockpit2/autopilot/heading_dial_deg_mag_pilot`, `sim/cockpit2/autopilot/heading_dial_deg_mag_copilot`, `sim/cockpit2/autopilot/autopilot_source` | Degrees, round and normalize [0,359]. Copilot heading when AP source == 1, pilot otherwise. |
| ALT | `sim/cockpit2/autopilot/altitude_dial_ft` | ft, rounded. Always visible when powered. |
| V/S | `sim/cockpit2/autopilot/vvi_dial_fpm` | ft/min. Always visible when powered. |
| CRS L | `sim/cockpit2/radios/actuators/hsi_obs_deg_mag_pilot` | Degrees, round and normalize [0,359]. |
| CRS R | `sim/cockpit2/radios/actuators/hsi_obs_deg_mag_copilot` | Same. |

## Mode decoding

Read `sim/cockpit/autopilot/autopilot_state` as bit mask M (never write it). has(n) means (M & n) != 0; with multiple masks, any listed bit is sufficient. Compare masks against official [S1](../README.md#external-references).

- BC = `sim/cockpit2/autopilot/backcourse_status` > 0.
- APP = NOT BC AND (has(1024 or 2048) OR `sim/cockpit2/autopilot/approach_status` > 0).
- GPS = selected HSI source >= 2; `sim/cockpit2/autopilot/autopilot_source` == 1 selects `sim/cockpit2/radios/actuators/HSI_source_select_copilot`, otherwise `sim/cockpit2/radios/actuators/HSI_source_select_pilot`.
- NAV = has(256 or 512 or 524288) AND NOT APP AND NOT BC.

## LED contract

Implementation: L85–114. Every LED additionally requires AP power. NAV/APP indications intentionally collapse armed and captured states into single indicators. See mode definitions above.

| PAP3 LED | Read dataref(s) | On condition |
| --- | --- | --- |
| HDG SEL | `sim/cockpit/autopilot/autopilot_state` | has(2) |
| LNAV | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/radios/actuators/HSI_source_select_pilot`, `sim/cockpit2/radios/actuators/HSI_source_select_copilot`, `sim/cockpit2/autopilot/autopilot_source`, `sim/cockpit2/autopilot/backcourse_status`, `sim/cockpit2/autopilot/approach_status` | NAV AND (GPS OR has(524288)) |
| VORLOC | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/radios/actuators/HSI_source_select_pilot`, `sim/cockpit2/radios/actuators/HSI_source_select_copilot`, `sim/cockpit2/autopilot/autopilot_source`, `sim/cockpit2/autopilot/backcourse_status`, `sim/cockpit2/autopilot/approach_status` | NAV AND NOT GPS AND NOT has(524288) |
| APP | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/autopilot/approach_status`, `sim/cockpit2/autopilot/backcourse_status` | APP |
| ALT HLD | `sim/cockpit/autopilot/autopilot_state` | has(16384) |
| V/S | `sim/cockpit/autopilot/autopilot_state` | has(16) |
| CMD A | `sim/cockpit2/autopilot/servos_on` | True |
| VNAV | `sim/cockpit/autopilot/autopilot_state`, `sim/cockpit2/autopilot/vnav_status` | has(131072 or 262144) or has(4096 or 8192) or vnav_status > 0 |
| LVL CHG | `sim/cockpit/autopilot/autopilot_state` | has(8 or 64) |
| MA CAPT | `sim/cockpit2/autopilot/flight_director_command_bars_pilot` | Integer > 0 |
| MA FO | `sim/cockpit2/autopilot/flight_director_command_bars_copilot` | Integer > 0 |
| CWS A | `sim/cockpit2/switches/yaw_damper_on` | Integer > 0 (yaw damper) |
| CWS B | `sim/cockpit2/autopilot/backcourse_status` | BC |

Always off / unsupported: N1, SPEED, CMD B, AT ARM.

## Brightness

All three channels request 180 when AP powered, 0 otherwise. Menu override applies to panel backlight only. L77–83.

## Review questions

- Verify native Citation custom AP command and autopilot_source enumeration against installed aircraft. Test independent CRS, both heading sources, Mach toggle, BC, YD, VNAV and FLC.
- Confirm low-bank annunciator is the correct mode readback and first-sample behavior is desired; verify aircraft bank mode rather than literal Boeing bank angles.
- Compare autopilot panel against [S5](../README.md#external-references). Reported hardware result: working on first iteration; exact mode traces pending.
