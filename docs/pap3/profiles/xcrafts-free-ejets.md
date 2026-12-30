# X-Crafts freeware E175 and E195

Experimental shared PAP3 profile. The existing X-Crafts and FPS profiles have priority. Detection checks aircraft identity and the upgrade command or legacy VNAV and avionics datarefs. No aircraft files need editing.

## Single-session check

Start with avionics powered. For each window, change the cockpit value with the mouse, then turn the hardware control one step each way. Check both CRS selectors with the corresponding radio source selected. Verify IAS and Mach separately. Use V/S mode for vertical speed. FPA is not mapped.

| Test | E175 | E195 |
| --- | --- | --- |
| CRS left and right | | |
| IAS, C/O and Mach | | |
| HDG including 359 to 000 | | |
| ALT and V/S including negative values | | |
| HDG SEL, ALT HLD, V/S, CMD A | | |
| SPEED, LVL CHG | | |
| LNAV with route, VOR LOC and APP with signal | | |
| F/D left and right, A/T, AP disconnect down | | |
| LED changes from mouse and powered backlight | | |

Both inventories reference the commands for HDG SEL, ALT HLD, V/S, CMD A and C/O. Other inputs use standard simulator commands and require testing. Compare cockpit mode annunciations with the PAP3 separately from aircraft motion. LNAV requests GPSS and VOR LOC requests NAV using the selected source. CMD A toggles the common servos. Raising the disconnect bar does not engage them.

VNAV has feedback only. CMD B, CWS, N1 and intervention buttons are unassigned. Brightness is fixed at 180 with AP power. Switch between models without reconnecting USB to check profile selection.
