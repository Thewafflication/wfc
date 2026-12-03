# ADODB (ActiveX Data Objects): Compatibility and Completion Roadmap

**Status:** Proposed; assessment based on repository records, 2026-12-03.

## Baseline

The library provides a SQLite-backed core, an ODBC path and late-bound COM;
many operations report unsupported behavior. Microsoft dual interfaces and
connection-point events are absent. Requirements and dedicated compatibility
and roadmap records are missing. See [README](../../lib/wfc-adodb/README.md)
and MP-0010 WP-8 in the [parent plan](../MP-0010-compatibility-closure.md).

## Work sequence

1. **Define scope:** choose reference ADO version, provider matrix and claims
   for WFC, late-bound and early-bound clients. Establish requirements and a
   member-level compatibility matrix; reconcile conflicting README claims.
2. **Reference:** compare connection, commands, recordsets, cursors, types,
   errors, transactions, persistence and events against Microsoft ADO and
   named providers. Record fixtures, versions and unsupported outcomes.
3. **Close gaps:** prioritize unsupported members, query-update restrictions
   and ODBC provider coverage. Decide dual-interface, events and binary
   persistence scope before promising compiled-client compatibility.
4. **Interoperability:** test real early- and late-bound VB6 clients for each
   claimed path, activation and registration restoration; cover provider
   availability and failures in integration tests.
5. **Evidence:** link requirements to tests and provider results; publish
   accepted variances, platform CI and package readiness.

## Completion gate

- Every in-scope requirement and API behavior has a status, a test or reference
  evidence link, and any variance has an owner-approved disposition.
- Reference environment, binary versions and test results are recorded. A
  member table or successful build alone does not establish behavior parity.
- Local verification uses x64; x86 and ARM64 results come from CI. Standalone
  and WFC integration paths are covered where claimed.
- Compatibility, requirements, test traceability and release records agree
  with the verified implementation. Release and platform scope remain subject
  to the library owner's decisions.
