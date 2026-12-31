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
#include "../include/barfetto/light_dynamic_layer.h"
#include <math.h>
#include <stddef.h>
#include "../include/barfetto/renderer.h"
static SDL_Vertex p_light_dynamic_layer_vertex(const s_light *light, float angle_radians, float distance, s_point offset, float scale) {
  const float maximum_range = fmaxf(light->cast.range_inside_cone, light->cast.range_outside_cone),
              full_intensity_distance = (maximum_range * light->full_intensity_range);
  SDL_Vertex result = {0};
  float strength = 1.0f;
  if (distance > full_intensity_distance)
    strength = fmaxf(0.0f, (1.0f - ((distance - full_intensity_distance) / (maximum_range - full_intensity_distance))));
  result.position.x = ((light->cast.origin.x + (cosf(angle_radians) * distance)) - offset.x) / scale;
  result.position.y = ((light->cast.origin.y + (sinf(angle_radians) * distance)) - offset.y) / scale;
  result.color = (SDL_Color) {light->color.red, light->color.green, light->color.blue, roundf(light->color.alpha * strength)};
  return result;
}
static coremio_result p_light_dynamic_layer_fill_geometry(s_light_dynamic_layer *self, const s_light *light, s_point offset, size_t *count_vertices,
    size_t *count_indices) {
  const float maximum_range = fmaxf(light->cast.range_inside_cone, light->cast.range_outside_cone),
              full_intensity_distance = (maximum_range * light->full_intensity_range);
  size_t count_rays = 0;
  coremio_result result = NOICE;
  *count_vertices = 0;
  *count_indices = 0;
  while ((light->polygon.rays) && (count_rays < d_array_size(light->polygon.rays)) && (light->polygon.rays[count_rays].filled))
    ++count_rays;
  if (!self->vertices)
    self->vertices = (SDL_Vertex *) f_array_malloc(d_light_dynamic_layer_vertices_pool, sizeof(SDL_Vertex));
  if (!self->indices)
    self->indices = (int *) f_array_malloc(d_light_dynamic_layer_indices_pool, sizeof(int));
  self->vertices = (SDL_Vertex *) f_array_validate_access(self->vertices, (count_rays * 2));
  self->indices = (int *) f_array_validate_access(self->indices, (count_rays * 9));
  if ((self->vertices) && (self->indices) && (d_array_size(self->vertices) > (count_rays * 2)) && (d_array_size(self->indices) > (count_rays * 9))) {
    self->vertices[(*count_vertices)++] = p_light_dynamic_layer_vertex(light, 0.0f, 0.0f, offset, self->head.scale); /* the root of all the triangles */
    for (size_t index_ray = 0; index_ray < count_rays; ++index_ray) {
      const float distance = fminf((light->polygon.rays[index_ray].distance + light->wall_margin), maximum_range);
      self->vertices[(*count_vertices)++] = p_light_dynamic_layer_vertex(light, light->polygon.rays[index_ray].angle, fminf(distance, full_intensity_distance),
          offset, self->head.scale);
      self->vertices[(*count_vertices)++] = p_light_dynamic_layer_vertex(light, light->polygon.rays[index_ray].angle, distance, offset, self->head.scale);
      if ((!light->polygon.is_cone) || ((index_ray + 1) < count_rays)) { /* in a cone, the last ray doesn't join the first one */
        /* three triangles between this ray and the next one: one at full intensity and two for the penumbra */
        const int index_current = (1 + (index_ray * 2)), index_next = (1 + (((index_ray + 1) % count_rays) * 2)),
                  indices_triangles[] = {
                      0, index_current, index_next, index_current, index_next, (index_next + 1), index_current, (index_next + 1), (index_current + 1)};
        memcpy(&(self->indices[*count_indices]), indices_triangles, sizeof(indices_triangles));
        (*count_indices) += 9;
      }
    }
  } else
    result = SHIT_NO_MEMORY;
  return result;
}
static coremio_result p_light_dynamic_layer_prepare_texture(s_light_dynamic_layer *self, struct s_renderer *renderer) {
  coremio_result result = NOICE;
  if ((!self->light_texture) || (self->_last_width != self->head.width) || (self->_last_height != self->head.height)) {
    if (self->light_texture)
      SDL_DestroyTexture(self->light_texture);
    if ((self->light_texture = SDL_CreateTexture(renderer->renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, self->head.width,
             self->head.height))) {
      self->_last_width = self->head.width;
      self->_last_height = self->head.height;
      if ((SDL_SetRenderDrawBlendMode(renderer->renderer, self->blend_mode_accumulate) != 0) ||
          (SDL_SetTextureBlendMode(self->light_texture, self->blend_mode_cut) != 0) ||
          (SDL_SetTextureBlendMode(self->light_texture, self->blend_mode_tint) != 0) ||
          (SDL_SetTextureBlendMode(self->head.texture, self->head.blend_mode) != 0))
        result = SHIT_NO_SDL_TEXTURE;
    } else
      result = SHIT_NO_SDL_TEXTURE;
    if (result != NOICE)
      fprintf(stderr, "CREATION [failed] p_light_dynamic_layer_prepare_texture cannot draw the lights (SDL says '%s')\n", SDL_GetError());
  }
  return result;
}
static void p_light_dynamic_layer_require_refresh(s_light_dynamic_layer *self, const s_rectangle area) {
  for (size_t index_light = 0; index_light < self->count_lights; ++index_light)
    if ((!self->lights[index_light]->is_refresh_required) &&
        (f_rectangle_distance_from_point(area, self->lights[index_light]->cast.origin) <=
            fmaxf(self->lights[index_light]->cast.range_inside_cone, self->lights[index_light]->cast.range_outside_cone)))
      self->lights[index_light]->is_refresh_required = true;
}
static s_barf_render_area p_light_dynamic_layer_render(s_light_dynamic_layer *self, struct s_renderer *renderer) {
  s_barf_render_area result = {{0.0f, 0.0f}, {{0.0f, 0.0f}, 0.0f, 0.0f}};
  if (p_light_dynamic_layer_prepare_texture(self, renderer) == NOICE) {
    const float darkness_alpha = (self->darkness.alpha / 255.0f);
    const unsigned char intensity = roundf(fminf(fmaxf(self->color_intensity, 0.0f), 1.0f) * 255.0f);
    for (size_t index_collider = 0; index_collider < self->count_colliders; ++index_collider)
      if (memcmp(&(self->occluders[index_collider]), self->colliders[index_collider], sizeof(s_rectangle)) != 0) {
        p_light_dynamic_layer_require_refresh(self, self->occluders[index_collider]); /* the lights near where it was */
        self->occluders[index_collider] = *(self->colliders[index_collider]);
        p_light_dynamic_layer_require_refresh(self, self->occluders[index_collider]); /* and the ones near where it is now */
      }
    SDL_SetRenderTarget(renderer->renderer, self->light_texture);
    SDL_RenderClear(renderer->renderer);
    SDL_SetRenderDrawBlendMode(renderer->renderer, self->blend_mode_accumulate);
    for (size_t index_light = 0; index_light < self->count_lights; ++index_light) {
      /* the bytes after the last field are only padding, and they could be different even if nothing has changed */
      if (memcmp(&(self->lights[index_light]->_last_cast), &(self->lights[index_light]->cast),
              (offsetof(s_visibility_cast, ignore_surrounding) + sizeof(bool))) != 0)
        self->lights[index_light]->is_refresh_required = true;
      /* a light out of the view is not drawn: it is casted, if required, only when the camera reaches it */
      if (f_rectangle_distance_from_point(renderer->selected_camera->visible_area, self->lights[index_light]->cast.origin) <=
          fmaxf(self->lights[index_light]->cast.range_inside_cone, self->lights[index_light]->cast.range_outside_cone)) {
        size_t count_vertices, count_indices;
        if ((self->lights[index_light]->is_refresh_required) &&
            (f_visibility_cast(&(self->visibility), &(self->lights[index_light]->cast), self->occluders, self->count_colliders,
                 &(self->lights[index_light]->polygon)) == NOICE)) {
          self->lights[index_light]->_last_cast = self->lights[index_light]->cast;
          self->lights[index_light]->is_refresh_required = false;
        }
        if ((p_light_dynamic_layer_fill_geometry(self, self->lights[index_light], renderer->selected_camera->visible_area.origin, &count_vertices,
                 &count_indices) == NOICE) &&
            (count_indices > 0))
          SDL_RenderGeometry(renderer->renderer, NULL, self->vertices, count_vertices, self->indices, count_indices);
      }
    }
    result = (s_barf_render_area) {renderer->selected_camera->visible_area.origin,
        (s_rectangle) {{0.0f, 0.0f}, (self->head.width * self->head.scale), (self->head.height * self->head.scale)}};
    /* the darkness covers the whole texture (its color is already multiplied by its alpha), the lights are cut out from it and then their color is added */
    SDL_SetRenderTarget(renderer->renderer, self->head.texture);
    SDL_SetRenderDrawColor(renderer->renderer, roundf(self->darkness.red * darkness_alpha), roundf(self->darkness.green * darkness_alpha),
        roundf(self->darkness.blue * darkness_alpha), self->darkness.alpha);
    SDL_RenderClear(renderer->renderer);
    SDL_SetTextureBlendMode(self->light_texture, self->blend_mode_cut);
    SDL_RenderCopy(renderer->renderer, self->light_texture, NULL, NULL);
    SDL_SetTextureBlendMode(self->light_texture, self->blend_mode_tint);
    SDL_SetTextureColorMod(self->light_texture, intensity, intensity, intensity);
    SDL_RenderCopy(renderer->renderer, self->light_texture, NULL, NULL);
    SDL_SetTextureColorMod(self->light_texture, 255, 255, 255);
  } else {
    /* it would fail again at every frame: from now on the texture remains empty and the world is drawn without the night */
    self->head.f_children_render = NULL;
    self->head.blend_mode = SDL_BLENDMODE_BLEND;
  }
  return result;
}
static void p_light_dynamic_layer_delete(s_light_dynamic_layer *self) {
  if (self->light_texture) {
    SDL_DestroyTexture(self->light_texture);
    self->light_texture = NULL;
  }
  if (self->vertices) {
    f_array_free(self->vertices);
    self->vertices = NULL;
  }
  if (self->indices) {
    f_array_free(self->indices);
    self->indices = NULL;
  }
  if (self->lights) {
    for (size_t index_light = 0; index_light < self->count_lights; ++index_light)
      f_visibility_polygon_free(&(self->lights[index_light]->polygon));
    f_array_free(self->lights);
    self->lights = NULL;
  }
  if (self->colliders) {
    f_array_free(self->colliders);
    self->colliders = NULL;
  }
  if (self->occluders) {
    f_array_free(self->occluders);
    self->occluders = NULL;
  }
  f_visibility_free(&(self->visibility));
  self->count_lights = 0;
  self->count_colliders = 0;
}
s_barf_object *f_light_dynamic_layer_malloc(s_light_dynamic_layer *holder, size_t scale, s_color darkness, float color_intensity) {
  s_light_dynamic_layer *result = holder;
  if ((result) || (result = (s_light_dynamic_layer *) d_malloc(sizeof(s_light_dynamic_layer)))) {
    memset(result, 0, sizeof(s_light_dynamic_layer));
    f_dynamic_layer_malloc(&(result->head), scale);
    result->darkness = darkness;
    result->color_intensity = color_intensity;
    /* the lights are added together, both the color and the alpha (that is how bright is a point) */
    result->blend_mode_accumulate = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ONE,
        SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
    /* the brighter is the light, the less remains of the darkness */
    result->blend_mode_cut = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO,
        SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
    /* the color of the lights is added, the alpha of the darkness doesn't change */
    result->blend_mode_tint = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO,
        SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
    /* the color of the texture is already multiplied by its alpha, the alpha of the camera doesn't change */
    result->head.blend_mode = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ZERO,
        SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
    result->head.f_children_render = (l_barf_render) p_light_dynamic_layer_render;
    result->head.f_children_delete = (l_barf_delete) p_light_dynamic_layer_delete;
  }
  return (s_barf_object *) result;
}
coremio_result f_light_dynamic_layer_add_light(s_light_dynamic_layer *self, s_light *light) {
  coremio_result result = NOICE;
  if (!self->lights)
    self->lights = (s_light **) f_array_malloc(d_light_dynamic_layer_lights_pool, sizeof(s_light *));
  if ((self->lights) && ((self->lights = (s_light **) f_array_validate_access(self->lights, self->count_lights)))) {
    light->is_refresh_required = true;
    self->lights[self->count_lights++] = light;
  } else
    result = SHIT_NO_MEMORY;
  return result;
}
void f_light_dynamic_layer_remove_light(s_light_dynamic_layer *self, s_light *light) {
  for (size_t index_light = 0; index_light < self->count_lights; ++index_light)
    if (self->lights[index_light] == light) {
      f_visibility_polygon_free(&(light->polygon));
      memmove(&(self->lights[index_light]), &(self->lights[index_light + 1]), (sizeof(s_light *) * (self->count_lights - index_light - 1)));
      --self->count_lights;
      break;
    }
}
coremio_result f_light_dynamic_layer_add_collider(s_light_dynamic_layer *self, const s_rectangle *collider) {
  coremio_result result = NOICE;
  if (!self->colliders)
    self->colliders = (const s_rectangle **) f_array_malloc(d_light_dynamic_layer_colliders_pool, sizeof(const s_rectangle *));
  if (!self->occluders)
    self->occluders = (s_rectangle *) f_array_malloc(d_light_dynamic_layer_colliders_pool, sizeof(s_rectangle));
  if ((self->colliders) && (self->occluders) && ((self->colliders = (const s_rectangle **) f_array_validate_access(self->colliders, self->count_colliders))) &&
      ((self->occluders = (s_rectangle *) f_array_validate_access(self->occluders, self->count_colliders)))) {
    self->colliders[self->count_colliders] = collider;
    self->occluders[self->count_colliders++] = *collider;
    p_light_dynamic_layer_require_refresh(self, *collider);
  } else
    result = SHIT_NO_MEMORY;
  return result;
}
void f_light_dynamic_layer_remove_collider(s_light_dynamic_layer *self, const s_rectangle *collider) {
  for (size_t index_collider = 0; index_collider < self->count_colliders; ++index_collider)
    if (self->colliders[index_collider] == collider) {
      p_light_dynamic_layer_require_refresh(self, self->occluders[index_collider]);
      memmove(&(self->colliders[index_collider]), &(self->colliders[index_collider + 1]),
          (sizeof(const s_rectangle *) * (self->count_colliders - index_collider - 1)));
      memmove(&(self->occluders[index_collider]), &(self->occluders[index_collider + 1]), (sizeof(s_rectangle) * (self->count_colliders - index_collider - 1)));
      --self->count_colliders;
      break;
    }
}
