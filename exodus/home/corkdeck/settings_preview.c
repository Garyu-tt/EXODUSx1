// SPDX-License-Identifier: GPL-2.0-only
/* Standalone EXODUS settings proof: uses the original CorkDeck drawing/input
 * engine, not the Wine launcher. No system settings writes; guarded launch requests. */
#define SDL_MAIN_HANDLED
#include "launcher_ui.h"
#include "horizon_settings.h"
#include "library_catalog.h"
#include "native_launch.h"
#include "native_target.h"
#include "horizon_session.h"
#ifdef __SWITCH__
#include "library_state.h"
#endif
#include "library_filter.h"
#include "shell_menu.h"
#include "visual_navigation.h"
#include "visual_presenter.h"
#include "control_metrics.h"
#include "launcher_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FONT_LIMIT (8 * 1024 * 1024)

static void *load_font(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    void *bytes = malloc(FONT_LIMIT + 1);
    if (!bytes) { fclose(f); return NULL; }
    *size = fread(bytes, 1, FONT_LIMIT + 1, f);
    int ok = !ferror(f) && *size > 0 && *size <= FONT_LIMIT;
    fclose(f);
    if (!ok) { free(bytes); return NULL; }
    return bytes;
}

/* Shell-owned header. The donor retains input, dialogs and footer hitboxes. */
static void exodus_header(struct ui *ui, const char *title, const char *context)
{
    exodus_visual_header(ui, title, context);
}

static void set_row(struct ui_row *row, int group, const char *label,
                    const char *value, const char *help)
{
    memset(row, 0, sizeof(*row));
    row->group = group;
    row->kind = UI_ROW_INFO;
    snprintf(row->label, sizeof(row->label), "%s", label);
    snprintf(row->value, sizeof(row->value), "%s", value);
    row->help = help;
}

static void settings_snapshot(struct ui_row rows[9])
{
    struct exodus_settings s;
    exodus_read_settings(&s);
#ifndef __SWITCH__
    int percentage = -1;
    SDL_PowerState state = SDL_GetPowerInfo(NULL, &percentage);
    if (state == SDL_POWERSTATE_NO_BATTERY)
        snprintf(s.battery, sizeof(s.battery), "No battery");
    else if (percentage >= 0 && percentage <= 100)
        snprintf(s.battery, sizeof(s.battery), "%d%%", percentage);
#endif
#ifdef __SWITCH__
    set_row(&rows[0], 0, "Platform", "Nintendo Switch / Horizon", "Native libnx build.");
#else
    set_row(&rows[0], 0, "Platform", SDL_GetPlatform(), "Reported by SDL.");
#endif
    set_row(&rows[1], 0, "Firmware", s.firmware, "Horizon set:sys.");
    set_row(&rows[2], 0, "Battery", s.battery, "Horizon PSM, or SDL on host.");
    set_row(&rows[3], 0, "Runtime", "Standalone", "No Wine launcher linked.");
    set_row(&rows[4], 1, "Network", s.network, "NIFM connection status.");
    set_row(&rows[5], 1, "Wi-Fi", s.wifi, "NIFM wireless enable state.");
    set_row(&rows[6], 1, "Bluetooth", s.bluetooth, "System Bluetooth enable flag.");
    set_row(&rows[7], 2, "Brightness", s.brightness, "LBL brightness setting, not measured luminance.");
    set_row(&rows[8], 2, "Performance", s.performance, "APM mode; no clock or voltage writes.");
}

/* Eight visible covers at most; cache rebuilt only on filter/page changes. */
struct cover_slot { SDL_Texture *texture; int width, height; };

static void clear_covers(struct cover_slot covers[8])
{
    for (int i = 0; i < 8; ++i) {
        if (covers[i].texture) SDL_DestroyTexture(covers[i].texture);
        covers[i] = (struct cover_slot){0};
    }
}

static void load_cover(struct ui *ui, const char *path, struct cover_slot *slot)
{
    struct launcher_icon icon = {0};
    if (!exodus_artwork_path(path) || !launcher_image_load(path, &icon)) return;
    if (launcher_icon_fit(&icon, 256)) {
        slot->texture = SDL_CreateTexture(ui->renderer, SDL_PIXELFORMAT_RGBA32,
                                          SDL_TEXTUREACCESS_STATIC, icon.width, icon.height);
        if (slot->texture && SDL_UpdateTexture(slot->texture, NULL, icon.data, icon.width * 4)) {
            SDL_DestroyTexture(slot->texture);
            slot->texture = NULL;
        }
        slot->width = icon.width;
        slot->height = icon.height;
    }
    launcher_icon_free(&icon);
}

