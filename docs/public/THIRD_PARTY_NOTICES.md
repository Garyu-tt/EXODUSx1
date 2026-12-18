# Third-party notices

This tree combines inherited 4IFIR material, EXODUS code, adapters and build recipes. It does not declare one new project-wide license for all of them. Existing per-file notices and license texts remain authoritative; this presentation changes none of them.

| Scope | Existing notice or provenance |
| --- | --- |
| 4IFIR modifications and documentation | [Russian ledger](../LICENSES.md), [English ledger](../../docs_en/docs/LICENSES.md), [historical 4IFIR guide](../history/README_4IFIR_2_7.en.md). Cooler3D and component authors retain credit. |
| EXODUS Shell and identified C/C++ adapters | Existing `GPL-2.0-only` SPDX notices; [source/license explanation](../../exodus/home/corkdeck/release-source.md) and [GPLv2 text](../../exodus/home/ulaunch/COPYING). This scope is not silently extended to every file. |
| Prepared CorkDeck donor | Pin `adc0b52284e9e57d18808427a770a2a162c76bf0`. The existing preparation process elects GPLv2 for that copy under LGPL 2.1 section 3 and retains `AUTHORS`, `LICENSE` and `EXODUS-MODIFICATIONS`. [Preparation script](../../exodus/home/corkdeck/prepare-donor.py). |
| uLaunch adapter and build | [README](../../exodus/home/ulaunch/README.md) pins upstream uLaunch and submodules; [COPYING](../../exodus/home/ulaunch/COPYING) is retained. Dependencies keep their own terms. |
| Build libraries and runtime dependencies | SDL2, SDL2_ttf, libpng, TurboJPEG, nlohmann/json, libnx and devkitPro inputs are described in the existing [shell build](../../exodus/home/corkdeck/README.md) and [release source](../../exodus/home/corkdeck/release-source.md) records. A user-supplied font has its own license. |

## Historical license classifications

The unchanged 4IFIR ledger lists GPLv2, GPLv3, Beer-Ware and MIT components, and also contains the historical labels “Open Source” and “No license” for certain entries. Those last labels are not new license grants or a present-day legal review of the upstream repositories. This documentation does not resolve missing terms or authorize a combined binary distribution.

The original ledger links the authors and sources of Atmosphère, Hekate, SysDVR, sysdvr-overlay, Status-Monitor-Overlay, Switch-OC-Suite, ReverseNX-Tool, sys-ftpd, sys-clk, FPSLocker, Ultrahand Overlay, Ultrahand-4IFIR-Wizard and SaltyNX. Keep each applicable notice with any source or binary redistribution.

[Credits and acknowledgements](CREDITS.md) preserves the original 4IFIR role, current EXODUS direction, Git identities and AI contribution boundaries. Nintendo, Valve and FreeBSD names identify independent upstream platforms and projects, not affiliation.

## Public presentation assets

The new presentation includes unmodified Work Sans Regular and Bold fonts, copyright 2019 The Work Sans Project Authors, under SIL OFL 1.1. Full terms remain in [FONT-LICENSE.txt](../../design/public-identity/FONT-LICENSE.txt) and [fonts/OFL.txt](../../design/public-identity/fonts/OFL.txt).

The shared generator retains existing Exoboot/EmergMesh geometry with its source-specific attribution and applicable terms. New presentation marks were prepared with ChatGPT agents under Mirbi's conceptual direction. [Asset notices](../../design/public-identity/ASSET_NOTICES.md) and the [editable source](../../design/public-identity/README.md) identify these scopes; they do not create an ecosystem-wide software license.
