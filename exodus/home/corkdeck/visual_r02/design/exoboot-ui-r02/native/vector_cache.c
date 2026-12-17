/* SPDX-License-Identifier: GPL-2.0-only */
#include "vector_cache.h"
#include <stdlib.h>
#include <string.h>

enum { MAX_EDGES = 1024, MAX_COMMANDS = 1024, MAX_SHAPES = 64,
       MAX_CURVE_DEPTH = 10, SAMPLES = 4 };
struct point { float x, y; };
struct edge { struct point a, b; unsigned stroke; };
struct path {
    struct edge edges[MAX_EDGES];
    unsigned count;
    float min_x, min_y, max_x, max_y;
};
struct crossing { float x; int winding; };
struct work {
    struct path path;
    struct crossing crossings[MAX_EDGES];
    uint16_t coverage[EXV_RASTER_MAX_SIDE * EXV_RASTER_MAX_SIDE];
};

static int finite_bounded(float x, float limit)
{ return x == x && x >= -limit && x <= limit; }
static int valid_color(uint32_t color)
{ return color <= 0xffffffu || color == EXV_COLOR_CURRENT || color == EXV_COLOR_NONE; }
static struct point midpoint(struct point a, struct point b)
{ return (struct point){(a.x + b.x) * .5f, (a.y + b.y) * .5f}; }

static float distance_squared(struct point p, struct point a, struct point b)
{
    float dx = b.x - a.x, dy = b.y - a.y;
    float length = dx * dx + dy * dy;
    if (length > 0) {
        float t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / length;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        a.x += t * dx; a.y += t * dy;
    }
    dx = p.x - a.x; dy = p.y - a.y;
    return dx * dx + dy * dy;
}

static int add_edge(struct path *path, struct point a, struct point b, unsigned stroke)
{
    if (path->count == MAX_EDGES) return -1;
    if (!finite_bounded(a.x, 4096) || !finite_bounded(a.y, 4096) ||
        !finite_bounded(b.x, 4096) || !finite_bounded(b.y, 4096)) return -1;
    path->edges[path->count++] = (struct edge){a, b, stroke};
    if (a.x < path->min_x) path->min_x = a.x;
    if (b.x < path->min_x) path->min_x = b.x;
    if (a.y < path->min_y) path->min_y = a.y;
    if (b.y < path->min_y) path->min_y = b.y;
    if (a.x > path->max_x) path->max_x = a.x;
    if (b.x > path->max_x) path->max_x = b.x;
    if (a.y > path->max_y) path->max_y = a.y;
    if (b.y > path->max_y) path->max_y = b.y;
    return 0;
}

static int flatten(struct path *path, struct point a, struct point b,
                   struct point c, struct point d, unsigned depth)
{
    /* Distance to the segment, not its infinite line: loops and control
     * points beyond the endpoints cannot incorrectly collapse to a line. */
    if (distance_squared(b, a, d) <= .015625f &&
        distance_squared(c, a, d) <= .015625f)
        return add_edge(path, a, d, 1);
    if (depth == MAX_CURVE_DEPTH) return -1;
    struct point ab = midpoint(a, b), bc = midpoint(b, c), cd = midpoint(c, d);
    struct point abc = midpoint(ab, bc), bcd = midpoint(bc, cd);
    struct point middle = midpoint(abc, bcd);
    if (flatten(path, a, ab, abc, middle, depth + 1)) return -1;
    return flatten(path, middle, bcd, cd, d, depth + 1);
}

static int transformed(struct point *point, float x, float y,
                       float scale, float ox, float oy)
{
    if (!finite_bounded(x, 1048576) || !finite_bounded(y, 1048576)) return -1;
    point->x = x * scale + ox; point->y = y * scale + oy;
    return finite_bounded(point->x, 4096) && finite_bounded(point->y, 4096) ? 0 : -1;
}