static size_t filter_cards(const struct exodus_library *library, enum exodus_filter filter,
                           enum exodus_section section, const unsigned char *favorites, struct exodus_card_index *cards)
{
    size_t count = 0;
    for (size_t n = 0; n < exodus_library_count(library); ++n) {
        const char *provider=exodus_library_provider(library,n);
        if (!exodus_section_matches(section,provider)) continue;
        if (filter!=FILTER_FILES && exodus_library_group_representative(library,n)!=n) continue;
        uint64_t recent = exodus_library_last_played(library, n);
        if (filter==FILTER_FILES ? exodus_library_is_discovered(library,n) :
            exodus_filter_matches(filter, provider, favorites[n], recent))
            cards[count++] = (struct exodus_card_index){n, recent};
    }
    if (filter == FILTER_RECENT) qsort(cards, count, sizeof(*cards), exodus_recent_compare);
    return count;
}

static int show_library(struct ui *ui, const char *path, enum exodus_section section)
{
    const char *heading=section==SECTION_APPLICATIONS ? "Applications" : "EXODUS Library";
    struct exodus_library *library = exodus_library_open(path);
    size_t total = exodus_library_count(library), selection = 0, count = total;
    int handoff = 0;
    if (!total) {
        const char *status = exodus_library_status(library);
        ui_message(ui, heading, strcmp(status, "Ready") == 0 ? "Empty catalog" : status);
        exodus_library_close(library);
        return 0;
    }
#ifdef __SWITCH__
    const char *state_a="sdmc:/switch/exodus-shell/library-state.0";
    const char *state_b="sdmc:/switch/exodus-shell/library-state.1";
    struct exodus_state state={0};
    exodus_state_open(&state,state_a,state_b);
    if (!state.writable)
        ui_message(ui,"Favorites","Preferences unreadable. Session only; snapshots preserved.");
#endif
    unsigned char *favorites = calloc(total, 1);
    struct exodus_card_index *cards = calloc(total, sizeof(*cards));
    struct cover_slot covers[8] = {{0}};
    size_t cached_page = (size_t)-1;
    enum exodus_filter filter = FILTER_ALL;
    if (!favorites || !cards) {
        ui_message(ui, heading, "Not enough memory");
        goto done;
    }
#ifdef __SWITCH__
    for (size_t n=0;n<total;++n) {
        char canonical[17];
        const uint64_t group=exodus_library_declared_group_id(library,n);
        const char *provider=group?"EVCSGroup":exodus_library_provider(library,n);
        const char *id=group?exodus_state_group_key(group,canonical):
            exodus_state_identity(provider,exodus_library_id(library,n),canonical);
        const struct exodus_state_row *row=exodus_state_find(&state,provider,id);
        if (row) favorites[n]=row->favorite;
    }
#endif
    count = filter_cards(library, filter, section, favorites, cards);
    if (section==SECTION_LIBRARY && strstr(exodus_library_discovery_status(library),"metadata rejected"))
        ui_message(ui,heading,"Owner metadata rejected. Individual game files remain visible.");
    const struct ui_hint hints[] = {
        {UI_A, "A: Open"}, {UI_B, "B: Back"}, {UI_L, "L: Previous"}, {UI_R, "R: Next"},
        {UI_X, "X: Favorite"}, {UI_Y, "Y: Filter"}
    };
    ui_start_screen(ui);
    while (ui_begin_frame(ui)) {
        struct ui_input input;
        while (ui_poll(ui, &input)) {
            size_t previous = selection;
            if (input.button == UI_B) goto done;
            if (input.button == UI_Y) {
                filter = exodus_section_next_filter(section,filter);
                count = filter_cards(library, filter, section, favorites, cards);
                selection = 0;
                cached_page = (size_t)-1;
                continue;
            }
            if (!count) continue;
            size_t index = cards[selection].index;
            if (input.button == UI_X) {
                size_t rep=exodus_library_group_representative(library,index);
                unsigned char value=!favorites[rep];
                for (size_t n=0;n<total;++n)
                    if (exodus_library_group_representative(library,n)==rep) favorites[n]=value;
#ifdef __SWITCH__
                if (state.writable) {
                    char canonical[17];
                    const uint64_t group=exodus_library_declared_group_id(library,index);
                    const char *provider=group?"EVCSGroup":exodus_library_provider(library,index);
                    const char *id=group?exodus_state_group_key(group,canonical):
                        exodus_state_identity(provider,exodus_library_id(library,index),canonical);
                    struct exodus_state_row *row=exodus_state_get(&state,provider,id);
                    if (row) {
                        row->favorite=favorites[index];
                        if (!exodus_state_save(&state,state_a,state_b)) {
                            state.writable=0;
                            ui_message(ui,"Favorites","Cannot save preferences. Session only.");
                        }
                    } else ui_message(ui,"Favorites","Favorite kept for this session only.");
                }
#endif
                if (filter == FILTER_FAVORITES) {
                    count = filter_cards(library, filter, section, favorites, cards);
                    if (selection >= count) selection = count ? count - 1 : 0;
                    cached_page = (size_t)-1;
                }
                continue;
            }
            if (input.button == UI_LEFT && selection > 0) selection--;
            if (input.button == UI_RIGHT && selection + 1 < count) selection++;
            if (input.button == UI_UP && selection >= 4) selection -= 4;
            if (input.button == UI_DOWN && selection + 4 < count) selection += 4;
            if (input.button == UI_L && selection >= 8) selection -= 8;
            if (input.button == UI_R && selection / 8 < (count - 1) / 8) {
                selection += 8;
                if (selection >= count) selection = count - 1;
            }
            if (input.button == UI_A) {
                char detail[640];
                const char *id = exodus_library_id(library, index);
                struct exodus_execution_target target = exodus_library_execution_target(library,index);
                enum exodus_route route = exodus_backend_route(target,id);
#ifdef __SWITCH__
                char result[256];
                if (route == EXODUS_ROUTE_SWITCH || route == EXODUS_ROUTE_HOMEBREW ||
                    route == EXODUS_ROUTE_WINDOWS || route == EXODUS_ROUTE_STEAM) {
                    snprintf(detail, sizeof(detail), "Target: %s\n%.500s", exodus_route_name(route), id);
                    if (route==EXODUS_ROUTE_SWITCH) {
                        size_t used=strlen(detail);
                        if (used+2<sizeof(detail)) {
                            detail[used++]='\n'; detail[used]=0;
                            exodus_library_native_detail(library,index,detail+used,sizeof(detail)-used);
                        }
                    }
                    if (ui_confirm(ui, exodus_library_title(library, index), detail,
                                   route == EXODUS_ROUTE_STEAM ? "Open library" : "Launch")) {
                        if (exodus_launch(route, id, result)) { handoff = 1; goto done; }
                        ui_message(ui, "Launch unavailable", result);
                    }
                    break;
                }
#endif
                if (!exodus_library_native_detail(library,index,detail,sizeof(detail)) &&
                    !exodus_library_archive_detail(library,index,detail,sizeof(detail)))
                    snprintf(detail, sizeof(detail), "%s\nNo active launch backend.", exodus_route_name(route));
                ui_message(ui, exodus_library_title(library, index), detail);
                break;
            }
            if (previous != selection) ui_sound(ui, LAUNCHER_SOUND_MOVE);
        }
        if (!ui->running) break;
        size_t first = selection / 8 * 8;
        if (cached_page != first) {
            clear_covers(covers);
            for (size_t n = first; n < count && n < first + 8; ++n)
                load_cover(ui, exodus_library_artwork(library, cards[n].index), &covers[n - first]);
            cached_page = first;
        }
        char page[96];
        snprintf(page, sizeof(page), "%s | %zu items | %zu / %zu", exodus_filter_name(filter),
                 count, count ? selection / 8 + 1 : 0, (count + 7) / 8);
        ui_background(ui);
        exodus_header(ui, heading, page);
        if (!count) ui_text(ui, ui->normal, 84, 180, "No matching entries. Press Y to change filter.", ui->text);
        for (size_t n = first; n < count && n < first + 8; ++n) {
            size_t index = cards[n].index;
            int col = (int)((n - first) % 4), row = (int)((n - first) / 4);
            int x = 84 + 280 * col, y = 132 + 244 * row;
            ui_panel(ui, x, y, 264, 220);
            if (n == selection) ui_outline(ui, x, y, 264, 220, 6, 3, ui->selection);
            ui_text_fit(ui, ui->small, x + 12, y + 12, 200,
                        exodus_library_provider(library, index), ui->dim, 0);
            if (favorites[index]) ui_text(ui, ui->small, x + 230, y + 12, "*", ui->text);
            size_t group_size=exodus_library_group_size(library,index);
            if (filter!=FILTER_FILES && group_size>1) {
                char label[48];
                snprintf(label,sizeof(label),"%zu declared files",group_size);
                ui_text_fit(ui,ui->small,x+12,y+192,240,label,ui->dim,0);
            }
            struct cover_slot *cover = &covers[n - first];
            if (cover->texture) {
                float scale = 116.0f / cover->height;
                if (cover->width * scale > 240) scale = 240.0f / cover->width;
                int w = (int)(cover->width * scale), h = (int)(cover->height * scale);
                if (w < 1) w = 1;
                if (h < 1) h = 1;
                SDL_Rect dst = {x + (264-w)/2, y + 40 + (116-h)/2, w, h};
                SDL_RenderCopy(ui->renderer, cover->texture, NULL, &dst);
            }
            ui_text_fit(ui, ui->normal, x + 12, y + 168, 240,
                        exodus_library_title(library, index), ui->text, n == selection);
        }
        ui_footer(ui, hints, 6);
        ui_present(ui);
        ui_wait(ui);
    }
done:
    clear_covers(covers);
    free(cards);
    free(favorites);
#ifdef __SWITCH__
    exodus_state_clear(&state);
#endif
    exodus_library_close(library);
    return handoff;
}

