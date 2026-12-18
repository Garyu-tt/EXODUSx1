[**English**](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md)

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/brand/exodus-banner-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/brand/exodus-banner-light.svg">
  <img alt="EXODUS" src="docs/assets/brand/exodus-banner-light.svg" width="100%">
</picture>

**A Nintendo Switch operating-environment research project, built on the history of 4IFIR.**

[Documentation](docs/README.md) · [Status](docs/public/STATUS.md) · [Roadmap](docs/public/ROADMAP.md) · [Credits](docs/public/CREDITS.md)

## Why I am developing EXODUS

I want a portable system that preserves native Switch applications while giving other software a coherent place to run. The long-term design explores Horizon and a resident FreeBSD environment, explicit ownership of hardware resources, a shared application library and desktop/gaming sessions. Those are engineering goals with separate acceptance gates.

I am **Mirbi (Garyu-tt)**, the author of the current EXODUS concept and architectural direction. **[Cooler3D](https://t.me/Cooler3D) created 4IFIR**, the project on which this repository grew. Its code, documentation, contributors and component licenses remain part of the project; the current direction does not replace their authorship.

## Current scope

Snapshot: **19 December 2026**, default `main` at [`eb12bbad`](https://github.com/Garyu-tt/EXODUSx1/commit/eb12bbad256535212c3a5b8760a8f7698a9d80b5). The default branch, stacked draft integrations and physical acceptance are distinct.

| Area | Present evidence and boundary |
| --- | --- |
| Kernel Bridge R01–R07 | Integrated host-reference contracts, admission, providers, process lifecycle, supervisor, shell and bounded compositor. [Accepted integration #340](https://github.com/Garyu-tt/EXODUSx1/pull/340), [source](tools/kernel_bridge/) |
| Application library | Steam/homebrew/CorkDeck catalog import and guarded launch adapters. A catalog entry does not prove installation, compatibility or successful execution. [Catalog guide](exodus/README.md) |
| Standalone shell | SDL host preview and Switch NRO build path using a pinned CorkDeck donor. A build or host frame is not console acceptance. [Shell guide](exodus/home/corkdeck/README.md) |
| New shared presentation | [Draft #428](https://github.com/Garyu-tt/EXODUSx1/pull/428) brings Exoboot R02 vectors and navigation to the standalone Home screen; its evidence is host/build validation, with physical acceptance still open. |
| Resident FreeBSD / dual-OS operation | Research and draft integrations. Concurrent Horizon/FreeBSD operation, SSH during a native game, GPU/HID handover and recovery on physical Switch remain unconfirmed here. [Status](docs/public/STATUS.md) |

Steam, Gamescope, KDE Plasma and compatible PC software are targets, not a shipping compatibility claim. QEMU, native FreeBSD reference systems and host tests each demonstrate their own bounded scope. [Evidence ledger](docs/public/STATUS.md).

## Architecture and ownership

The Tumor design aims to retain Horizon as a native application and hardware-service backend while a resident FreeBSD kernel owns the broader environment. It is an architectural direction, not a demonstrated physical dual-OS deployment. [Architecture decision #103](https://github.com/Garyu-tt/EXODUSx1/issues/103).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/brand/exodus-architecture-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/assets/brand/exodus-architecture-light.svg">
  <img alt="EXODUSx1: architecture" src="docs/assets/brand/exodus-architecture-light.svg" width="100%">
</picture>

Implementation and integration boundaries; the linked status record identifies the evidence.

| Boundary | Source or design record |
| --- | --- |
| Platform admission and versioned service contracts | [Kernel Bridge R01](docs/exodus/KERNEL_BRIDGE_R01.md), [R02 admission](docs/exodus/KERNEL_BRIDGE_R02.md) |
| Process lifecycle, supervision and shell | [R04](docs/exodus/KERNEL_BRIDGE_R04.md), [R05](docs/exodus/KERNEL_BRIDGE_R05.md), [R06](docs/exodus/KERNEL_BRIDGE_R06.md) |
| Presentation | [R07 compositor](docs/exodus/KERNEL_BRIDGE_R07.md): bounded in-process surfaces; no claim of KWin, Wayland or GPU acceleration |
| Native frontends and library routing | [uLaunch adapter](exodus/home/ulaunch/README.md), [CorkDeck shell](exodus/home/corkdeck/README.md) |
| Memory research | [EX-005](exodus/memory/README.md): measured codec fixtures do not establish extra console RAM or higher FPS |

## Explore on a host

Start with the existing graph and portable compositor checks. These need Node.js and a C11 compiler; they do not install firmware.

```sh
git clone https://github.com/Garyu-tt/EXODUSx1.git
cd EXODUSx1
node tools/kernel_bridge/kernel_bridge.mjs --test
cc -std=c11 -Wall -Wextra -Werror -pedantic tools/kernel_bridge/compositor_test.c -o /tmp/exodus-compositor-check
/tmp/exodus-compositor-check
```

The [SDL shell guide](exodus/home/corkdeck/README.md) lists its separate donor, libraries and font requirements. The [historical 4IFIR guides](docs/history/README_4IFIR_2_7.en.md) describe their original project; they are not instructions for installing the current experimental EXODUS environment.

## Development philosophy

I develop the current EXODUS direction with active use of large language models and autonomous AI agents. I define the concept, architecture, requirements and acceptance criteria. Independent agents contribute implementation, research, optimization, debugging, tests and review. I invest substantial personal funds, computing resources and time in that process.

Quality means correctness, reproducibility and a working system. Experiments, automated tests and eventually physical trials must keep their actual scope visible. A passing host fixture cannot establish hardware coexistence. Human decisions, agent contributions and upstream authorship are recorded separately.

## Part of a wider ecosystem

[Exoboot](https://github.com/Garyu-tt/exoboot) develops boot and recovery; [Skrillex](https://github.com/Garyu-tt/skrillex) develops machine-code translation; [ExoUI](https://github.com/Garyu-tt/ExoUI) develops shared native visual components. Together they inform the longer-term Exodus direction in the [Mirbi ecosystem](https://github.com/Garyu-tt/Garyu-tt).

The Exoboot/Skrillex Linux experiments do not establish this repository's Horizon/FreeBSD coexistence. Each integration needs its own pinned inputs, ownership contracts and physical evidence. The immediate work is to close existing review and acceptance gaps before broader desktop and gaming claims. [Roadmap](docs/public/ROADMAP.md).

## Credits and component licenses

Cooler3D and the 4IFIR community retain their original credit. The inherited work of Atmosphère, Hekate, libnx, RetroNX, Ultrahand, uLaunch, CorkDeck/Autorun and other contributors is documented in [Credits](docs/public/CREDITS.md), the [original license ledger](docs/LICENSES.md) and [Third-party notices](docs/public/THIRD_PARTY_NOTICES.md).

There is no single new license grant for the entire tree. The shell's GPL-2.0-only terms, the prepared donor notices and each component's existing terms remain in place. EXODUS is independent of Nintendo, Valve and FreeBSD.

[Issues](https://github.com/Garyu-tt/EXODUSx1/issues) · [Open PRs](https://github.com/Garyu-tt/EXODUSx1/pulls) · [Actions](https://github.com/Garyu-tt/EXODUSx1/actions) · [Releases](https://github.com/Garyu-tt/EXODUSx1/releases)
