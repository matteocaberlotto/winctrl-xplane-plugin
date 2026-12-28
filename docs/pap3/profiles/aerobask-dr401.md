# Aerobask Robin DR401 — PAP3

Alpha 1 inherits the shared G1000 profile. Aircraft validation pending. The inventory includes G1000 N1 and N3 controls. The following bindings use standard simulator commands.

- VNAV — `sim/autopilot/vnav`
- LVL CHG / FLC — `sim/autopilot/level_change`
- HDG SEL — `sim/autopilot/heading`
- LNAV / NAV — `sim/autopilot/NAV`
- VOR LOC / NAV — `sim/autopilot/NAV`
- APP — `sim/autopilot/approach`
- ALT HLD — `sim/autopilot/altitude_hold`
- V/S — `sim/autopilot/vertical_speed`
- CMD A / AP — `sim/autopilot/servos_toggle`
- CRS NAV1 DEC — `sim/radios/obs1_down`
- CRS NAV1 INC — `sim/radios/obs1_up`
- IAS DEC — `sim/autopilot/airspeed_down`
- IAS INC — `sim/autopilot/airspeed_up`
- HDG DEC — `sim/autopilot/heading_down`
- HDG INC — `sim/autopilot/heading_up`
- ALT DEC — `sim/autopilot/altitude_down`
- ALT INC — `sim/autopilot/altitude_up`
- CRS NAV2 DEC — `sim/radios/obs2_down`
- CRS NAV2 INC — `sim/radios/obs2_up`
- VS DEC — `sim/autopilot/vertical_speed_down`
- VS INC — `sim/autopilot/vertical_speed_up`

Left FD controls the flight director. The disconnect bar disengages the autopilot on DOWN. Right FD and autothrottle are unused. Check NAV1 and NAV2 OBS separately from GPS guidance.