static void show_settings(struct ui *ui)
{
    struct ui_list list = {0};
    struct ui_row rows[9];
    const char *groups[] = {"System", "Connectivity", "Hardware"};
    int group = 0;
    enum ui_action action;
    do {
        settings_snapshot(rows);
        action = ui_settings_run(ui, &list, "EXODUS Settings",
                                 "Read-only preview", groups, 3, rows, 9, 0, &group);
    } while (ui->running && action != UI_ACTION_BACK && action != UI_ACTION_QUIT);
}

static int open_tool(struct ui *ui, const struct exodus_page_info *page)
{
#ifdef __SWITCH__
    if (appletGetAppletType() != AppletType_Application || !envHasNextLoad()) {
        ui_message(ui, page->name, "Full application mode and a compatible loader are required.");
        return 0;
    }
    if (exodus_autorun_probe(page->nro) != EXODUS_AUTORUN_READY) {
        ui_message(ui, page->name, "Tool NRO missing or invalid. Install the corresponding EXODUS build.");
        return 0;
    }
    if (!ui_confirm(ui, page->name, page->nro, "Open")) return 0;
    Result rc = envSetNextLoad(page->nro, page->nro);
    if (R_SUCCEEDED(rc)) return 1;
    char detail[64];
    snprintf(detail, sizeof(detail), "Handoff failed: 0x%08lx", (unsigned long)rc);
    ui_message(ui, page->name, detail);
#else
    ui_message(ui, page->name, "Native Switch tool; unavailable on host.");
#endif
    return 0;
}

