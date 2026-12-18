# Status and evidence

Snapshot: **19 December 2026**. Default `main`: [`eb12bbad256535212c3a5b8760a8f7698a9d80b5`](https://github.com/Garyu-tt/EXODUSx1/commit/eb12bbad256535212c3a5b8760a8f7698a9d80b5). Its latest commit is the 26 November documentation update.

| Track | Verified source or record | Boundary |
| --- | --- | --- |
| Kernel Bridge R01–R07 | [Merged #340](https://github.com/Garyu-tt/EXODUSx1/pull/340), [`tools/kernel_bridge/`](../../tools/kernel_bridge/) | Host-reference admission, provider/process contracts, supervisor, shell and compositor. Not physical kernel coexistence. |
| Compositor | [R07 specification](../exodus/KERNEL_BRIDGE_R07.md), [host CI](../../.github/workflows/kernel-bridge-compositor.yml) | 16 bounded opaque surfaces in one trusted process. Not KWin/Wayland, client isolation or GPU acceleration. |
| Catalog and native shell | [Catalog guide](../../exodus/README.md), [shell guide](../../exodus/home/corkdeck/README.md) | Metadata, guarded adapters and build paths. A row is not a successful application launch; host smoke is not console acceptance. |
| Shared R02 Home | Draft [#428](https://github.com/Garyu-tt/EXODUSx1/pull/428), `05437946dfe9ac1b08d72346bc204d9fa29d69ed` | Reports host SDL capture, reproducible NRO/ELF builds and CI closure. No Switch execution, HOME replacement or native OS binding. |
| A57/FreeBSD integration | Drafts [#423](https://github.com/Garyu-tt/EXODUSx1/pull/423) and [#422](https://github.com/Garyu-tt/EXODUSx1/pull/422) | Reference/QEMU acceptance work with branch-specific inputs; not merged main and not physical Switch evidence. |
| Known review fixes | Draft [#425](https://github.com/Garyu-tt/EXODUSx1/pull/425) and [#426](https://github.com/Garyu-tt/EXODUSx1/pull/426) | Observer identity and workspace-status checks remain separate pending work, not silently included here. |

## Physical acceptance still required

The present record does not confirm simultaneous resident Horizon/FreeBSD operation, SSH while a native Switch game runs, GPU/HID transfer, recovery across those transitions, or a full Steam/Gamescope/KDE session on physical Switch. The Exoboot/Skrillex diagnostic Linux result belongs to a different integration path.

The [historical overview](../history/README_EXODUS_20261126.en.md) preserves the older research map. This presentation change edits documentation only; it performs no firmware installation and adds no hardware result. [Documentation index](../README.md).
