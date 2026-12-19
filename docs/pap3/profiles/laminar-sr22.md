# Laminar Cirrus SR22 — PAP3 binding specification

**Status: proposed contract / review pending.**

## Profile selection

Normalized lowercase path includes /laminar research/cirrus sr22/ (L7–17).

Implementation: `src/include/products/pap3-mcp/profiles/laminar-sr22-pap3-mcp-profile.cpp`, snapshot `pap3-laminar-c172-g1000-alpha1.zip`, SHA-256 `c46b36f6d86a1bbe3632fe307e0ebfb9da0c72aed3a2c5ee879d73e8abc9a8ce`.

## Mapping contract

All input, display, LED and special-switch mappings are exactly those in the [shared Laminar G1000 binding specification](laminar-g1000.md). This profile adds aircraft eligibility only; no mapping overrides.

## Verification

User confirmed CRS1 operation after an initial question about display vs indication. All other reported checks positive; no per-mode trace.

Confirm mapping in this aircraft specifically (see [test matrix](../verification.md)). Compare the relevant aircraft POH and X1000 manual via [S3/S6](../README.md#external-references). Exact X-Plane release and aircraft revision still need to be recorded.