static int open_windows_runtime(struct ui *ui)
{
    const char *title = exodus_pages[PAGE_RUNTIME].name;
#ifdef __SWITCH__
    char message[256];
    if (!ui_confirm(ui, title, EXODUS_AUTORUN_PATH, "Open")) return 0;
    if (exodus_launch(EXODUS_ROUTE_RUNTIME_LIBRARY, NULL, message)) return 1;
    ui_message(ui, title, message);
#else
    ui_message(ui, title, "Native Switch runtime; unavailable on host.");
#endif
    return 0;
}

static void show_control_center(struct ui *ui)
{
    struct exodus_metrics metrics;
    struct exodus_settings settings;
    const struct ui_hint hints[] = {{UI_X, "X: Refresh"}, {UI_B, "B: Back"}};
    int refresh = 1;
    ui_start_screen(ui);
    while (ui_begin_frame(ui)) {
        struct ui_input input;
        while (ui_poll(ui, &input)) {
            if (input.button == UI_B || input.button == UI_PLUS) return;
            if (input.button == UI_X) refresh = 1;
        }
        if (!ui->running) return;
        if (refresh) {
            exodus_read_settings(&settings);
            exodus_read_metrics(&metrics);
            refresh = 0;
        }
        const char *labels[] = {"Battery", "Network", "Wi-Fi", "Bluetooth",
                                "Brightness", "Performance", "Kernel memory charge",
                                "SD used / capacity", "SoC temperature", "Board temperature"};
        const char *values[] = {settings.battery, settings.network, settings.wifi,
                                settings.bluetooth, settings.brightness, settings.performance,
                                metrics.memory, metrics.storage, metrics.soc, metrics.board};
        ui_background(ui);
        exodus_header(ui, "Control Center", "Read-only snapshot");
        for (int n = 0; n < 10; ++n) {
            int x = 84 + (n % 2) * 568, y = 116 + (n / 2) * 98;
            ui_panel(ui, x, y, 548, 88);
            ui_text(ui, ui->small, x + 18, y + 8, labels[n], ui->dim);
            ui_text_fit(ui, ui->normal, x + 18, y + 42, 512, values[n], ui->text, 0);
        }
        ui_footer(ui, hints, 2);
        ui_present(ui);
        ui_wait(ui);
    }
}

