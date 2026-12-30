# PAP3 aircraft binding specifications

Draft updated 30 December 2026. Scope: X-Plane 12, WINCTRL PAP3 MCP.

These are proposed functional contracts for review by the contributor and upstream maintainer. They state the expected input, output and adaptation rules explicitly, so a reviewer can challenge the mapping without reverse-engineering the C++ implementation. They were reconstructed from the latest delivered files, not written before implementation. Approval of the contract and independent review of the code are separate tasks. A working test is not evidence that every mapping is semantically correct.

## Profiles

| Aircraft | Specification | Implementation status |
| --- | --- | --- |
| Laminar Boeing 737-800 | [Mapping](profiles/laminar-737-800.md) | Correction of existing profile |
| Laminar Airbus A330-300 | [Mapping](profiles/laminar-a333.md) | Hardware validation pending |
| FA A320 | [Mapping](profiles/fa-a320.md) | New profile |
| Laminar Cirrus SR22 | [Mapping](profiles/laminar-sr22.md) | New profile |
| Laminar C172SP G1000 | [Mapping](profiles/laminar-c172-g1000.md) | New profile |
| Laminar C172SP analog | [Mapping](profiles/laminar-c172-analog.md) | New profile |
| Laminar Citation X | [Mapping](profiles/laminar-citation-x.md) | New profile |
| ASSP A300 Classic B2-200 | [Mapping](profiles/assp-a300.md) | Partial support, mode feedback only |
| CremonaSoft A310-304 | [Mapping](profiles/cremonasoft-a310.md) | Partial support, preselection limitations |

The two G1000 aircraft explicitly share the [G1000 mapping contract](profiles/laminar-g1000.md); their aircraft identification and physical test results stay separate.

- [Common hardware routing and renderer](common.md): control IDs and invariant behavior.
- [Verification checklist](verification.md): proposed acceptance and regression procedure.
- [Binding register](binding-register.csv): one row per literal named simulator reference per mapping implementation, with source line(s) and evidence fields.

## Evidence and how to review

Input tables distinguish identifier origin (not semantic verification):

| Code | Meaning |
| --- | --- |
| N | Native X-Plane namespace (sim/). Check installed Resources/plugins/Commands.txt or DataRefs.txt and observe behavior in the exact aircraft. |
| A | Aircraft-specific namespace (laminar/). Check aircraft source or cockpit object bindings and live command/dataref availability; prefix alone does not establish provenance. |
| I | Inherited from the inspected upstream source snapshot. It is not necessarily correct in XP12. |
| P | Plugin or other namespace; check provider. |

For output and switch tables, the same namespace rule applies; the CSV records identifier-level origin. The exact strings and software locations are transcribed from the delivered C++ and checked for presence. External sources below independently establish generic AP-mode masks and the relevant modeled cockpit functions, not all individual commands or aircraft-specific datarefs. No exact aircraft script revision or live dataref catalog from the user's installation was available. The FA repository was inaccessible during this review. Do not mark the binding as independently verified until its behavior and source are checked.

A reviewer should first decide whether the expected behavior in a table is correct for that aircraft. Then verify identifier spelling, type, units, semantics, code implementation, and hardware behavior separately. If a binding is wrong, correct the specification and implementation together. Record exceptions and intentional PAP3 label repurposing.

The FA A320 and A333 entries refer to the current shared source. Earlier profiles retain their historical snapshots. Each earlier profile specifies the source archive, source-relative path, line ranges and SHA-256 of the source file reviewed. Lines may shift after formatting or merging. The reviewed snapshots are the delivered archives of 17 December 2026, not a fresh clone of the contributor's current develop branch; compare with the current branch before submitting. The Airbus alignment package also includes the shared C++ implementation.

## External references

- S1 — [Laminar Research: Accessing the X-Plane autopilot from datarefs](https://developer.x-plane.com/article/accessing-the-x-plane-autopilot-from-datarefs/). Confirms meaning of generic AP bit masks used by G1000, S-TEC and Citation; notes the old FMS mode was discontinued in X-Plane 12. It does not validate our LED grouping policy.
- S2 — [X-Plane Datarefs](https://developer.x-plane.com/datarefs/). Official dataref lookup starting point. Use the installed simulator's corresponding reference and command lists for version-specific verification.
- S3 — [Laminar X1000 manual](https://x-plane.com/manuals/G1000_Manual.pdf?v=2024-02-09), especially autopilot panel section. Functional reference, not a command binding list.
- S4 — [Laminar S-TEC 55 manual](https://www.x-plane.com/manuals/S-TEC_Autopilot_Manual.pdf), autopilot functions and altitude trim.
- S5 — [Laminar Citation X POH](https://x-plane.com/manuals/Citation_X_Pilot_Operating_Manual.pdf?v=2024-02-09), autopilot section (p. 26 of PDF).
- S6 — [Laminar aircraft manuals](https://www.x-plane.com/support/manuals/), Boeing 737-800, SR22, C172 and other aircraft POHs.
- S7 — [FA A320 repository](https://gitlab.com/xplane12stuff/a320), source to inspect in next iteration; unavailable during current review.
- S8 — [Upstream contributing rules](https://github.com/rswilem/winctrl-xplane-plugin/blob/main/CONTRIBUTING.md), including code review, physical testing, and precise references.

Use only applicable X-Plane simulator sources; this documentation does not describe real aircraft operating procedures.
