/* Copyright 2026 ALTESSA SOLUTIONS INC.
 * Use of this source code is governed by an MIT-style license that can be
 * found in the LICENSE file. */

/* Page composition shared by sndump and the regression tests. Not an
 * installed library interface. */
#ifndef SN_COMPOSITION_H
#define SN_COMPOSITION_H
#include "snnote/snnote.h"
/* Renders a page to an opaque raster by compositing its visible layers. */
[[nodiscard]] sn_status sn_page_raster(const sn_page* page,
                                       const sn_palette* palette,
                                       bool include_background, sn_raster** out,
                                       sn_error* err);
/* Composites one raster over another with source-over blending. */
[[nodiscard]] sn_status sn_raster_over(const sn_raster* above,
                                       const sn_raster* below, sn_raster** out,
                                       sn_error* err);
/* Flattens a raster onto an opaque paper gray. */
[[nodiscard]] sn_status sn_raster_flatten(const sn_raster* raster,
                                          uint8_t paper, sn_raster** out,
                                          sn_error* err);
#endif
