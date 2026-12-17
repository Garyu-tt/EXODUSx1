/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef EXO_VECTOR_CACHE_H
#define EXO_VECTOR_CACHE_H

#include <stddef.h>
#include <stdint.h>
#include "../generated/vectors.h"

/* A final-size raster, not a scaled copy of an earlier bitmap. Pixels are
 * straight-alpha 0xAARRGGBB. A little-endian 32-bit LVGL target can consume
 * these bytes directly; other renderers must convert explicitly. */
enum { EXV_RASTER_MAX_SIDE = 128, EXV_CACHE_SLOTS = 40 };
struct exv_raster {
    const exv_asset *asset;
    uint32_t *pixels;
    uint32_t current_rgb;
    uint32_t stamp;
    unsigned width, height;
};
struct exv_cache {
    struct exv_raster entries[EXV_CACHE_SLOTS];
    size_t bytes, budget;
    uint32_t clock;
};

/* Caller owns output. With valid dimensions/capacity, geometry failure
 * clears the image. Invalid dimensions/capacity write nothing. No I/O.
 * Flattening tolerance is 1/8 of a destination pixel. Coverage uses a 4x4
 * grid in each destination pixel, round stroke caps/joins and nonzero fill.
 * Geometry, recursion, dimensions and allocation sizes are bounded. */
int exv_rasterize(const exv_asset *asset, unsigned width, unsigned height,
                  uint32_t current_rgb, uint32_t *pixels, size_t pixel_count);

/* Cache lifetime belongs to one renderer. Reinitialization requires clear.
 * A returned entry is borrowed until the next cache_get/clear. The GUI draws
 * it immediately and never stores that pointer in a long-lived LVGL image. */
void exv_cache_init(struct exv_cache *cache, size_t byte_budget);
void exv_cache_clear(struct exv_cache *cache);
const struct exv_raster *exv_cache_get(struct exv_cache *cache,
    const exv_asset *asset, unsigned width, unsigned height, uint32_t current_rgb);

#endif
