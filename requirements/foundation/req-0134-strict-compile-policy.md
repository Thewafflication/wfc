# REQ-0134 — Strict compile policy

**Content type:** Project requirement

**Status:** Implemented

**Source:** MP-0001 toolchain-quality objective

## Requirement

Every WFC-owned C++ production and test target shall compile as C++20 with a
target-scoped strict warning policy. MSVC targets shall use at least `/W4`,
`/WX`, `/permissive-`, `/Zc:__cplusplus`, and `/Zc:preprocessor`; supported
non-MSVC targets shall treat the project's selected comprehensive warning set
as errors.

## Rationale

A compiler/runtime project relies on precise language and ABI assumptions;
warnings must not silently become platform-specific behavior.

## Verification

**Method:** Inspection and test

Inspect target properties and compile commands, then build a small negative
fixture that is rejected by the active warning-as-error policy.

## Relationships

- **Derived from:** MP-0001 build stage
- **Depends on:** REQ-0133
- **Conflicts with:** None known

## Tailoring

Third-party targets are excluded. A warning suppression in WFC-owned code must
be narrow, documented at the use site, and justified by a compiler defect or a
required compatibility boundary.

## Implementation Record

The target-scoped policy is active and current MP-0001 targets compile cleanly.
`TC-MP0010-strict-warning-policy` configures a clean control and a
deprecated-call fixture with the same production warning helper. It requires
the first to build and the second to fail on the intended diagnostic.
The fixture passed with GCC, and with MSVC in the Windows jobs of GitHub Actions
[run 48698475577](https://github.com/Thewafflication/wfc/actions/runs/48698475577).
The Winelib build treats the warning set as errors too (2026-12-11). Before
that, a full Winelib build of
`wfc` on 2026-12-11 (GCC 12, Release) gave 219 warnings at 112 places, all
but 11 (the C++ library headers) in WFC's own code: 127
`-Wmissing-field-initializers` (aggregates that leave members to their
defaults), 52 `-Wcast-function-type` (`GetProcAddress` results), 11
`-Wrestrict`, 7 `-Wswitch`, 7 `-Wnarrowing` and a few single ones. They were
fixed in the code (GetProcAddress results cast through `void (*)()`, the
narrowing of 64-bit `long`, callback arguments read from a whole slot, the
`#pragma comment` of MSVC, a switch, an unused parameter, a base class in
an anonymous namespace), and two are tailored for Winelib alone in
`cmake/WfcWarnings.cmake`: `-Wmissing-field-initializers` (WFC's aggregates
leave members to their default initializers on purpose; MSVC has no such
warning) and `-Wrestrict` (false reports of GCC 12 inside
`std::basic_string::replace`, GCC bug 105651). The unused helpers of the
`wfc-mscomctl` header are silenced around its one include. The Linux Winelib
jobs of GitHub Actions now fail on any other warning.