static exv_id home_page_icon(unsigned page)
{
    static const exv_id icons[PAGE_COUNT] = {
        EXV_FOLDER, EXV_DEVICE, EXV_SETTINGS, EXV_TERMINAL,
        EXV_REMOTE, EXV_MACHINE, EXV_EXIT
    };
    return page < PAGE_COUNT ? icons[page] : EXV_INFO;
}
static const char *home_page_detail(unsigned page)
{
    switch (page) {
    case PAGE_LIBRARY:
        return "Browse games and installed titles. Select an entry to inspect its details, then confirm before launching.";
    case PAGE_APPLICATIONS:
        return "Browse installed Homebrew applications. Missing or invalid applications cannot be launched. You will be asked to confirm before leaving EXODUS.";
    case PAGE_TERMINAL:
        return "Open EXODUS Terminal. The application must be installed before it can be started. You will be asked to confirm before leaving EXODUS.";
    case PAGE_SSH:
        return "Open EXODUS SSH to choose a server and connect. No network connection starts from this menu. The application must be installed first.";
    case PAGE_RUNTIME:
        return "Open the installed Windows Runtime launcher. You will be asked to confirm before leaving EXODUS. An unavailable runtime leaves this screen open.";
    case PAGE_SETTINGS:
        return "View battery, network and system information. Missing readings are marked as unavailable. This section is read-only.";
    default: return "Choose a section to inspect its existing functions.";
    }
}
enum { HOME_RAIL_W = 220, HOME_ROWS_X = 244, HOME_ROWS_W = 520,
       HOME_INSPECTOR_X = 812, HOME_INSPECTOR_W = 440, HOME_ROW_Y = 200,
       HOME_ROW_STEP = 96, HOME_ROW_H = 84, HOME_OPEN_Y = 588, HOME_OPEN_H = 52 };

