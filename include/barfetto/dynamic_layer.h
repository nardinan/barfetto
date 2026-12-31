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
#ifndef BARFETTO_DYNAMIC_LAYER_H
#define BARFETTO_DYNAMIC_LAYER_H
#include "barf_object.h"
typedef struct s_dynamic_layer {
  s_barf_object head;
  SDL_Texture *texture;
  SDL_BlendMode blend_mode;
  size_t scale /* how many times the texture is smaller than the view */, width, height, _last_width, _last_height;
  l_barf_render f_children_render; /* draws on the texture, that is already empty and already the target of the renderer */
  l_barf_delete f_children_delete;
} s_dynamic_layer;
extern s_barf_object *f_dynamic_layer_malloc(s_dynamic_layer *holder, size_t scale) __attribute__((unused));
#endif // BARFETTO_DYNAMIC_LAYER_H
