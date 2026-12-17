# EXODUS Home visual R02

This frontend delta is based on `Garyu-tt/EXODUSx1` commit
`eb12bbad256535212c3a5b8760a8f7698a9d80b5`. It continues to use the prepared,
pinned CorkDeck SDL input/drawing implementation at
`adc0b52284e9e57d18808427a770a2a162c76bf0`. It does not import the Exoboot
firmware runtime, a settings owner, a transport or a second launcher backend.

## Home and navigation

The Home view has three persistent columns: five root bands, context rows and
an Inspector with a separate Open action. The existing page IDs and handlers
are preserved:

| Visible root | Existing pages | Existing handler |
| --- | --- | --- |
| Library | `PAGE_LIBRARY` | `show_library(..., SECTION_LIBRARY)` |
| Applications | `PAGE_APPLICATIONS` | `show_library(..., SECTION_APPLICATIONS)` |
| Tools | `PAGE_TERMINAL`, `PAGE_SSH` | `open_tool()` with the existing fixed NRO paths |
| Runtime | `PAGE_RUNTIME` | `open_windows_runtime()` |
| Settings | `PAGE_SETTINGS` | `show_settings()` |

`PAGE_EXIT` remains an ordinary B/Exit action, not another root. Selecting a
root or row updates the Inspector without requesting a launch. A on a root
enters its rows; A in rows or the distinct Open control requests the original
page. B first returns from rows to roots. Each root remembers its selected row.
The original library confirmations, inventory checks, NRO/PE checks, runtime
queued-job checks and native launch permissions are unchanged.

The existing Plus Control Center remains available. The Home header shows the
battery snapshot and its age. Platform, firmware and network values come from
the existing read-only settings adapter. They are read on entering Home,
returning from a section or explicit X/Refresh; there is no new polling worker
or system setter. Unavailable services retain their original unavailable text.
Home shows the existing Shell 0.10.0 version with the Visual R02 designation.
The EXODUS glyph is the shared R01 semantic asset, not a newly claimed original
EXODUS brand mark.

## Shared presentation resources

`visual_r02/IMPORT_MANIFEST.json` records the SHA-256 and size of each imported
source file. The SVG sources, generated vector commands, tokens, conversion
script and portable raster/cache implementation are copied byte-for-byte from
the isolated Exoboot visual R02 source. The manifest explicitly identifies that
worktree as an uncommitted integration source at import time, rather than
claiming a published commit. Original R01 assets are pinned to
`cf9ff9b9ada756b3314d289116637a037e3af9f6`.

The SDL presenter applies the shared Obsidian palette to the existing `ui`
colors. It owns only rendering resources: a 192 KiB CPU image cache and at most
24 SDL textures with 384 KiB of pixel payload, excluding driver overhead. Icons
are rasterized at their requested logical destination size with 4×4 coverage,
nonzero fill and round strokes. The 52px root icons are not enlarged 24px images.
`SDL_UpdateTexture` copies the borrowed CPU pixels before the next cache call;
cached textures do not retain pointers to raster storage. All presenter
textures and CPU entries are released before `ui_quit()`.

The donor uses a fixed 1280×720 logical renderer. This change does not claim
physical high-DPI rasterization or alter the donor's window, controller,
touch, text, focus-frame or snapshot owners. Nested settings/dialog/library
layouts still use their original donor components and existing TTF. A common
font or a fully redesigned runtime application is not claimed. SDL renderer
reset/suspend and device frame-time acceptance require runtime validation.

Project-derived code and assets retain their GPL-2.0-only notices. The Lucide
wind geometry's ISC notice is retained in
`visual_r02/design/exoboot-vector-r01/LICENSES.md`. The existing donor preparation
and release-source licensing procedure is unchanged.

## Build and validation

The existing `build-host.sh` and `build-switch.sh` now compile two additional
presentation translation units: `visual_presenter.c` and the imported
`vector_cache.c`. No compiler flags, toolchain, dependencies or provider source
are replaced. Use the repository's existing build instructions and pinned donor.

The new `test_visual_navigation.c` is a synthetic, standalone C fixture for
five-root composition, full preservation of the original page IDs/tool paths,
selection versus explicit opening, remembered rows, ordinary Exit and invalid
inputs. After the independent review/build gate, its intended command is:

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror \
  exodus/home/corkdeck/test_visual_navigation.c \
  -o /tmp/exodus-visual-navigation
/tmp/exodus-visual-navigation
```

At this handoff, this new fixture, the SDL preview and the Switch target have
**not been compiled or run**. Source review and runtime results must be recorded
separately. Earlier operator photos of the upstream R10 shell do not validate
this R02 visual delta. No physical device, launch or firmware action was used
while preparing it.
