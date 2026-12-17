# ui: share R02 Home presentation in the standalone Exodus shell

The standalone shell currently exposes seven peer Home entries, while its
underlying launch and settings handlers already provide the needed separation
between choosing an item and authorizing its operation. This change presents
those existing routes through five clear roots, a context list and an Inspector.
It brings the shell's palette and vector assets into the Exoboot R02 visual
family while keeping the actual launcher and runtime owners intact.

## What changes

Home now has Library, Applications, Tools, Runtime and Settings roots. Terminal
and SSH appear under Tools; Exit remains the ordinary B action. The original
`PAGE_*` IDs, fixed tool NRO paths and all guarded dispatch functions remain.
Root/row selection only updates presentation. A on a root enters its rows; A on
a row or the separate Open action requests the existing handler. B returns to
roots before exiting, and each root remembers its selected row. The existing
Plus Control Center remains reachable.

The SDL presenter uses the shared Obsidian roles and imported vector command
data. Root icons are rasterized at their 52px logical target size with coverage
antialiasing. A bounded CPU cache and bounded SDL texture cache own rendering
resources only. Texture upload copies borrowed raster pixels, and all presenter
resources are released before the original renderer. The header/Inspector show
the existing shell identity and read-only snapshot with age; unavailable host
services remain unavailable.

The original library, settings, dialog and runtime components keep their layout,
font/input owners, launch confirmations and capability validation. This is a
Home presentation adapter, not a new launcher backend or native OS binding.
No transport, firmware, service owner or runtime implementation is changed.

## Source and licensing

This PR is based on `Garyu-tt/EXODUSx1`
`eb12bbad256535212c3a5b8760a8f7698a9d80b5`, tree
`0a02122f2317c9fcd7d0807385740d0ec7cb2e11`. It retains the exact prepared CorkDeck
donor `adc0b52284e9e57d18808427a770a2a162c76bf0`.

The imported presentation source comes from the isolated Exoboot R02 worktree
based on `46b741f4f51efd6525c22e1aa53caa2538a34815`; original R01 assets are pinned
to `cf9ff9b9ada756b3314d289116637a037e3af9f6`. The import manifest records all 127
files with individual SHA-256 values and explicitly identifies the worktree
origin. It does not claim an unpublished implementation exists in the base
commit. GPL-2.0-only notices and the applicable ISC asset attribution are retained.

The generated command names use `EXV_OP_MOVE/LINE/CUBIC/CLOSE`, avoiding a C
enumerator collision with the `EXV_CLOSE` icon. This reviewed correction leaves
numeric operations, icon IDs and vector geometry unchanged.

## Validation actually executed

- Independent source review passed for manifest
  `3f0935881da6d19b8e3fcde36d4f82b0500469c47d1e6c08d7e39aae97d275d9`.
- Navigation fixture compiled and ran with C11, `-O2 -Wall -Wextra -Werror` and
  assertions active: five roots, preserved routes/tool paths, explicit opening,
  row memory, Exit and invalid input.
- Existing SDL host build passed. Existing one-frame `--smoke` passed using the
  dummy video/audio drivers. Host native target, invalid path and native observer
  checks returned the expected unavailable/rejected/unknown results.
- The upstream `verify-repro.sh` built the NRO and ELF twice, including a path
  containing a space. Both artifacts matched byte-for-byte.
- Existing NRO structural checker accepted the result and rejected a magic-only
  truncated fixture. Existing release metadata checks passed. Required new
  presenter/cache and original focus symbols were present; superseded animated
  border symbols were absent.
- One actual 1280×720 host SDL frame was captured from the unchanged executable
  with a QA-only readback hook and visually inspected. No input was injected.

The build ran in an isolated directory on mirbi-linux using a private Debian
GCC14.2 sysroot and the exact devkitA64 image digest pinned by upstream CI
(GCC15.2). No global packages, laptop SDKs, Docker service or physical console
were used. Both NRO builds emitted 48 existing libnx missing-initializer warnings
each; the complete logs retain them. The first host smoke exposed a missing
private PulseAudio library search path; correcting that environment and adding
private libatomic allowed the unchanged binary to pass. Failed evidence remains.

Experimental NRO: **9,465,912 bytes**, SHA-256
`6e04317abcfa9237a06195c093f534c1725d40f1235a6abab3a12d8c5dd41b28`.
ELF: **21,952,728 bytes**, SHA-256
`225396740d60e79ea2989510194a0a70c4e7c3f4d4153952af37d987325b00da`.

See `docs/visual-r02/BUILD_VALIDATION.md`, `validation.json` and the synthetic
host screenshot for exact source/toolchain/result identities.

## Acceptance boundary

The NRO retains ordinary upstream packaging and NACP version `0.10.0`. It was
not executed or installed on a Switch. Controller/touch behavior, physical
font/DPI, renderer-reset/suspend, real launcher flows and device frame time
remain target acceptance work. Nested donor applications retain their existing
UI. This PR does not claim a HOME replacement, installed overlay, native OS
binding or full platform release.
