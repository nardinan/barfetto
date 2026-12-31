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
#include "../include/barfetto/dynamic_layer.h"
#include "../include/barfetto/renderer.h"
static coremio_result p_dynamic_layer_prepare_texture(s_dynamic_layer *self, struct s_renderer *renderer) {
  const size_t width = renderer->selected_camera->visible_area.width, height = renderer->selected_camera->visible_area.height;
  coremio_result result = NOICE;
  if ((!self->texture) || (self->_last_width != width) || (self->_last_height != height)) {
    if (self->texture)
      SDL_DestroyTexture(self->texture);
    self->width = ((width + self->scale - 1) / self->scale); /* rounded up, otherwise the last pixels of the view could remain uncovered */
    self->height = ((height + self->scale - 1) / self->scale);
    if ((self->texture = SDL_CreateTexture(renderer->renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, self->width, self->height))) {
      SDL_SetTextureScaleMode(self->texture, SDL_ScaleModeLinear);
      self->_last_width = width;
      self->_last_height = height;
    } else {
      fprintf(stderr, "CREATION [failed] p_dynamic_layer_prepare_texture cannot create the hosting texture (SDL says '%s')\n", SDL_GetError());
      result = SHIT_NO_SDL_TEXTURE;
    }
  }
  return result;
}
static s_barf_render_area p_dynamic_layer_render(s_dynamic_layer *self, struct s_renderer *renderer) {
  s_barf_render_area result = {{0.0f, 0.0f}, {{0.0f, 0.0f}, 0.0f, 0.0f}};
  if ((renderer->selected_camera->container) && (p_dynamic_layer_prepare_texture(self, renderer) == NOICE)) {
    const SDL_Rect destination = {.x = 0, .y = 0, .w = (self->width * self->scale), .h = (self->height * self->scale)};
    SDL_BlendMode last_blend_mode = SDL_BLENDMODE_NONE;
    s_color last_color = {0};
    result = (s_barf_render_area) {renderer->selected_camera->visible_area.origin,
        (s_rectangle) {{destination.x, destination.y}, destination.w, destination.h}};
    SDL_GetRenderDrawBlendMode(renderer->renderer, &last_blend_mode);
    SDL_GetRenderDrawColor(renderer->renderer, &(last_color.red), &(last_color.green), &(last_color.blue), &(last_color.alpha));
    SDL_SetRenderTarget(renderer->renderer, self->texture);
    SDL_SetRenderDrawColor(renderer->renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer->renderer);
    if (self->f_children_render)
      self->f_children_render((s_barf_object *) self, renderer);
    SDL_SetRenderTarget(renderer->renderer, renderer->selected_camera->container);
    SDL_SetTextureBlendMode(self->texture, self->blend_mode);
    SDL_RenderCopy(renderer->renderer, self->texture, NULL, &destination);
    SDL_SetRenderDrawBlendMode(renderer->renderer, last_blend_mode);
    SDL_SetRenderDrawColor(renderer->renderer, last_color.red, last_color.green, last_color.blue, last_color.alpha);
  }
  return result;
}
static void p_dynamic_layer_delete(s_dynamic_layer *self) {
  if (self->f_children_delete)
    self->f_children_delete((s_barf_object *) self);
  if (self->texture) {
    SDL_DestroyTexture(self->texture);
    self->texture = NULL;
  }
}
s_barf_object *f_dynamic_layer_malloc(s_dynamic_layer *holder, size_t scale) {
  s_dynamic_layer *result = holder;
  if ((result) || (result = (s_dynamic_layer *) d_malloc(sizeof(s_dynamic_layer)))) {
    memset(result, 0, sizeof(s_dynamic_layer));
    result->scale = ((scale > 0) ? scale : 1);
    result->blend_mode = SDL_BLENDMODE_BLEND;
    result->head.f_barf_render = (l_barf_render) p_dynamic_layer_render;
    result->head.f_barf_delete = (l_barf_delete) p_dynamic_layer_delete;
  }
  return (s_barf_object *) result;
}