static void draw_home(struct ui *ui, const struct exodus_home_nav *nav,
                       const struct ui_row snapshot[9], Uint32 snapshot_at)
{
    unsigned page = exodus_home_page(nav);
    if (page >= PAGE_COUNT) return;
    char status[256];
    snprintf(status, sizeof(status), "Battery: %.180s | Snapshot %lus",
             snapshot[2].value, (unsigned long)((SDL_GetTicks() - snapshot_at) / 1000));
    ui_background(ui);
    ui_fill(ui, 0, 0, ui->width, ui->height, ui->background);
    exodus_header(ui, "Home", status);
    const int body_height = ui->height - UI_HEADER_HEIGHT - 60;
    ui_fill(ui, 0, UI_HEADER_HEIGHT, HOME_RAIL_W, body_height, ui->panel);
    ui_fill(ui, HOME_RAIL_W, UI_HEADER_HEIGHT, 1, body_height, exodus_visual_color(exd_obsidian.border));
    ui_fill(ui, 788, UI_HEADER_HEIGHT + 24, 1, body_height - 48, exodus_visual_color(exd_obsidian.border));
    static const exv_id roots[EXODUS_ROOT_COUNT] = {
        EXV_FOLDER, EXV_DEVICE, EXV_TERMINAL, EXV_MACHINE, EXV_SETTINGS
    };
    for (unsigned n = 0; n < EXODUS_ROOT_COUNT; ++n) {
        int y = UI_HEADER_HEIGHT + (int)n * body_height / EXODUS_ROOT_COUNT;
        int h = (int)(n + 1) * body_height / EXODUS_ROOT_COUNT -
                (int)n * body_height / EXODUS_ROOT_COUNT;
        if (n == nav->root) ui_fill(ui, 0, y, HOME_RAIL_W, h, ui->focus);
        if (n == nav->root && !nav->in_rows)
            ui_outline(ui, 4, y + 4, HOME_RAIL_W - 8, h - 8, 6, 2, ui->selection);
        int top = y + (h - EXD_ICON_NAV - TTF_FontHeight(ui->small) - 8) / 2;
        exodus_visual_icon(ui, roots[n], (HOME_RAIL_W - EXD_ICON_NAV) / 2, top,
                            EXD_ICON_NAV, EXD_ICON_NAV, n == nav->root ? ui->selection : ui->dim);
        ui_text_centered(ui, ui->small, HOME_RAIL_W / 2, top + EXD_ICON_NAV + 8,
                          exodus_roots[n].name, n == nav->root ? ui->text : ui->dim);
    }
    ui_text(ui, ui->large, HOME_ROWS_X, 102, exodus_roots[nav->root].name, ui->text);
    ui_text_fit(ui, ui->small, HOME_ROWS_X, 154, HOME_ROWS_W,
                 exodus_roots[nav->root].description, ui->dim, 0);
    for (unsigned n = 0; n < exodus_roots[nav->root].count; ++n) {
        unsigned current = exodus_roots[nav->root].pages[n];
        int y = HOME_ROW_Y + (int)n * HOME_ROW_STEP;
        int selected = n == nav->row[nav->root];
        ui_rounded(ui, HOME_ROWS_X, y, HOME_ROWS_W, HOME_ROW_H, 6,
                    selected ? ui->focus : ui->card);
        if (selected && nav->in_rows)
            ui_outline(ui, HOME_ROWS_X, y, HOME_ROWS_W, HOME_ROW_H, 6, 2, ui->selection);
        exodus_visual_icon(ui, home_page_icon(current), HOME_ROWS_X + 14, y + 30,
                            EXD_ICON_ROW, EXD_ICON_ROW, selected ? ui->selection : ui->dim);
        ui_text_fit(ui, ui->normal, HOME_ROWS_X + 52, y + 10, HOME_ROWS_W - 88,
                    exodus_pages[current].name, ui->text, 0);
        ui_text_fit(ui, ui->small, HOME_ROWS_X + 52, y + 48, HOME_ROWS_W - 88,
                    exodus_pages[current].description, ui->dim, 0);
        exodus_visual_icon(ui, EXV_CHEVRON_RIGHT, HOME_ROWS_X + HOME_ROWS_W - 30, y + 32,
                            20, 20, ui->dim);
    }
    ui_text(ui, ui->small, HOME_ROWS_X, 468, "System snapshot", ui->dim);
    ui_text_fit(ui, ui->normal, HOME_ROWS_X, 502, HOME_ROWS_W, snapshot[0].value, ui->text, 0);
    ui_text_fit(ui, ui->small, HOME_ROWS_X, 540, HOME_ROWS_W, snapshot[1].value, ui->dim, 0);
    ui_text_fit(ui, ui->small, HOME_ROWS_X, 574, HOME_ROWS_W, snapshot[4].value, ui->dim, 0);
    exodus_visual_icon(ui, EXV_EXODUS, HOME_INSPECTOR_X, 104, 64, 64, ui->selection);
    ui_text(ui, ui->large, HOME_INSPECTOR_X + 80, 104, "EXODUS", ui->text);
    ui_text_fit(ui, ui->small, HOME_INSPECTOR_X + 80, 148, HOME_INSPECTOR_W - 80,
                "Shell 0.10.0 | Visual R02", ui->dim, 0);
    ui_text_fit(ui, ui->normal, HOME_INSPECTOR_X, 210, HOME_INSPECTOR_W,
                exodus_pages[page].name, ui->text, 0);
    ui_text_wrapped(ui, ui->small, HOME_INSPECTOR_X, 252, HOME_INSPECTOR_W, 4,
                     exodus_pages[page].description, ui->dim, 0);
    ui_text_wrapped(ui, ui->small, HOME_INSPECTOR_X, 358, HOME_INSPECTOR_W, 8,
                     home_page_detail(page), ui->text, 0);
    ui_rounded(ui, HOME_INSPECTOR_X, HOME_OPEN_Y, HOME_INSPECTOR_W, HOME_OPEN_H, 6, ui->focus);
    ui_text_centered(ui, ui->normal, HOME_INSPECTOR_X + HOME_INSPECTOR_W / 2,
                      HOME_OPEN_Y + (HOME_OPEN_H - TTF_FontHeight(ui->normal)) / 2,
                      "Open selected section", ui->text);
    const struct ui_hint hints[] = {
        {UI_A, nav->in_rows ? "A: Open" : "A: Sections"}, {UI_PLUS, "+: Control Center"},
        {UI_X, "X: Refresh"}, {UI_B, nav->in_rows ? "B: Roots" : "B: Exit"}
    };
    ui_footer(ui, hints, 4);
}

