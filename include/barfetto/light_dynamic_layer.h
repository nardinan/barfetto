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
#define d_light_dynamic_layer_lights_pool 128
#define d_light_dynamic_layer_colliders_pool 128
/* the lights are added together, both the color and the alpha (that is how bright is a point) */
#define d_light_dynamic_layer_blend_accumulate                                                                                                                 \
  SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE,                 \
      SDL_BLENDOPERATION_ADD)
/* the brighter is the light, the less remains of the darkness */
#define d_light_dynamic_layer_blend_cut                                                                                                                        \
  SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO,                          \
      SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD)
/* the color of the lights is added, the alpha of the darkness doesn't change */
#define d_light_dynamic_layer_blend_tint                                                                                                                       \
  SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE,                      \
      SDL_BLENDOPERATION_ADD)
/* the color of the texture is already multiplied by its alpha, the alpha of the camera doesn't change */
#define d_light_dynamic_layer_blend_night                                                                                                                      \
  SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE,      \
      SDL_BLENDOPERATION_ADD)
typedef struct s_light {
  s_visibility_cast cast, last_cast;
  s_visibility_polygon polygon;
  s_color color;
  float full_intensity_range /* percentage, 0 to 1 */, wall_margin;
} s_light;
typedef struct s_light_occluder {
  const s_rectangle *collider;
  s_rectangle last_collider;
} s_light_occluder;
typedef struct s_light_dynamic_layer {
  s_dynamic_layer head;
  s_color darkness;
  float color_intensity;
  s_light **lights;
  s_light_occluder *occluders;
  s_visibility visibility;
  size_t count_lights, count_occluders;
  SDL_Vertex *vertices;
  int *indices;
  SDL_Texture *light_texture;
} s_light_dynamic_layer;
extern s_barf_object *f_light_dynamic_layer_malloc(s_light_dynamic_layer *holder, size_t scale, s_color darkness, float color_intensity)
    __attribute__((unused));
extern coremio_result f_light_dynamic_layer_add_light(s_light_dynamic_layer *self, s_light *light);
extern void f_light_dynamic_layer_remove_light(s_light_dynamic_layer *self, s_light *light);
extern coremio_result f_light_dynamic_layer_add_collider(s_light_dynamic_layer *self, const s_rectangle *collider);
extern void f_light_dynamic_layer_remove_collider(s_light_dynamic_layer *self, const s_rectangle *collider);
#endif // BARFETTO_LIGHT_DYNAMIC_LAYER_H
