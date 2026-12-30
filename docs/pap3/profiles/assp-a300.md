# ASSP Airbus A300 Classic B2-200

Partial PAP3 support. The initial hardware check confirmed the tested displays and rotary controls. Detected by the A300 AFCS heading command or the same FMC command used by the ASSP FMC profile.

| PAP3 | Native command pair under poshah/A300/commands/afcs/ | Feedback |
| --- | --- | --- |
| CRS left | crs1_up / crs1_down | course1 |
| IAS | spd_up / spd_down | speed |
| HDG | hdg_up / hdg_down | heading |
| ALT | alt_up / alt_down | altitude in hundreds of feet |
| CRS right | crs2_up / crs2_down | course2 |

The five windows read three drum animations each under `poshah/A300/sys/afcs/display/`. The decoder assumes one unit per digit. No generic autopilot target is written.

V/S reads `poshah/A300/sys/afcs/control/selected_vspd_fpm`. The wheel requests 100 ft/min per detent within ±6000 ft/min only when X-Plane reports a writable scalar. The aircraft may override the value. No mode is engaged.

The FPI provides feedback only. CMD A represents the common CMD indication, SPEED follows spd_sel, APP follows gs_green and VOR LOC follows vl_green. HDG SEL, ALT HLD, V/S, LNAV and N1 follow hdg_sel, alt, vspd, nav and n1. Panel lighting assumes a 0–1 afcs_panel ratio. LCD brightness is fixed.

Mode buttons, disconnect bar, FD and A/T switches remain unassigned. The inventory does not establish reliable command semantics for these controls.

## Mode selection

Use the cockpit to select modes. For example, engaging VSPD with the mouse lights the PAP3 V/S LED. The V/S wheel adjusts the target independently. During testing, generic HDG SEL and V/S commands could change the flight path while the corresponding cockpit annunciators stayed dark. The profile therefore omits the experimental mode commands.
