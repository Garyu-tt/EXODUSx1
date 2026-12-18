# Roadmap

Acceptance milestones, not release dates. [Current evidence](STATUS.md).

1. **Close existing reviews:** verify the pinned Kernel Bridge, shell and provider changes independently, retaining failed or unavailable results. Review identity and workspace admission fixes before declaring those paths accepted.
2. **Prove the physical foundation:** demonstrate a recoverable resident Horizon/FreeBSD path, explicit memory/IRQ/device ownership and bounded service exchange on a stated console revision. Host, QEMU and reference FreeBSD tests remain separate gates.
3. **Qualify coexistence:** show native application lifecycle, SSH continuity, GPU/HID release and reacquisition, saves and recovery across repeated transitions.
4. **Build the user environment:** advance original upstream Steam/Gamescope/KDE components only after their CPU, ABI, graphics, input and service dependencies are satisfied. Catalog imports alone do not qualify application compatibility.
5. **Connect the ecosystem deliberately:** pin any Exoboot, Skrillex and ExoUI integration, preserve each component's licenses and measure the resulting system. Do not equate the broader Exodus direction with a released OS.

Design sources: [architecture #103](https://github.com/Garyu-tt/EXODUSx1/issues/103), [SteamOS/FreeBSD #105](https://github.com/Garyu-tt/EXODUSx1/issues/105), [hardware acceptance map #349](https://github.com/Garyu-tt/EXODUSx1/pull/349). [Open pull requests](https://github.com/Garyu-tt/EXODUSx1/pulls) keep branch-specific scope visible.
