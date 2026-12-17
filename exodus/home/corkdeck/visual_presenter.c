// SPDX-License-Identifier: GPL-2.0-only
#include "visual_presenter.h"
#include "visual_r02/design/exoboot-ui-r02/native/vector_cache.h"
#include <string.h>

enum { TEXTURE_SLOTS = 24, TEXTURE_PIXEL_BUDGET = 384 * 1024 };
struct texture_entry {
    SDL_Texture *texture;
    exv_id id;
    unsigned width, height, rgb;
    uint32_t stamp;
};
static struct {
    struct ui *owner;
    struct exv_cache rasters;
    struct texture_entry entries[TEXTURE_SLOTS];
    size_t pixel_bytes;
    uint32_t clock;
} presenter;

SDL_Color exodus_visual_color(unsigned rgb)
{
    return (SDL_Color){(Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, 255};
}
void exodus_visual_shutdown(struct ui *ui)
{
    if (!ui || presenter.owner != ui) return;
    for (unsigned i = 0; i < TEXTURE_SLOTS; ++i)
        if (presenter.entries[i].texture) SDL_DestroyTexture(presenter.entries[i].texture);
    exv_cache_clear(&presenter.rasters);
    memset(&presenter, 0, sizeof(presenter));
}
void exodus_visual_init(struct ui *ui)
{
    if (!ui) return;
    if (presenter.owner) exodus_visual_shutdown(presenter.owner);
    presenter.owner = ui;
    exv_cache_init(&presenter.rasters, 192u * 1024u);
    ui->background = exodus_visual_color(exd_obsidian.base);
    ui->panel = exodus_visual_color(exd_obsidian.chrome);
    ui->card = exodus_visual_color(exd_obsidian.surface);
    ui->focus = exodus_visual_color(exd_obsidian.active);
    ui->text = ui->value = exodus_visual_color(exd_obsidian.text);
    ui->dim = exodus_visual_color(exd_obsidian.muted);
    ui->selection = exodus_visual_color(exd_obsidian.accent);
    ui->success = exodus_visual_color(exd_obsidian.mint);
    ui->danger = exodus_visual_color(exd_obsidian.danger);
}
static void evict(unsigned index)
{
    struct texture_entry *entry = &presenter.entries[index];
    if (entry->texture) {
        SDL_DestroyTexture(entry->texture);
        presenter.pixel_bytes -= (size_t)entry->width * entry->height * 4;
    }
    memset(entry, 0, sizeof(*entry));
}
static SDL_Texture *icon_texture(struct ui *ui, exv_id id,
                                 unsigned width, unsigned height, unsigned rgb)
{
    if (presenter.owner != ui || !width || !height || width > EXV_RASTER_MAX_SIDE ||
        height > EXV_RASTER_MAX_SIDE || !ExvGet(id)) return NULL;
    if (++presenter.clock == 0) {
        presenter.clock = 1;
        for (unsigned i = 0; i < TEXTURE_SLOTS; ++i) presenter.entries[i].stamp = 0;
    }
    unsigned slot = TEXTURE_SLOTS;
    for (unsigned i = 0; i < TEXTURE_SLOTS; ++i) {
        struct texture_entry *entry = &presenter.entries[i];
        if (!entry->texture) slot = i;
        else if (entry->id == id && entry->width == width && entry->height == height && entry->rgb == rgb) {
            entry->stamp = presenter.clock; return entry->texture;
        }
    }
    size_t bytes = (size_t)width * height * 4;
    if (bytes > TEXTURE_PIXEL_BUDGET) return NULL;
    while (slot == TEXTURE_SLOTS || presenter.pixel_bytes > TEXTURE_PIXEL_BUDGET - bytes) {
        unsigned oldest = TEXTURE_SLOTS;
        for (unsigned i = 0; i < TEXTURE_SLOTS; ++i)
            if (presenter.entries[i].texture && (oldest == TEXTURE_SLOTS ||
                presenter.entries[i].stamp < presenter.entries[oldest].stamp)) oldest = i;
        if (oldest == TEXTURE_SLOTS) return NULL;
        evict(oldest); slot = oldest;
    }
    const struct exv_raster *image = exv_cache_get(&presenter.rasters, ExvGet(id), width, height, rgb);
    if (!image) return NULL;
    SDL_Texture *texture = SDL_CreateTexture(ui->renderer, SDL_PIXELFORMAT_ARGB8888,
                                             SDL_TEXTUREACCESS_STATIC, (int)width, (int)height);
    if (!texture) return NULL;
    /* SDL_UpdateTexture copies the borrowed CPU pixels before another
     * cache call can evict them. GPU entries never point into that cache. */
    if (SDL_UpdateTexture(texture, NULL, image->pixels, (int)width * 4) ||
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND)) {
        SDL_DestroyTexture(texture); return NULL;
    }
    presenter.entries[slot] = (struct texture_entry){texture,id,width,height,rgb,presenter.clock};
    presenter.pixel_bytes += bytes;
    return texture;
}
void exodus_visual_icon(struct ui *ui, exv_id id, int x, int y,
                        unsigned width, unsigned height, SDL_Color current)
{
    if (!ui) return;
    unsigned rgb = ((unsigned)current.r << 16) | ((unsigned)current.g << 8) | current.b;
    SDL_Texture *texture = icon_texture(ui, id, width, height, rgb);
    if (!texture) return; /* Labels and the existing dispatch remain usable. */
    SDL_Rect target = {x, y, (int)width, (int)height};
    SDL_SetTextureAlphaMod(texture, current.a);
    SDL_RenderCopy(ui->renderer, texture, NULL, &target);
}
void exodus_visual_header(struct ui *ui, const char *title, const char *context)
{
    if (!ui) return;
    const int height = UI_HEADER_HEIGHT - 4;
    ui_fill(ui, 0, 0, ui->width, UI_HEADER_HEIGHT, ui->panel);
    ui_fill(ui, 0, UI_HEADER_HEIGHT - 1, ui->width, 1, exodus_visual_color(exd_obsidian.border));
    ui_text_fit(ui, ui->normal, 28, (height - TTF_FontHeight(ui->normal)) / 2,
                ui->width / 2 - 48, title, ui->text, 0);
    if (context && *context)
        ui_text_fit(ui, ui->small, ui->width / 2, (height - TTF_FontHeight(ui->small)) / 2,
                    ui->width / 2 - 28, context, ui->dim, 0);
}
