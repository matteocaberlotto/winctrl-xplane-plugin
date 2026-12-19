# Laminar Boeing 737-800 — PAP3 binding specification

**Status: proposed contract / review pending.** Documents effective mappings of the delivered implementation, not an independently approved aircraft specification. See [review guide](../README.md) for evidence levels.

**Implementation reference:** `src/include/products/pap3-mcp/profiles/laminar-737-pap3-mcp-profile.cpp` (all line numbers refer to this file unless stated otherwise).

**Reviewed snapshot:** `pap3-laminar737-fd-fix.zip`; source SHA-256: `437083ed53e76a0fbb10c26bfa6e5ea1af07413379d08eb1aa1a1795b9fd1cd2`.

## Profile selection

Eligible if `laminar/B738/autopilot/cmd_a_status` exists and `zibomod/Aircraft_Path` does not (L86–88). Zibo has earlier selection priority.

Native Boeing labels are retained. The corrected FO course is the aircraft-specific course, not generic NAV2 OBS. Other button/encoder commands are inherited from upstream.

## Pushbuttons

One command on CommandBegin; no command on release. Exceptions are specified below. Unlisted pushbutton indices 0–16 have no mapping.

| Index | PAP3 / assigned function | Command | Origin | Code |
| --- | --- | --- | --- | --- |
| 0 | N1 | `sim/autopilot/FMS` | N / I | L104 |
| 1 | SPEED | `sim/autopilot/autothrottle_on` | N / I | L105 |
| 2 | VNAV | `sim/autopilot/FMS` | N / I | L106 |
| 3 | LVL CHG | `sim/autopilot/level_change` | N / I | L107 |
| 4 | HDG SEL | `sim/autopilot/heading` | N / I | L108 |
| 5 | LNAV | `sim/autopilot/gpss` | N / I | L109 |
| 6 | VOR LOC | `sim/autopilot/NAV` | N / I | L110 |
| 7 | APP | `sim/autopilot/approach` | N / I | L111 |
| 8 | ALT HLD | `sim/autopilot/altitude_hold` | N / I | L113 |
| 9 | V/S | `sim/autopilot/vertical_speed` | N / I | L114 |
| 10 | CMD A | `sim/autopilot/servos_on` | N / I | L115 |
| 11 | CWS A | `sim/autopilot/cwsa` | N / I | L116 |
| 12 | CMD B | `sim/autopilot/servos2_on` | N / I | L117 |
| 13 | CWS B | `sim/autopilot/cwsb` | N / I | L118 |

## Rotary encoders

Negative detent = decrease, positive = increase. One command per step; paired button lines use the same commands as the encoder definition. Unlisted encoder IDs and paired lines have no mapping.

| Encoder ID | Assigned function | DEC / INC indices | Decrease command | Increase command | Origin | Code |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | CRS CAPT | 17 / 18 | `sim/radios/obs1_down` | `sim/radios/obs1_up` | N | L121–122, L138 |
| 1 | SPD | 19 / 20 | `sim/autopilot/airspeed_down` | `sim/autopilot/airspeed_up` | N | L123–124, L139 |
| 2 | HDG | 21 / 22 | `sim/autopilot/heading_down` | `sim/autopilot/heading_up` | N | L125–126, L140 |
| 3 | ALT | 23 / 24 | `sim/autopilot/altitude_down` | `sim/autopilot/altitude_up` | N | L127–128, L141 |
| 4 | V/S | 38 / 39 | `sim/autopilot/vertical_speed_down` | `sim/autopilot/vertical_speed_up` | N | L131–132, L142 |
| 5 | CRS FO | 25 / 26 | `laminar/B738/autopilot/course_copilot_dn` | `laminar/B738/autopilot/course_copilot_up` | A | L129–130, L143 |

## Maintained switches / exceptions

| Control | Command / readback | Required behavior | Code |
| --- | --- | --- | --- |
| F/D CAPT (27) | `sim/autopilot/fdir_command_bars_on` / `sim/autopilot/fdir_command_bars_off` | Logical state true → ON; false → OFF. | L208–224 |
| F/D FO (29) | `sim/autopilot/fdir2_command_bars_on` / `sim/autopilot/fdir2_command_bars_off` | Same, independently. | L208–224 |
| AP disengage (31/32) | `laminar/B738/autopilot/disconnect_pos` / `laminar/B738/autopilot/disconnect_toggle` | On active line only; 31 → up/0, 32 → down/1; toggle iff current readback > 0.5 differs. Missing ref → no action. | L195–206, L226–235 |
| A/T ARM (40/41) | `sim/cockpit2/autopilot/autothrottle_arm`; `laminar/B738/autopilot/autothrottle_arm_toggle`; fallback `sim/autopilot/autothrottle_arm` / `sim/autopilot/autothrottle_hard_off` | Active line 40 requests armed, 41 disarmed. If state differs, native toggle if registered, otherwise explicit arm or hard-off. Standard mode uses common synthetic toggle routing. | L237–250 |
| Bank angle (33–37) | None | No profile override; no action. | Base profile |

