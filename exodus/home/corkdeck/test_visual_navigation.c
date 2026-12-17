// SPDX-License-Identifier: GPL-2.0-only
/* Synthetic presentation contract. No SDL, libnx, files, services or launches. */
#include "visual_navigation.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static void route_preservation(void)
{
    unsigned seen[PAGE_COUNT] = {0};
    struct exodus_home_nav nav = {0};
    assert(EXODUS_ROOT_COUNT == 5);
    assert(PAGE_LIBRARY == 0 && PAGE_APPLICATIONS == 1 && PAGE_SETTINGS == 2);
    assert(PAGE_TERMINAL == 3 && PAGE_SSH == 4 && PAGE_RUNTIME == 5 && PAGE_EXIT == 6);
    assert(exodus_roots[EXODUS_ROOT_TOOLS].count == 2);
    assert(exodus_roots[EXODUS_ROOT_TOOLS].pages[0] == PAGE_TERMINAL);
    assert(exodus_roots[EXODUS_ROOT_TOOLS].pages[1] == PAGE_SSH);
    assert(strcmp(exodus_pages[PAGE_TERMINAL].nro,
                  "sdmc:/switch/exodus-terminal/exodus-terminal.nro") == 0);
    assert(strcmp(exodus_pages[PAGE_SSH].nro,
                  "sdmc:/switch/exodus-ssh/exodus-ssh.nro") == 0);
    for (unsigned root = 0; root < EXODUS_ROOT_COUNT; ++root) {
        assert(exodus_roots[root].count >= 1 && exodus_roots[root].count <= 5);
        assert(exodus_home_select_root(&nav, root));
        /* Choosing a root and the first A never yield an executable page. */
        assert(nav.in_rows == 0);
        assert(exodus_home_activate(&nav) == PAGE_COUNT);
        for (unsigned row = 0; row < exodus_roots[root].count; ++row) {
            assert(exodus_home_select_row(&nav, row));
            unsigned page = exodus_home_page(&nav);
            assert(page < PAGE_EXIT && !seen[page]);
            ++seen[page];
            assert(exodus_home_activate(&nav) == page); /* Separate explicit A. */
        }
    }
    for (unsigned page = 0; page < PAGE_EXIT; ++page) assert(seen[page] == 1);
    assert(seen[PAGE_EXIT] == 0);
    assert(exodus_home_back(&nav) == 0); /* Row focus to the root rail. */
    assert(exodus_home_back(&nav) == 1); /* Exit is an ordinary B action. */
}
static void inspect_and_remember(void)
{
    struct exodus_home_nav nav = {0};
    exodus_home_select_root(&nav, EXODUS_ROOT_TOOLS);
    assert(exodus_home_activate(&nav) == PAGE_COUNT);
    assert(exodus_home_page(&nav) == PAGE_TERMINAL);
    exodus_home_step(&nav, 1);
    assert(exodus_home_page(&nav) == PAGE_SSH);
    exodus_home_step(&nav, 1); /* No wrap to another tool/route. */
    assert(exodus_home_page(&nav) == PAGE_SSH);
    assert(exodus_home_back(&nav) == 0);
    exodus_home_step(&nav, 1);
    assert(nav.root == EXODUS_ROOT_RUNTIME && nav.in_rows == 0);
    exodus_home_step(&nav, -1);
    assert(exodus_home_page(&nav) == PAGE_SSH); /* Row remembered per group. */
    assert(exodus_home_activate(&nav) == PAGE_COUNT);
    assert(exodus_home_activate(&nav) == PAGE_SSH);
    exodus_home_select_root(&nav, EXODUS_ROOT_LIBRARY);
    exodus_home_step(&nav, -1);
    assert(nav.root == EXODUS_ROOT_LIBRARY);
    exodus_home_select_root(&nav, EXODUS_ROOT_SETTINGS);
    exodus_home_step(&nav, 1);
    assert(nav.root == EXODUS_ROOT_SETTINGS);
}
static void invalid_inputs(void)
{
    struct exodus_home_nav nav = {0}, before = nav;
    assert(!exodus_home_select_root(&nav, EXODUS_ROOT_COUNT));
    assert(!exodus_home_select_root(&nav, UINT_MAX));
    assert(!exodus_home_select_row(&nav, UINT_MAX));
    exodus_home_step(&nav, 0);
    exodus_home_step(&nav, INT_MIN);
    assert(memcmp(&nav, &before, sizeof(nav)) == 0);
    assert(exodus_home_page(NULL) == PAGE_COUNT);
    assert(exodus_home_activate(NULL) == PAGE_COUNT);
    assert(!exodus_home_select_root(NULL, 0));
    assert(!exodus_home_select_row(NULL, 0));
    assert(!exodus_home_back(NULL));
    exodus_home_step(NULL, 1);
    nav.root = UINT_MAX;
    before = nav;
    assert(exodus_home_page(&nav) == PAGE_COUNT);
    assert(exodus_home_activate(&nav) == PAGE_COUNT);
    assert(!exodus_home_back(&nav));
    assert(!exodus_home_select_row(&nav, 0));
    exodus_home_step(&nav, 1);
    assert(memcmp(&nav, &before, sizeof(nav)) == 0);
    nav.root = EXODUS_ROOT_TOOLS;
    nav.row[EXODUS_ROOT_TOOLS] = UINT_MAX;
    nav.in_rows = 1;
    assert(exodus_home_page(&nav) == PAGE_COUNT);
    assert(exodus_home_activate(&nav) == PAGE_COUNT);
    exodus_home_step(&nav, 1);
    assert(exodus_home_page(&nav) == PAGE_TERMINAL);
}
int main(void)
{
    route_preservation();
    inspect_and_remember();
    invalid_inputs();
    puts("EXODUS visual navigation: five roots, preserved routes, explicit open, invalid input PASS");
    return 0;
}
