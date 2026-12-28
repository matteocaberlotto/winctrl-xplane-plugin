# Laminar MD-82 — PAP3 alpha 6

Pending cockpit validation. Requires the standard Laminar Research folder and MD-82 in the aircraft path. Power follows the autopilot bus. HDG SEL pulls the heading knob via `laminar/md82cmd/autopilot/heading_dial_pull`. Other mode buttons, switches and mode LEDs remain unassigned.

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

CAPT CRS 17/18, IAS 19/20, HDG 21/22, ALT 23/24, FO CRS 25/26, VS 38/39. Only the leading edge issues a command. HDG sends the cockpit heading_up/down commands before flight model integration and releases them after integration in the same frame. The animation dataref is read-only. Diagnostic output covers the first six pulses.
