// SPDX-License-Identifier: GPL-2.0-only
#ifndef EXODUS_VISUAL_NAVIGATION_H
#define EXODUS_VISUAL_NAVIGATION_H
#include "shell_menu.h"

/* Presentation grouping only. The original PAGE_* ABI and every existing
 * launch/settings handler remain owned by shell_menu/settings_preview. */
enum exodus_visual_root {
    EXODUS_ROOT_LIBRARY, EXODUS_ROOT_APPLICATIONS, EXODUS_ROOT_TOOLS,
    EXODUS_ROOT_RUNTIME, EXODUS_ROOT_SETTINGS, EXODUS_ROOT_COUNT
};
struct exodus_home_nav {
    unsigned root, row[EXODUS_ROOT_COUNT], in_rows;
};
struct exodus_root_info {
    const char *name, *description;
    unsigned pages[2], count;
};
static const struct exodus_root_info exodus_roots[EXODUS_ROOT_COUNT] = {
    {"Library", "Installed games and catalog entries", {PAGE_LIBRARY, PAGE_COUNT}, 1},
    {"Applications", "Independent Homebrew applications", {PAGE_APPLICATIONS, PAGE_COUNT}, 1},
    {"Tools", "Existing Terminal and SSH applications", {PAGE_TERMINAL, PAGE_SSH}, 2},
    {"Runtime", "Installed Windows runtime launcher", {PAGE_RUNTIME, PAGE_COUNT}, 1},
    {"Settings", "Read-only system settings and status", {PAGE_SETTINGS, PAGE_COUNT}, 1}
};
static inline unsigned exodus_home_page(const struct exodus_home_nav *nav)
{
    if (!nav || nav->root >= EXODUS_ROOT_COUNT ||
        nav->row[nav->root] >= exodus_roots[nav->root].count) return PAGE_COUNT;
    return exodus_roots[nav->root].pages[nav->row[nav->root]];
}
static inline int exodus_home_select_root(struct exodus_home_nav *nav, unsigned root)
{
    if (!nav || root >= EXODUS_ROOT_COUNT) return 0;
    nav->root = root; nav->in_rows = 0;
    if (nav->row[root] >= exodus_roots[root].count) nav->row[root] = 0;
    return 1;
}
static inline int exodus_home_select_row(struct exodus_home_nav *nav, unsigned row)
{
    if (!nav || nav->root >= EXODUS_ROOT_COUNT || row >= exodus_roots[nav->root].count) return 0;
    nav->row[nav->root] = row; nav->in_rows = 1;
    return 1;
}
static inline void exodus_home_step(struct exodus_home_nav *nav, int direction)
{
    if (!nav || nav->root >= EXODUS_ROOT_COUNT || (direction != -1 && direction != 1)) return;
    if (nav->in_rows) {
        unsigned *row = &nav->row[nav->root];
        if (*row >= exodus_roots[nav->root].count) *row = 0;
        else if (direction < 0 && *row) --*row;
        else if (direction > 0 && *row + 1 < exodus_roots[nav->root].count) ++*row;
    } else {
        unsigned root = nav->root;
        if (direction < 0 && root) --root;
        else if (direction > 0 && root + 1 < EXODUS_ROOT_COUNT) ++root;
        exodus_home_select_root(nav, root);
    }
}
/* A in the root rail enters its rows. A in rows is an explicit open
 * request. Neither selection nor movement returns an executable request. */
static inline unsigned exodus_home_activate(struct exodus_home_nav *nav)
{
    unsigned page = exodus_home_page(nav);
    if (page == PAGE_COUNT) return PAGE_COUNT;
    if (!nav->in_rows) { nav->in_rows = 1; return PAGE_COUNT; }
    return page;
}
static inline int exodus_home_back(struct exodus_home_nav *nav)
{
    if (!nav || nav->root >= EXODUS_ROOT_COUNT) return 0;
    if (nav->in_rows) { nav->in_rows = 0; return 0; }
    return 1; /* Ordinary Exit action, never a sixth root. */
}
#endif
