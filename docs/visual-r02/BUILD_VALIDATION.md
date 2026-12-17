# Exodus Visual R02 — executed build and validation

The reviewed frontend builds as the existing standalone SDL host program and
as an ordinary Switch NRO. The NRO and ELF matched byte-for-byte across two
different build directories, including a directory containing a space. These
results validate compilation, selected synthetic behavior and file structure.
No Switch execution, installation, firmware write or native launch was performed.

This record supersedes the **pre-build handoff status** preserved in
`exodus/home/corkdeck/VISUAL_R02.md`. The implementation and imported resources
were not changed after the source gate described below.

## Source identities

| Input | Exact identity |
| --- | --- |
| Exodus base commit | `eb12bbad256535212c3a5b8760a8f7698a9d80b5` |
| Exodus base tree | `0a02122f2317c9fcd7d0807385740d0ec7cb2e11` |
| Pinned CorkDeck donor | `adc0b52284e9e57d18808427a770a2a162c76bf0` |
| Reviewed source manifest SHA-256 | `3f0935881da6d19b8e3fcde36d4f82b0500469c47d1e6c08d7e39aae97d275d9` |
| Exoboot presentation source base | `46b741f4f51efd6525c22e1aa53caa2538a34815` |
| Exoboot presentation source base tree | `1fc66187ea6d02de73d71b5883c1e23045754609` |
| Original R01 asset commit | `cf9ff9b9ada756b3314d289116637a037e3af9f6` |
| Imported-file manifest SHA-256 | `969da923b78d13ecd4cdbda2d6ae045c2129befab8c7ec6370f0da311afcfbcd` |

The R02 presentation source was an isolated worktree when imported. Its base
commit is not a claim that the new renderer already existed at that commit.
`visual_r02/IMPORT_MANIFEST.json` pins all 127 imported files individually.
The `EXV_OP_*` command-name correction prevents a C enumerator collision with
the `EXV_CLOSE` icon; numeric operations, asset IDs and geometry remain unchanged.

## Executed checks

| Check | Actual result |
| --- | --- |
| Navigation fixture, C11 `-O2 -Wall -Wextra -Werror`, assertions active | PASS, compile/run exit 0 |
| Existing SDL host build | PASS, exit 0, 24.324 s |
| Existing `--smoke`, SDL dummy video/audio | PASS, exit 0, one Home frame rendered |
| Host native Switch target | Expected unavailable exit 1 |
| Invalid relative Homebrew target | Expected rejected exit 2 |
| Host native observation | Expected exit 1 with exactly `{"status":"unknown"}` |
| Existing NRO reproducibility script | PASS, two builds, ELF and NRO byte-identical, 52.653 s total |
| Existing NRO structural checker | Valid artifact exit 0; magic-only truncated fixture rejected with exit 1 |
| Existing release metadata checker | PASS: title, author, version, asset bounds; no embedded icon or RomFS |
| Linked presentation symbols | `exodus_draw_focus_frame`, `exodus_visual_icon`, `exv_cache_get` present |
| Superseded animated-border symbols | `ui_animated_border`, `border_arc`, `border_tint` absent |
| Synthetic host frame capture | PASS, 1280×720, unchanged host executable |

The fixture checks five roots, preserved page IDs and fixed tool paths,
selection versus explicit opening, remembered rows, ordinary Exit and invalid
input. It does not simulate successful execution on a console. The NRO checker
also explicitly reports that execution has not been verified.

The first host smoke attempt stopped in the dynamic loader because the private
PulseAudio library directory was missing from `LD_LIBRARY_PATH`. The private
environment was completed with that directory and `libatomic1`; the same host
binary then passed. The original failed logs and receipt were retained. No
application source was altered for this correction.

Both NRO builds emitted 48 `-Wmissing-field-initializers` warnings each, all in
the pinned libnx headers (`hipc.h`, `cmif.h`, `caps.h`, `error.h`). Full logs retain
all 96 occurrences. This is not a warning-free build claim. The initial host
link also warned about the then-missing private `libatomic.so.1`; completing the
runtime dependencies did not require rebuilding the executable.