static int make_path(struct path *path, const exv_shape *shape,
                     float scale, float ox, float oy)
{
    path->count = 0;
    path->min_x = path->min_y = 4096;
    path->max_x = path->max_y = -4096;
    struct point current = {0, 0}, start = {0, 0};
    unsigned have_current = 0, open = 0;
    if (!shape->commands || !shape->count || shape->count > MAX_COMMANDS ||
        !valid_color(shape->fill) || !valid_color(shape->stroke) ||
        !finite_bounded(shape->stroke_width, 4096) || shape->stroke_width < 0)
        return -1;
    for (unsigned i = 0; i < shape->count; ++i) {
        const exv_command *cmd = &shape->commands[i];
        struct point p, q, r;
        switch (cmd->op) {
        case EXV_OP_MOVE:
            /* SVG fills implicitly close open subpaths, but a stroke does
             * not draw that implicit edge. */
            if (open && add_edge(path, current, start, 0)) return -1;
            if (transformed(&current, cmd->x1, cmd->y1, scale, ox, oy)) return -1;
            start = current; have_current = open = 1;
            break;
        case EXV_OP_LINE:
            if (!have_current || transformed(&p, cmd->x1, cmd->y1, scale, ox, oy) ||
                add_edge(path, current, p, 1)) return -1;
            current = p; open = 1;
            break;
        case EXV_OP_CUBIC:
            if (!have_current || transformed(&p, cmd->x1, cmd->y1, scale, ox, oy) ||
                transformed(&q, cmd->x2, cmd->y2, scale, ox, oy) ||
                transformed(&r, cmd->x3, cmd->y3, scale, ox, oy) ||
                flatten(path, current, p, q, r, 0)) return -1;
            current = r; open = 1;
            break;
        case EXV_OP_CLOSE:
            if (!have_current || add_edge(path, current, start, 1)) return -1;
            current = start; open = 0;
            break;
        default: return -1;
        }
    }
    if (open && add_edge(path, current, start, 0)) return -1;
    return 0;
}

static uint32_t blend(uint32_t destination, uint32_t rgb, unsigned coverage)
{
    unsigned alpha = (coverage * 255 + SAMPLES * SAMPLES / 2) / (SAMPLES * SAMPLES);
    unsigned previous = destination >> 24;
    unsigned carry = (previous * (255 - alpha) + 127) / 255;
    unsigned result_alpha = alpha + carry;
    if (!result_alpha) return 0;
    uint32_t out = (uint32_t)result_alpha << 24;
    for (unsigned shift = 0; shift < 24; shift += 8) {
        unsigned color = (((rgb >> shift) & 255) * alpha +
                          ((destination >> shift) & 255) * carry + result_alpha / 2) / result_alpha;
        out |= (uint32_t)color << shift;
    }
    return out;
}

static int clip_start(float value, unsigned limit)
{
    if (value <= 0) return 0;
    if (value >= (float)limit) return (int)limit;
    return (int)value;
}
static int clip_end(float value, unsigned limit)
{
    if (value <= 0) return 0;
    if (value >= (float)limit) return (int)limit;
    return (int)value + 1;
}

