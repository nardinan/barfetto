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
#include "../include/barfetto/visibility.h"
#include <math.h>
#include "barfetto/rectangle.h"
#include "coremio/array.h"
#include "coremio/result.h"
static float p_visibility_ray_cast_hit_distance(const s_rectangle *area, const s_point origin, const float direction_x, const float direction_y) {
  float result = -1.0;
  const float step_x = ((direction_x < d_visibility_epsilon) && (direction_x > (-d_visibility_epsilon))) ? d_visibility_epsilon : direction_x,
              step_y = ((direction_y < d_visibility_epsilon) && (direction_y > (-d_visibility_epsilon))) ? d_visibility_epsilon : direction_y,
              near_x = ((area->origin.x - origin.x) / step_x), far_x = (((area->origin.x + area->width) - origin.x) / step_x),
              near_y = ((area->origin.y - origin.y) / step_y), far_y = (((area->origin.y + area->height) - origin.y) / step_y),
              enter = fmaxf(fminf(near_x, far_x), fminf(near_y, far_y)), leave = fminf(fmaxf(near_x, far_x), fmaxf(near_y, far_y));
  if ((enter <= leave) && (leave > 0.0f))
    result = fmaxf(enter, 0.0f);
  return result;
}
float f_visibility_single_ray_cast(s_point origin, float angle_radians, float range, const s_rectangle *occluders, size_t count) {
  const float direction_x = cosf(angle_radians), direction_y = sinf(angle_radians);
  float result = range; /* nothing in the way: the whole range */
  for (size_t index_occluder = 0; index_occluder < count; ++index_occluder) {
    const float hit = p_visibility_ray_cast_hit_distance(&(occluders[index_occluder]), origin, direction_x, direction_y);
    if ((hit >= 0.0f) && (hit < result))
      result = hit;
  }
  return result;
}
static int p_visibility_compare_occluders(const s_visibility_occluder *left, const s_visibility_occluder *right) {
  int result = 0;
  if (((left->filled) && (right->filled) && (left->distance < right->distance)) || ((left->filled) && (!right->filled)))
    result = -1;
  else if (((left->filled) && (right->filled) && (left->distance > right->distance)) || ((!left->filled) && (right->filled)))
    result = 1;
  return result;
}
static coremio_result p_visibility_select_occluders(s_visibility *visibility, const s_visibility_cast *cast, const s_rectangle *occluders, const size_t count) {
  coremio_result result = NOICE;
  if ((visibility->occluders) ||
      ((visibility->occluders = (s_visibility_occluder *) f_array_malloc(d_visibility_occluders_pool, sizeof(s_visibility_occluder))))) {
    const float maximum_distance_accepted_occluders = fmaxf(cast->range_inside_cone, cast->range_outside_cone);
    size_t index_selected_occluder = 0;
    for (size_t index_occluder = 0; (index_occluder < count) && (result == NOICE); ++index_occluder)
      if ((!cast->ignore_surrounding) || (!f_rectangle_contains_point(occluders[index_occluder], cast->origin))) {
        const float distance = f_rectangle_distance_from_point(occluders[index_occluder], cast->origin);
        if (distance <= maximum_distance_accepted_occluders) {
          if ((visibility->occluders = (s_visibility_occluder *) f_array_validate_access(visibility->occluders, index_selected_occluder))) {
            visibility->occluders[index_selected_occluder] = (s_visibility_occluder) {occluders[index_occluder], distance, true};
            ++index_selected_occluder;
          } else
            result = SHIT_NO_MEMORY;
        }
      }
    if ((result == NOICE) && (index_selected_occluder > 1))
      qsort(visibility->occluders, index_selected_occluder, sizeof(s_visibility_occluder),
          (int (*)(const void *, const void *)) p_visibility_compare_occluders);
  } else
    result = SHIT_NO_MEMORY;
  return result;
}
static bool p_visibility_is_cone(const s_visibility_cast *cast) {
  /* the outcome is going to be a cone if - and only if - the half cone radians are less than pi (so less than 180deg) and we have no range outside the cone */
  return ((cast->range_outside_cone < d_visibility_epsilon) && (cast->half_cone_radians < d_visibility_pi));
}
static bool p_visibility_is_angle_inside_cone(const s_visibility_cast *cast, const float normalized_angle_radians) {
  /* the angle is always inside if the half cone radians covers the whole half-a-circle area, otherwise only if the angle is inside the range defined */
  return ((cast->half_cone_radians >= d_visibility_pi) || (fabsf(normalized_angle_radians - cast->direction) <= cast->half_cone_radians));
}
static coremio_result p_visibility_add_ray(s_visibility *visibility, const s_visibility_cast *cast, const float normalized_angle_radians,
    s_visibility_polygon *polygon, size_t *current_index_casted_ray) {
  coremio_result result = NOICE;
  if ((polygon->rays) || ((polygon->rays = (s_visibility_ray *) f_array_malloc(d_visibility_ray_pool, sizeof(s_visibility_ray))))) {
    const float direction_x = cosf(normalized_angle_radians), direction_y = sinf(normalized_angle_radians);
    float selected_range = cast->range_inside_cone, picked_distance;
    if ((!polygon->is_cone) && (!p_visibility_is_angle_inside_cone(cast, normalized_angle_radians)))
      selected_range = cast->range_outside_cone;
    picked_distance = selected_range;
    for (size_t index_occluder = 0; (index_occluder < d_array_size(visibility->occluders)) && (visibility->occluders[index_occluder].filled) &&
        (visibility->occluders[index_occluder].distance < picked_distance);
        ++index_occluder) {
      const float hit = p_visibility_ray_cast_hit_distance(&(visibility->occluders[index_occluder].area), cast->origin, direction_x, direction_y);
      if ((hit >= 0.0f) && (hit < picked_distance))
        picked_distance = hit;
    }
    if ((polygon->rays = (s_visibility_ray *) f_array_validate_access(polygon->rays, *current_index_casted_ray))) {
      polygon->rays[*current_index_casted_ray] = (s_visibility_ray) {normalized_angle_radians, picked_distance, true};
      ++(*current_index_casted_ray);
    } else
      result = SHIT_NO_MEMORY;
  } else
    result = SHIT_NO_MEMORY;
  return result;
}
static coremio_result p_visibility_add_corners(s_visibility *visibility, const s_visibility_cast *cast, const s_rectangle *area, s_visibility_polygon *polygon,
    size_t *current_index_casted_ray) {
  coremio_result result = NOICE;
  const float angle_radians_corners[4 /* corners */] = {atan2f((area->origin.y - cast->origin.y), (area->origin.x - cast->origin.x)),
      atan2f((area->origin.y - cast->origin.y), ((area->origin.x + area->width) - cast->origin.x)),
      atan2f(((area->origin.y + area->height) - cast->origin.y), ((area->origin.x + area->width) - cast->origin.x)),
      atan2f(((area->origin.y + area->height) - cast->origin.y), (area->origin.x - cast->origin.x))};
  float angle_radians_total[4 /* corner */ * 2 /* offsets */];
  for (size_t index_corner = 0; index_corner < 4; ++index_corner) {
    angle_radians_total[(index_corner * 2)] = angle_radians_corners[index_corner] + d_visibility_ray_corner_offset;
    angle_radians_total[(index_corner * 2) + 1] = angle_radians_corners[index_corner] - d_visibility_ray_corner_offset;
  };
  for (size_t index_angle_radians = 0; (index_angle_radians < (4 * 2)) && (result == NOICE); ++index_angle_radians) {
    const float normalized_angle_radians = (cast->direction + remainderf((angle_radians_total[index_angle_radians] - cast->direction), d_visibility_two_pi));
    if ((!polygon->is_cone) || (p_visibility_is_angle_inside_cone(cast, normalized_angle_radians)))
      result = p_visibility_add_ray(visibility, cast, normalized_angle_radians, polygon, current_index_casted_ray);
  }
  return result;
}
static int p_visibility_compare_rays(const s_visibility_ray *left, const s_visibility_ray *right) {
  int result = 0;
  if (((left->filled) && (right->filled) && (left->angle < right->angle)) || ((left->filled) && (!right->filled)))
    result = -1;
  else if (((left->filled) && (right->filled) && (left->angle > right->angle)) || ((!left->filled) && (right->filled)))
    result = 1;
  return result;
}
coremio_result f_visibility_cast(s_visibility *visibility, const s_visibility_cast *cast, const s_rectangle *occluders, size_t count,
    s_visibility_polygon *polygon) {
  coremio_result result = NOICE;
  if (cast->rays > 1) {
    float first_angle_radians = 0.0f, step_radians = (d_visibility_two_pi / cast->rays);
    size_t current_index_casted_ray = 0;
    if (polygon->rays)
      for (size_t index_ray = 0; index_ray < d_array_size(polygon->rays); ++index_ray)
        polygon->rays[index_ray].filled = false;
    if (visibility->occluders)
      for (size_t index_occluder = 0; index_occluder < d_array_size(visibility->occluders); ++index_occluder)
        visibility->occluders[index_occluder].filled = false;
    polygon->origin = cast->origin;
    if ((polygon->is_cone = p_visibility_is_cone(cast))) {
      first_angle_radians = cast->direction - cast->half_cone_radians;
      step_radians = ((2.0f * (float) cast->half_cone_radians) / (cast->rays - 1));
    }
    if ((result = p_visibility_select_occluders(visibility, cast, occluders, count)) == NOICE) {
      for (size_t index_ray = 0; (index_ray < cast->rays) && (result == NOICE); ++index_ray) {
        const float normalized_angle_radians = (cast->direction +
            remainderf((first_angle_radians + (index_ray * step_radians)) - cast->direction, d_visibility_two_pi));
        result = p_visibility_add_ray(visibility, cast, normalized_angle_radians, polygon, &current_index_casted_ray);
      }
      for (size_t index_occluder = 0;
          (index_occluder < d_array_size(visibility->occluders)) && (visibility->occluders[index_occluder].filled) && (result == NOICE); ++index_occluder)
        result = p_visibility_add_corners(visibility, cast, &(visibility->occluders[index_occluder].area), polygon, &current_index_casted_ray);
    }
    if ((result == NOICE) && (current_index_casted_ray > 1))
      qsort(polygon->rays, current_index_casted_ray, sizeof(s_visibility_ray), (int (*)(const void *, const void *)) p_visibility_compare_rays);
  } else
    result = SHIT_INVALID_PARAMETERS;
  return result;
}
bool f_visibility_polygon_holds(const s_visibility_polygon *polygon, s_point point) {
  bool result = false;
  size_t count_filled_rays = 0;
  if (polygon->rays)
    while ((count_filled_rays < d_array_size(polygon->rays)) && (polygon->rays[count_filled_rays].filled))
      ++count_filled_rays;
  if (count_filled_rays > 1) {
    const float offset_x = (point.x - polygon->origin.x), offset_y = (point.y - polygon->origin.y);
    float point_angle_radians = fmodf((atan2f(offset_y, offset_x) - polygon->rays[0].angle), d_visibility_two_pi);
    size_t current_index_left = 0;
    if (point_angle_radians < 0.0f)
      point_angle_radians += d_visibility_two_pi;
    while ((current_index_left < count_filled_rays) && ((polygon->rays[current_index_left].angle - polygon->rays[0].angle) <= point_angle_radians))
      ++current_index_left;
    if ((!polygon->is_cone) || (current_index_left < count_filled_rays)) { /* if we're in a cone, there's no ray after the last one. If we're in a circle, after
                                                                              the last ray there's again the first one */
      const size_t current_index_right = (current_index_left-- % count_filled_rays);
      const float left_x = (cosf(polygon->rays[current_index_left].angle) * polygon->rays[current_index_left].distance),
                  left_y = (sinf(polygon->rays[current_index_left].angle) * polygon->rays[current_index_left].distance),
                  right_x = (cosf(polygon->rays[current_index_right].angle) * polygon->rays[current_index_right].distance),
                  right_y = (sinf(polygon->rays[current_index_right].angle) * polygon->rays[current_index_right].distance);
      result = ((((right_x - left_x) * (offset_y - left_y)) - ((right_y - left_y) * (offset_x - left_x))) >= 0.0f);
    }
  }
  return result;
}
void f_visibility_polygon_free(s_visibility_polygon *polygon) {
  if (polygon->rays) {
    f_array_free(polygon->rays);
    polygon->rays = NULL;
  }
}
void f_visibility_free(s_visibility *visibility) {
  if (visibility->occluders) {
    f_array_free(visibility->occluders);
    visibility->occluders = NULL;
  }
}
