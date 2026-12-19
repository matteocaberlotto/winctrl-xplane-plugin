# Laminar C172SP G1000 — PAP3 binding specification

**Status: proposed contract / review pending.**

## Profile selection

Normalized path has /laminar research/cessna 172sp/ or /laminar research/cessna 172 sp/; exact basename cessna_172sp_g1000.acf (L7–22).

Implementation: `src/include/products/pap3-mcp/profiles/laminar-c172-g1000-pap3-mcp-profile.cpp`, snapshot `pap3-laminar-c172-g1000-alpha1.zip`, SHA-256 `ccf7b28530192054b5700b9fc8c4e8610119bcf577d35de1d203f30675df6450`.

## Mapping contract

All input, display, LED and special-switch mappings are exactly those in the [shared Laminar G1000 binding specification](laminar-g1000.md). This profile adds aircraft eligibility only; no mapping overrides.

## Verification

Reported working on first iteration; no per-mode trace.

Confirm mapping in this aircraft specifically (see [test matrix](../verification.md)). Compare the relevant aircraft POH and X1000 manual via [S3/S6](../README.md#external-references). Exact X-Plane release and aircraft revision still need to be recorded.