static void sift_crossings(struct crossing *items, unsigned root, unsigned count)
{
    for (;;) {
        unsigned child = root * 2 + 1;
        if (child >= count) return;
        if (child + 1 < count && items[child].x < items[child + 1].x) ++child;
        if (items[root].x >= items[child].x) return;
        struct crossing temporary = items[root];
        items[root] = items[child]; items[child] = temporary;
        root = child;
    }
}
static void sort_crossings(struct crossing *items, unsigned count)
{
    for (unsigned i = count / 2; i; --i) sift_crossings(items, i - 1, count);
    for (unsigned i = count; i > 1; --i) {
        struct crossing temporary = items[0];
        items[0] = items[i - 1]; items[i - 1] = temporary;
        sift_crossings(items, 0, i - 1);
    }
}
static void cover_fill(struct work *work, unsigned width, unsigned height)
{
    const struct path *path = &work->path;
    unsigned x1 = (unsigned)clip_start(path->min_x, width) * SAMPLES;
    unsigned x2 = (unsigned)clip_end(path->max_x, width) * SAMPLES;
    unsigned y1 = (unsigned)clip_start(path->min_y, height) * SAMPLES;
    unsigned y2 = (unsigned)clip_end(path->max_y, height) * SAMPLES;
    for (unsigned sy = y1; sy < y2; ++sy) {
        float y = ((float)sy + .5f) / SAMPLES;
        unsigned count = 0;
        for (unsigned i = 0; i < path->count; ++i) {
            const struct edge *edge = &path->edges[i];
            int direction = 0;
            if (edge->a.y <= y && edge->b.y > y) direction = 1;
            else if (edge->a.y > y && edge->b.y <= y) direction = -1;
            if (direction) {
                float x = edge->a.x + (y - edge->a.y) *
                          (edge->b.x - edge->a.x) / (edge->b.y - edge->a.y);
                work->crossings[count++] = (struct crossing){x, direction};
            }
        }
        sort_crossings(work->crossings, count);
        int winding = 0;
        unsigned at = 0;
        for (unsigned sx = x1; sx < x2; ++sx) {
            float x = ((float)sx + .5f) / SAMPLES;
            while (at < count && work->crossings[at].x <= x)
                winding += work->crossings[at++].winding;
            if (winding) work->coverage[(sy / SAMPLES) * width + sx / SAMPLES] |=
                (uint16_t)(1u << ((sy % SAMPLES) * SAMPLES + sx % SAMPLES));
        }
    }
}
static void cover_stroke(struct work *work, unsigned width, unsigned height, float radius)
{
    const struct path *path = &work->path;
    float radius_squared = radius * radius;
    for (unsigned i = 0; i < path->count; ++i) {
        const struct edge *edge = &path->edges[i];
        if (!edge->stroke) continue;
        float min_x = edge->a.x < edge->b.x ? edge->a.x : edge->b.x;
        float min_y = edge->a.y < edge->b.y ? edge->a.y : edge->b.y;
        float max_x = edge->a.x > edge->b.x ? edge->a.x : edge->b.x;
        float max_y = edge->a.y > edge->b.y ? edge->a.y : edge->b.y;
        unsigned x1 = (unsigned)clip_start(min_x - radius, width) * SAMPLES;
        unsigned y1 = (unsigned)clip_start(min_y - radius, height) * SAMPLES;
        unsigned x2 = (unsigned)clip_end(max_x + radius, width) * SAMPLES;
        unsigned y2 = (unsigned)clip_end(max_y + radius, height) * SAMPLES;
        for (unsigned sy = y1; sy < y2; ++sy)
            for (unsigned sx = x1; sx < x2; ++sx) {
                size_t index = (sy / SAMPLES) * width + sx / SAMPLES;
                uint16_t bit = (uint16_t)(1u << ((sy % SAMPLES) * SAMPLES + sx % SAMPLES));
                if (work->coverage[index] & bit) continue;
                struct point point = {((float)sx + .5f) / SAMPLES,
                                      ((float)sy + .5f) / SAMPLES};
                if (distance_squared(point, edge->a, edge->b) <= radius_squared)
                    work->coverage[index] |= bit;
            }
    }
}
static void paint(struct work *work, unsigned width, unsigned height,
                  uint32_t *pixels, uint32_t rgb, float radius, int stroke)
{
    if (!work->path.count) return;
    memset(work->coverage, 0, (size_t)width * height * sizeof(*work->coverage));
    if (stroke) cover_stroke(work, width, height, radius);
    else cover_fill(work, width, height);
    for (size_t i = 0; i < (size_t)width * height; ++i) {
        unsigned bits = work->coverage[i], coverage = 0;
        while (bits) { bits &= bits - 1; ++coverage; }
        if (coverage) pixels[i] = blend(pixels[i], rgb, coverage);
    }
}