static int home_open_page(struct ui *ui, const char *catalog, unsigned page)
{
    /* The same upstream handlers own validation, confirmation and handoff. */
    if (page == PAGE_EXIT) return 1;
    if (page == PAGE_LIBRARY || page == PAGE_APPLICATIONS)
        return show_library(ui, catalog, page == PAGE_APPLICATIONS ? SECTION_APPLICATIONS : SECTION_LIBRARY);
    if (page == PAGE_SETTINGS) { show_settings(ui); return 0; }
    if (page == PAGE_RUNTIME) return open_windows_runtime(ui);
    if (page == PAGE_TERMINAL || page == PAGE_SSH) return open_tool(ui, &exodus_pages[page]);
    return 0;
}
static int inside(int x, int y, int left, int top, int width, int height)
{
    return x >= left && y >= top && x - left < width && y - top < height;
}
static void show_home(struct ui *ui, const char *catalog)
{
    struct exodus_home_nav navigation = {0};
    struct ui_row snapshot[9];
    settings_snapshot(snapshot);
    Uint32 snapshot_at = SDL_GetTicks();
    ui_start_screen(ui);
    while (ui_begin_frame(ui)) {
        struct ui_input input;
        int changed_screen = 0;
        while (ui_poll(ui, &input)) {
            unsigned request = PAGE_COUNT;
            if (input.button == UI_B) {
                if (exodus_home_back(&navigation)) return;
                continue;
            }
            if (input.button == UI_PLUS) {
                show_control_center(ui);
                changed_screen = 1;
                break;
            }
            if (input.button == UI_X) {
                settings_snapshot(snapshot); snapshot_at = SDL_GetTicks(); continue;
            }
            if (input.button == UI_UP) exodus_home_step(&navigation, -1);
            if (input.button == UI_DOWN) exodus_home_step(&navigation, 1);
            if (input.button == UI_LEFT) navigation.in_rows = 0;
            if (input.button == UI_RIGHT) navigation.in_rows = 1;
            if (input.button == UI_A) request = exodus_home_activate(&navigation);
            if (input.touch == UI_TOUCH_TAP) {
                const int body_height = ui->height - UI_HEADER_HEIGHT - 60;
                if (body_height > 0 && inside(input.x, input.y, 0, UI_HEADER_HEIGHT, HOME_RAIL_W, body_height)) {
                    unsigned root = (unsigned)(input.y - UI_HEADER_HEIGHT) * EXODUS_ROOT_COUNT / (unsigned)body_height;
                    exodus_home_select_root(&navigation, root);
                } else if (inside(input.x, input.y, HOME_INSPECTOR_X, HOME_OPEN_Y,
                                  HOME_INSPECTOR_W, HOME_OPEN_H)) {
                    request = exodus_home_page(&navigation); /* Separate explicit Open control. */
                } else {
                    for (unsigned row = 0; row < exodus_roots[navigation.root].count; ++row)
                        if (inside(input.x, input.y, HOME_ROWS_X, HOME_ROW_Y + (int)row * HOME_ROW_STEP,
                                    HOME_ROWS_W, HOME_ROW_H)) exodus_home_select_row(&navigation, row);
                }
            }
            if (request >= PAGE_COUNT) continue;
            if (home_open_page(ui, catalog, request)) return;
            changed_screen = 1;
            break;
        }
        if (!ui->running) break;
        if (changed_screen) {
            settings_snapshot(snapshot); snapshot_at = SDL_GetTicks();
            ui_start_screen(ui);
            continue;
        }
        draw_home(ui, &navigation, snapshot, snapshot_at);
        ui_present(ui);
        ui_wait(ui);
    }
}

