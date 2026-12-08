# REQ-0132 — Controlled WSP and WCRT dependencies

**Content type:** Project requirement

**Status:** Implemented

**Source:** MP-0001 dependency and process baseline objective

## Requirement

WFC shall identify WSP and WCRT as root Git submodules, pin each gitlink to an
immutable reviewed release commit, record its version, license, applicability,
integration boundary, and upgrade procedure, and fail review when a recorded
baseline and gitlink disagree.

## Rationale

The product process and runtime foundation cannot be reproducible when their
identity or adoption decisions depend on an unrecorded local checkout.

## Verification

**Method:** Inspection and test

Compare `.gitmodules`, both gitlinks, the WSP adoption record, and the WCRT ADR.
Run `python scripts/check_dependency_pins.py` to compare both staged
gitlinks with the staged approval records. The same check runs during lint.
Run `python -B -m unittest discover -s tests/engineering` for positive and
negative cases against temporary Git indexes.

## Relationships

- **Derived from:** MP-0001 baseline stage
- **Depends on:** None
- **Conflicts with:** None known

## Tailoring

A dependency upgrade requires a reviewed impact assessment and corresponding
record update; floating branches are not permitted for a controlled baseline.

## Implementation Record

WSP 1.4.0 (upgraded from 1.1.0 on 2026-10-09) and WCRT 1.1.1 are pinned and
documented. The lint check rejects missing, malformed or mismatched pins
without needing a submodule checkout. A pin upgrade must stage the record
and its gitlink together.
