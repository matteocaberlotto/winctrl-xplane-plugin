# Common PAP3 contract

Implementation reference: src/include/products/pap3-mcp/product-pap3-mcp.cpp in pap3-laminar-citation-x-alpha1.zip, plus the profile base header delivered with FA A320 alpha2. References below are snapshot line numbers; no HID frame format changes are proposed.

## Routing

Product profile selection checks Zibo and other established profiles first; FA A320, Laminar 737, C172 G1000, C172 analog, Citation X and SR22 are selected in that order (product L70–145). Eligibility is specified in each profile. Input routing requires a connected PAP3 and a selected profile. If a hardware index is handled by X-Plane joystick mapping, product routing skips it (L781–790). Therefore acceptance tests require no manual PAP3 joystick bindings. Output uses the existing display cache and renderer; it does not depend on manual joystick bindings.

| Hardware index | Control / line | Byte offset / mask |
| --- | --- | --- |
| 0–16 | Profile-defined pushbuttons | See profile spec |
| 17/18 | Left CRS decrease/increase | Paired button lines |
| 19/20 | IAS decrease/increase | Paired button lines |
| 21/22 | Heading decrease/increase | Paired button lines |
| 23/24 | Altitude decrease/increase | Paired button lines |
| 25/26 | Right CRS decrease/increase | Paired button lines |
| 27 | Captain F/D | 0x04 / 0x08 |
| 29 | FO F/D | 0x04 / 0x20 |
| 31 | AP disengage up | 0x04 / 0x80 |
| 32 | AP disengage down | 0x05 / 0x01 |
| 33–37 | Bank angle, positions 10/15/20/25/30 (as interpreted by Citation profile) | 0x05 / 0x02, 0x04, 0x08, 0x10, 0x20 |
| 38/39 | Vertical speed decrease/increase | Paired button lines |
| 40/41 | A/T armed/disarmed | 0x06 / 0x01, 0x02 |

Remaining or unmapped lines produce no profile action. Maintained switches deliver logical active/inactive edges, not repeated HID samples (L811–853). Note the upstream routing comments describe F/D lines as OFF lines whereas the new profiles interpret true as ON; physical orientation and both edges must be verified, not inferred from the comments alone.

Standard A/T mode: rising edge of 40 is one momentary action; 41 and the spring-return edge have no command. FA A320 overrides the momentary hook and executes its native command; other profiles use the existing synthetic alternating arm/disarm state, where supported (L792–809). Magnetic mode delivers maintained switch edges to the profile; verify on magnetic hardware separately. Profiles without autothrottle ignore those requests. Do not infer magnetic test coverage from Standard mode testing.

## Output

All profiles read selected autopilot targets and aircraft mode status, never use actual measured airspeed/heading/altitude as substitute target values. Exact display visibility, labels and conversions are profile-specific. Existing renderer blanks when displayEnabled is false, handles IAS/Mach, normalizes segment formatting and renders signed selected V/S or FPA. It supports three-digit course/heading windows and five-digit altitude, with native inactive-window formatting controlled by the profile (L355–555). No additional caching or padding layer is specified.

Dimming: BACKLIGHT = 0, LCD_BACKLIGHT = 1, OVERALL_LED_BRIGHTNESS = 2. Brightness requested in 0–255 units; individual annunciator on/off values are 1/0. Only BACKLIGHT resolves through the existing menu override (L665–688). Actual power behavior with override enabled remains a test item.

| LED id | Name | LED id | Name |
| --- | --- | --- | --- |
| 3 | N1 | 12 | VS |
| 4 | SPEED | 13 | CMD_A |
| 5 | VNAV | 14 | CWS_A |
| 6 | LVL_CHG | 15 | CMD_B |
| 7 | HDG_SEL | 16 | CWS_B |
| 8 | LNAV | 17 | AT_ARM |
| 9 | VORLOC | 18 | MA_CAPT |
| 10 | APP | 19 | MA_FO |
| 11 | ALT_HLD | | |

## AP bit meanings

Reference: [S1](README.md#external-references). The masks below are documented native X-Plane values; deciding which combinations should light a physical PAP3 annunciator is the profile's contract, not an X-Plane guarantee.

| Decimal mask | Meaning (paraphrased) |
| --- | --- |
| 2 | Heading select tracking |
| 8 | Pitch controls airspeed |
| 16 | Vertical speed active |
| 64 | Flight level change active |
| 256 / 512 | NAV waiting for capture / tracking |
| 1024 / 2048 | Glide slope/path armed / tracking |
| 4096 / 8192 | VNAV speed armed / active |
| 16384 | Altitude hold |
| 131072 / 262144 | VNAV path armed / tracking |
| 524288 | GPSS tracking |
