// SPDX-License-Identifier: GPL-2.0-only
#ifndef EXODUS_VISUAL_PRESENTER_H
#define EXODUS_VISUAL_PRESENTER_H
#include "launcher_ui.h"
#include "visual_r02/design/exoboot-ui-r02/generated/vectors.h"
#include "visual_r02/design/exoboot-ui-r02/generated/tokens.h"

/* SDL resources and palette only. One presenter for the existing one-window
 * shell; no provider values, credentials, launch state or settings storage. */
void exodus_visual_init(struct ui *ui);
void exodus_visual_shutdown(struct ui *ui);
void exodus_visual_icon(struct ui *ui, exv_id id, int x, int y,
                        unsigned width, unsigned height, SDL_Color current);
void exodus_visual_header(struct ui *ui, const char *title, const char *context);
SDL_Color exodus_visual_color(unsigned rgb);

#endif