int main(int argc, char **argv)
{
    /* Read-only diagnostic: missing evidence never means an exited game. */
    if (argc>=2 && !strcmp(argv[1],"--native-observe")) {
        if (argc!=2) return 2;
        const struct exodus_horizon_sample sample=exodus_horizon_read_sample();
        if (!sample.pid || !sample.program_id) {
            puts("{\"status\":\"unknown\"}");
            return 1;
        }
        printf("{\"status\":\"observed\",\"pid\":\"%llu\",\"program_id\":\"%016llx\"}\n",
               (unsigned long long)sample.pid,(unsigned long long)sample.program_id);
        return 0;
    }
    struct ui ui;
    int smoke = argc == 3 && strcmp(argv[2], "--smoke") == 0;
    int library_mode = argc == 4 && strcmp(argv[2], "--library") == 0;
    int shell_mode = argc == 4 && strcmp(argv[2], "--shell") == 0;
    int native_mode = argc >= 2 && strcmp(argv[1], "--native-target") == 0;
    if (native_mode && argc != 4) { fputs("usage: --native-target switch|homebrew ID\n",stderr); return 2; }
    int exit_status = 0;
    char native_id[512];
    enum exodus_route native_route = EXODUS_ROUTE_INVALID;
    if (native_mode) {
        native_route = exodus_native_target(argv[2], argv[3], native_id);
        if (native_route == EXODUS_ROUTE_INVALID) { fputs("Invalid native target\n", stderr); return 2; }
#ifndef __SWITCH__
        fputs("Native handoff unavailable on this host.\n", stderr);
        return 1;
#endif
    }
    size_t size = 0;
    const char *font_path = argc >= 2 ? argv[1] : NULL;
#ifdef __SWITCH__
    if (argc <= 1 || native_mode) font_path = "sdmc:/switch/exodus-shell/font.ttf";
#endif
    if (!font_path || (argc > 2 && !smoke && !library_mode && !shell_mode && !native_mode)) {
        fprintf(stderr, "usage: %s FONT.ttf [--smoke | --library CATALOG.json | --shell CATALOG.json]\n", argv[0]);
        return 2;
    }
    void *font = load_font(font_path, &size);
    if (!font) { fprintf(stderr, "Cannot read font: %s\n", font_path); return 1; }
    if (!ui_init(&ui, font, size, 0)) {
        fprintf(stderr, "CorkDeck UI: %s\n", ui_error());
        free(font);
        return 1;
    }
    SDL_SetWindowTitle(ui.window, "EXODUS");
    exodus_visual_init(&ui);
    if (native_mode) {
        char detail[640], result[256];
        snprintf(detail,sizeof(detail),"Target: %s\n%s",exodus_route_name(native_route),native_id);
        if (!ui_confirm(&ui,"Native target",detail,"Launch")) exit_status=3;
        else if (!exodus_launch(native_route,native_id,result)) {
            exit_status=1;
            ui_message(&ui,"Launch unavailable",result);
        }
    } else if (smoke) {
        if (!ui_begin_frame(&ui)) {
            exodus_visual_shutdown(&ui);
            ui_quit(&ui);
            free(font);
            return 1;
        }
        struct exodus_home_nav navigation = {0};
        struct ui_row snapshot[9];
        settings_snapshot(snapshot);
        draw_home(&ui, &navigation, snapshot, SDL_GetTicks());
        ui_present(&ui);
        puts("EXODUS standalone donor UI frame rendered");
    } else if (library_mode) {
        SDL_SetWindowTitle(ui.window, "EXODUS Library");
        show_library(&ui, argv[3], SECTION_LIBRARY);
    } else {
        show_home(&ui, shell_mode ? argv[3] : "sdmc:/ulaunch/exodus-catalog.json");
    }
    exodus_visual_shutdown(&ui);
    ui_quit(&ui);
    free(font);
    return exit_status;
}