int exv_rasterize(const exv_asset *asset, unsigned width, unsigned height,
                  uint32_t current_rgb, uint32_t *pixels, size_t pixel_count)
{
    if (!pixels || !width || !height || width > EXV_RASTER_MAX_SIDE ||
        height > EXV_RASTER_MAX_SIDE || pixel_count < (size_t)width * height)
        return -1;
    size_t bytes = (size_t)width * height * sizeof(*pixels);
    memset(pixels, 0, bytes);
    if (!asset || !asset->shapes || !asset->count || asset->count > MAX_SHAPES ||
        current_rgb > 0xffffffu || !finite_bounded(asset->width, 65536) ||
        !finite_bounded(asset->height, 65536) || asset->width < .000244140625f ||
        asset->height < .000244140625f) return -1;
    float scale = (float)width / asset->width;
    if ((float)height / asset->height < scale) scale = (float)height / asset->height;
    float ox = ((float)width - asset->width * scale) * .5f;
    float oy = ((float)height - asset->height * scale) * .5f;
    struct work *work = malloc(sizeof(*work));
    if (!work) return -1;
    int status = 0;
    for (unsigned i = 0; i < asset->count; ++i) {
        const exv_shape *shape = &asset->shapes[i];
        if (make_path(&work->path, shape, scale, ox, oy)) { status = -1; break; }
        if (shape->fill != EXV_COLOR_NONE)
            paint(work, width, height, pixels,
                  shape->fill == EXV_COLOR_CURRENT ? current_rgb : shape->fill, 0, 0);
        if (shape->stroke != EXV_COLOR_NONE && shape->stroke_width > 0)
            paint(work, width, height, pixels,
                  shape->stroke == EXV_COLOR_CURRENT ? current_rgb : shape->stroke,
                  shape->stroke_width * scale * .5f, 1);
    }
    free(work);
    if (status) memset(pixels, 0, bytes);
    return status;
}

void exv_cache_init(struct exv_cache *cache, size_t byte_budget)
{
    if (!cache) return;
    memset(cache, 0, sizeof(*cache));
    cache->budget = byte_budget;
}
void exv_cache_clear(struct exv_cache *cache)
{
    if (!cache) return;
    size_t budget = cache->budget;
    for (unsigned i = 0; i < EXV_CACHE_SLOTS; ++i) free(cache->entries[i].pixels);
    exv_cache_init(cache, budget);
}
static void evict(struct exv_cache *cache, unsigned slot)
{
    struct exv_raster *entry = &cache->entries[slot];
    if (entry->pixels) {
        cache->bytes -= (size_t)entry->width * entry->height * sizeof(*entry->pixels);
        free(entry->pixels);
    }
    memset(entry, 0, sizeof(*entry));
}
const struct exv_raster *exv_cache_get(struct exv_cache *cache,
    const exv_asset *asset, unsigned width, unsigned height, uint32_t current_rgb)
{
    if (!cache || !asset || !width || !height || width > EXV_RASTER_MAX_SIDE ||
        height > EXV_RASTER_MAX_SIDE || current_rgb > 0xffffffu) return NULL;
    size_t bytes = (size_t)width * height * sizeof(uint32_t);
    if (bytes > cache->budget) return NULL;
    /* A wrap cannot make a recently used entry appear ancient. This rare
     * reset changes eviction ranking only; no client keeps entry pointers. */
    if (++cache->clock == 0) {
        cache->clock = 1;
        for (unsigned i = 0; i < EXV_CACHE_SLOTS; ++i) cache->entries[i].stamp = 0;
    }
    unsigned slot = EXV_CACHE_SLOTS;
    for (unsigned i = 0; i < EXV_CACHE_SLOTS; ++i) {
        struct exv_raster *entry = &cache->entries[i];
        if (entry->pixels && entry->asset == asset && entry->width == width &&
            entry->height == height && entry->current_rgb == current_rgb) {
            entry->stamp = cache->clock; return entry;
        }
        if (!entry->pixels) slot = i;
    }
    while (slot == EXV_CACHE_SLOTS || cache->bytes > cache->budget - bytes) {
        unsigned oldest = EXV_CACHE_SLOTS;
        for (unsigned i = 0; i < EXV_CACHE_SLOTS; ++i)
            if (cache->entries[i].pixels && (oldest == EXV_CACHE_SLOTS ||
                cache->entries[i].stamp < cache->entries[oldest].stamp)) oldest = i;
        if (oldest == EXV_CACHE_SLOTS) return NULL;
        evict(cache, oldest); slot = oldest;
    }
    uint32_t *pixels = malloc(bytes);
    if (!pixels) return NULL;
    if (exv_rasterize(asset, width, height, current_rgb, pixels, (size_t)width * height)) {
        free(pixels); return NULL;
    }
    cache->entries[slot] = (struct exv_raster){asset, pixels, current_rgb, cache->clock, width, height};
    cache->bytes += bytes;
    return &cache->entries[slot];
}
