# Laminar MD-82 — PAP3 alpha 8

Heading timing confirmed in Alpha 6. Alpha 7 cockpit test passed except for the CMD A lamp. Alpha 8 tracks `laminar/md82/autopilot/autopilot_switch` above 0.5, falling back to `sim/cockpit2/autopilot/servos_on` if unavailable at initialization. Lamp validation pending.

## Buttons

- N1 / EPR — `sim/autopilot/autothrottle_n1epr`
- SPEED — `laminar/md82cmd/autopilot/ias_mach`
- VNAV — `laminar/md82cmd/autopilot/vnav`
- HDG SEL — `laminar/md82cmd/autopilot/heading_dial_pull`
- LNAV — `sim/autopilot/gpss`
- VOR LOC — `sim/autopilot/NAV`
- APP — `sim/autopilot/approach`
- ALT HLD — `laminar/md82cmd/autopilot/alt_hold`
- V/S — `laminar/md82cmd/autopilot/vert_spd`
- C/O — `sim/autopilot/knots_mach_toggle`
- ALT INTV — `laminar/md82cmd/autopilot/alt_dial_pull`
- CMD A — `laminar/md82cmd/autopilot/servos_toggle`

Both FD switches control their respective bars. AP disconnect acts on DOWN only. A/T supports momentary and maintained operation. ALT INTV pulls the altitude dial. LVL CHG, CMD B, CWS and SPD INTV remain unassigned. No dedicated N1 indication.

## Encoder commands

- CAPT CRS — `sim/radios/obs_HSI_up` / `sim/radios/obs_HSI_down`
- IAS — `sim/autopilot/airspeed_up` / `sim/autopilot/airspeed_down`
- HDG — `sim/autopilot/heading_up` / `sim/autopilot/heading_down`
- ALT — `sim/autopilot/altitude_up` / `sim/autopilot/altitude_down`
- VS — `sim/autopilot/vertical_speed_up` / `sim/autopilot/vertical_speed_down`
- FO CRS — `sim/radios/copilot_obs_HSI_up` / `sim/radios/copilot_obs_HSI_down`

## Display and power datarefs

- power — `sim/cockpit2/autopilot/autopilot_has_power`
- apSource — `sim/cockpit2/autopilot/autopilot_source`
- hdg2 — `sim/cockpit2/autopilot/heading_dial_deg_mag_copilot`
- mach — `sim/cockpit/autopilot/airspeed_is_mach`
- crs1 — `sim/cockpit2/radios/actuators/hsi_obs_deg_mag_pilot`
- crs2 — `sim/cockpit2/radios/actuators/hsi_obs_deg_mag_copilot`
- ias — `sim/cockpit2/autopilot/airspeed_dial_kts_mach`
- hdg — `sim/cockpit2/autopilot/heading_dial_deg_mag_pilot`
- alt — `sim/cockpit2/autopilot/altitude_dial_ft`
- vs — `sim/cockpit2/autopilot/vvi_dial_fpm`

## PAP3 button pulses (decrease / increase)

CAPT CRS 17/18, IAS 19/20, HDG 21/22, ALT 23/24, FO CRS 25/26, VS 38/39. Only the leading edge issues a command. HDG sends the cockpit heading_up/down commands before flight model integration and releases them after integration in the same frame. The animation dataref is read-only.
