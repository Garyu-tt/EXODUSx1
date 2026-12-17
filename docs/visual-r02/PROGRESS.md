# Visual R02 progress

## Completed — 2026-12-17

The actual Exodus base/donor and untouched launcher/settings handlers were
identified. The Home presentation now uses five root bands, context rows,
an Inspector and shared target-size vector rendering. The original page IDs,
fixed tool paths, launch confirmations and capability checks are preserved.
All 127 shared imports have a byte/hash manifest and their license notices.

Independent source review passed. The generated path-command/icon-name collision
was corrected with `EXV_OP_*`, independently verified as a names-only change,
and recorded in source gate
`3f0935881da6d19b8e3fcde36d4f82b0500469c47d1e6c08d7e39aae97d275d9`.

The navigation fixture, existing host SDL build/smoke and three host CLI
admission checks passed. The ordinary NRO and ELF were built twice through the
existing reproducibility script and matched byte-for-byte. Structural and
release-metadata checks passed, including a rejected truncated negative fixture.
One actual synthetic host frame was captured and visually inspected. The NRO
and complete build receipts were transferred with SHA-256 verification.

## Remaining

Target-device execution and acceptance remain unperformed: controller/touch,
renderer reset/suspend, font availability, modal/runtime flows and physical
frame-time behavior. The existing ordinary NRO packaging is not a HOME
replacement, installed OS overlay or complete platform release. A separate PR
is prepared; publication and its final commit/tree identity are owned by the
release maintainer and are not guessed here.

`BUILD_VALIDATION.md` and `validation.json` contain executed results and artifact
identities. The earlier pre-build sentence in `VISUAL_R02.md` is retained as
part of the original reviewed handoff, not the current validation status.