## Artifacts

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Experimental `Exodus.nro` | 9,465,912 | `6e04317abcfa9237a06195c093f534c1725d40f1235a6abab3a12d8c5dd41b28` |
| `exodus-shell.elf` | 21,952,728 | `225396740d60e79ea2989510194a0a70c4e7c3f4d4153952af37d987325b00da` |
| Host `exodus-shell` | 490,344 | `ba1c2e3a1f78749bcc23d5d3c6430ec55cfe0bd43ab10d4ffd73f96bb66836b5` |
| Complete build evidence archive | 328,575 | `7bd9a5f260ba5edf57b14cbf359b2c76ff98bba2edab8eafeb39a9e56e7e168e` |

The NRO retains the existing NACP version `0.10.0`. “Visual R02” identifies
this presentation delta; it does not declare a new platform release or a HOME
replacement. The ELF is an AArch64 little-endian position-independent executable.

## Toolchains and reproduction

All work ran on `mirbi-linux` in a dedicated build directory. Debian packages
were downloaded and extracted into a private sysroot; no packages were globally
installed. Host GCC was Debian `14.2.0-19`. Host SDL2/SDL2_ttf/libpng/libturbojpeg
versions were `2.32.4 / 2.24.0 / 1.6.48 / 2.1.5`.

The Switch SDK came from the exact image digest already pinned by upstream CI:

```text
devkitpro/devkita64@sha256:1fc388c3a0d34bd2045a6dadcb1020e069d5f876a187fd705de14b4440c00282
linux/amd64 manifest sha256:82575ea78651b530b2e232bb3799cfd1fe331514e053d5f724bb4b28191fb79d
```

The four image layers were checked against their advertised size and SHA-256.
Only the private SDK/package metadata subtree was extracted. No Docker daemon,
system `/opt` modification or SDK installation on the owner's laptop was used.
The compiler reported devkitA64 GCC `15.2.0`; target SDL2/SDL2_ttf/libpng/libturbojpeg
versions were `2.28.5 / 2.22.0 / 1.6.48 / 2.1.2`.

With the pinned donor and the upstream SDK dependencies available, the existing
repository paths remain the build interface:

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror \
  exodus/home/corkdeck/test_visual_navigation.c -o "$BUILD_DIR/navigation-test"
"$BUILD_DIR/navigation-test"
sh exodus/home/corkdeck/build-host.sh "$CORKDECK_SOURCE" "$BUILD_DIR/exodus-shell"
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
  "$BUILD_DIR/exodus-shell" "$FONT_FILE" --smoke
sh exodus/home/corkdeck/verify-repro.sh "$EXODUS_SOURCE" "$CORKDECK_SOURCE" "$BUILD_DIR/switch"
python3 exodus/home/corkdeck/check-release-nro.py "$BUILD_DIR/switch/exodus-shell.nro"
```

Use an existing writable output directory and the environment described in the
upstream build documentation. The private server recipe additionally relocates
literal `/opt/devkitpro` paths from pkg-config output to the owned SDK prefix;
it does not modify source files or SDK metadata. The exact bootstrap, runner,
package pins, full logs, source gate and 75 evidence-file hashes are retained in
the evidence archive. `validation.json` records the compact result identities.

## Actual synthetic host frame

![Synthetic host SDL Home frame; not a Switch or NRO runtime capture](host-synthetic.png)

This is the actual first frame from the unchanged host executable with SDL's
dummy display. A QA-only preload read the renderer before `SDL_RenderPresent`
and saved a BMP. The PNG is a lossless format conversion with pixel identity
checked; nothing was redrawn or overlaid. No input was injected. The five root
bands, three columns, two-line row, Inspector, explicit Open action and footer
fit without visible clipping or overlap at 1280×720. “Linux”, “No battery” and
“Unavailable” are the existing host observation results, not Switch telemetry.

The image does not establish device performance, physical touch/DPI behavior,
all modal/launcher layouts, renderer-reset behavior or controller acceptance.
Those checks remain pending on the target platform.