## Display contract

Implementation: L90–99, L147–163. All displays use the power dataref `sim/cockpit2/autopilot/autopilot_has_power`; false blanks the display. Values below are selected targets rather than measured values.

| Window | Read dataref(s) | Unit / conversion / visibility |
| --- | --- | --- |
| IAS | `sim/cockpit2/autopilot/airspeed_dial_kts_mach` | Selected speed; default IAS rendering, not Mach-aware in this profile. |
| HDG | `sim/cockpit/autopilot/heading_mag` | Degrees; truncate to integer. |
| ALT | `sim/cockpit2/autopilot/altitude_dial_ft` | ft; truncate. |
| V/S | `sim/cockpit2/autopilot/vvi_dial_fpm` | ft/min; shown whenever powered. |
| CRS L | `sim/cockpit/radios/nav1_obs_degm` | Degrees; truncate. |
| CRS R | `laminar/B738/autopilot/course_copilot` | Integer degrees. |

## LED contract

Implementation: L37–83. Read aircraft annunciators independently of input commands. Alternate suffix used only if primary is absent and alternate exists at construction. Individual status LEDs are not explicitly power-gated here; global brightness is.

| PAP3 LED | Read dataref(s) | On condition |
| --- | --- | --- |
| N1 | `laminar/B738/autopilot/n1_status`, `laminar/B738/autopilot/n1_status1` | Selected integer status > 0; first existing reference wins |
| SPEED | `laminar/B738/autopilot/speed_status1`, `laminar/B738/autopilot/speed_status` | Selected integer status > 0; first existing reference wins |
| VNAV | `laminar/B738/autopilot/vnav_status1`, `laminar/B738/autopilot/vnav_status` | Selected integer status > 0; first existing reference wins |
| LVL_CHG | `laminar/B738/autopilot/lvl_chg_status` | Selected integer status > 0 |
| HDG_SEL | `laminar/B738/autopilot/hdg_sel_status` | Selected integer status > 0 |
| LNAV | `laminar/B738/autopilot/lnav_status` | Selected integer status > 0 |
| VORLOC | `laminar/B738/autopilot/vorloc_status` | Selected integer status > 0 |
| APP | `laminar/B738/autopilot/app_status` | Selected integer status > 0 |
| ALT_HLD | `laminar/B738/autopilot/alt_hld_status` | Selected integer status > 0 |
| VS | `laminar/B738/autopilot/vs_status` | Selected integer status > 0 |
| CMD_A | `laminar/B738/autopilot/cmd_a_status` | Selected integer status > 0 |
| CWS_A | `laminar/B738/autopilot/cws_a_status` | Selected integer status > 0 |
| CMD_B | `laminar/B738/autopilot/cmd_b_status` | Selected integer status > 0 |
| CWS_B | `laminar/B738/autopilot/cws_b_status` | Selected integer status > 0 |
| AT_ARM | `sim/cockpit2/autopilot/autothrottle_arm` | Selected integer status > 0 |
| MA_CAPT | `laminar/B738/autopilot/master_capt_status` | Selected integer status > 0 |
| MA_FO | `laminar/B738/autopilot/master_fo_status` | Selected integer status > 0 |

## Brightness

Panel and LCD = index 15 of `sim/cockpit2/electrical/instrument_brightness_ratio_manual` × 255 when AP power is true, else 0; array must have at least 16 values. Overall LED brightness = 180 when powered, 0 otherwise. Existing panel-backlight menu override applies. L13–35.

## Review questions

- N1 and VNAV both use the inherited `sim/autopilot/FMS` command. Laminar documents removal of the old FMS mode in XP12 ([S1](../README.md#external-references)); confirm whether both commands actually select the intended modes. This is not a proposed correction yet.
- C/O, SPD INTV and ALT INTV are unmapped; confirm intended scope. Selected Mach display and bank angle are not implemented.
- Confirm B738 custom commands/status names and suffixes against installed 737 scripts and DataRefTool. Verify brightness channel 15 and both F/D switch polarities.
- Test A/T Standard after mouse/cockpit state changes and aircraft reload; synthetic state is not guaranteed to track the cockpit. Test magnetic hardware separately if available.
- Reported hardware result: all tested controls/LEDs eventually working after the F/D fix; no per-mode trace or exact versions recorded.
