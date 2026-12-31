/**
 * MIT License
 * Copyright (c) [2026] The Barfing Fox [Andrea Nardinocchi (andrea@nardinan.it)]
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#ifndef BARFETTO_LIGHT_DYNAMIC_LAYER_H
#define BARFETTO_LIGHT_DYNAMIC_LAYER_H
#include <coremio/result.h>
#include "color.h"
#include "dynamic_layer.h"
#include "visibility.h"
#define d_light_dynamic_layer_vertices_pool 128
#define d_light_dynamic_layer_indices_pool 128
#define d_light_dynamic_layer_lights_pool 32
#define d_light_dynamic_layer_colliders_pool 32
typedef struct s_light {
  s_visibility_cast cast, _last_cast;
  s_visibility_polygon polygon;
  s_color color;
  float full_intensity_range /* percentage, 0 to 1 */, wall_margin;
  bool is_refresh_required;
} s_light;
typedef struct s_light_dynamic_layer {
  s_dynamic_layer head;
  s_color darkness;      /* the alpha is how dark is the night */
  float color_intensity; /* percentage, 0 to 1: how much of the color of the lights is added over the world */
  s_light **lights; /* the lights and the colliders belong to the caller */
  const s_rectangle **colliders;
  s_rectangle *occluders; /* where each collider was the last time */
  s_visibility visibility;
  size_t count_lights, count_colliders, _last_width, _last_height;
  SDL_Vertex *vertices;
  int *indices;
  SDL_Texture *light_texture;
  SDL_BlendMode blend_mode_accumulate, blend_mode_cut, blend_mode_tint;
} s_light_dynamic_layer;
extern s_barf_object *f_light_dynamic_layer_malloc(s_light_dynamic_layer *holder, size_t scale, s_color darkness, float color_intensity)
    __attribute__((unused));
extern coremio_result f_light_dynamic_layer_add_light(s_light_dynamic_layer *self, s_light *light);
extern void f_light_dynamic_layer_remove_light(s_light_dynamic_layer *self, s_light *light);
extern coremio_result f_light_dynamic_layer_add_collider(s_light_dynamic_layer *self, const s_rectangle *collider);
extern void f_light_dynamic_layer_remove_collider(s_light_dynamic_layer *self, const s_rectangle *collider);
#endif // BARFETTO_LIGHT_DYNAMIC_LAYER_H
