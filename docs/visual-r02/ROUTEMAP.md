# Visual R02 route preservation

The Home adapter groups the existing `shell_menu.h` identities. It introduces
no launcher provider, remote command, owner state or new fixed tool path.

| Home root | Existing page ID | Existing dispatch |
| --- | --- | --- |
| Library | `PAGE_LIBRARY = 0` | `show_library(..., SECTION_LIBRARY)` |
| Applications | `PAGE_APPLICATIONS = 1` | `show_library(..., SECTION_APPLICATIONS)` |
| Tools | `PAGE_TERMINAL = 3`, `PAGE_SSH = 4` | Existing `open_tool()` and fixed NRO paths |
| Runtime | `PAGE_RUNTIME = 5` | Existing `open_windows_runtime()` |
| Settings | `PAGE_SETTINGS = 2` | Existing read-only `show_settings()` |
| Ordinary Exit action | `PAGE_EXIT = 6` | B from the root rail returns to the loader |

There are exactly five visible Home roots. The Tools context has two rows;
every other context has one. Plus retains the existing Control Center. B in
context returns to roots before it can exit. Each root remembers its row.

Selection and direction changes update presentation only. A on a root enters
its context. A on a context row or the separate Open control requests the
selected existing page; launch confirmation and eligibility remain with the
original handlers. The independent navigation fixture executed successfully
under C11 with assertions active, including invalid-root/row/direction cases.

This regrouping applies to the standalone shell Home. Existing library,
settings, dialog and runtime application layouts retain their donor routing and
input owners; it is not a rewrite of those applications.
