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
#ifndef BARFETTO_VISIBILITY_H
#define BARFETTO_VISIBILITY_H
#include <coremio/result.h>
#include "rectangle.h"
#define d_visibility_epsilon 1e-6f
#define d_visibility_pi 3.14159265358979323846
#define d_visibility_two_pi 6.28318530717958647693
#define d_visibility_degrees_to_radians(d) ((((float) (d)) * d_visibility_pi) / 180.0f)
#define d_visibility_radians_to_degrees(r) ((((float) (r)) * 180.0f) / d_visibility_pi)
#define d_visibility_occluders_pool 32
#define d_visibility_ray_pool 32
#define d_visibility_ray_corner_offset 0.0005f
typedef struct s_visibility_ray {
  float angle, distance;
} s_visibility_ray;
typedef struct s_visibility_polygon {
  s_point origin;
  s_visibility_ray *rays;
  size_t count;
  bool is_cone;
} s_visibility_polygon;
#define d_visibility_cast_compare(l, r)                                                                                                                        \
  ((d_point_compare((l).origin, (r).origin)) && ((l).direction == (r).direction) && ((l).half_cone_radians == (r).half_cone_radians) &&                        \
      ((l).range_inside_cone == (r).range_inside_cone) && ((l).range_outside_cone == (r).range_outside_cone) && ((l).rays == (r).rays) &&                      \
      ((l).ignore_surrounding == (r).ignore_surrounding))
typedef struct s_visibility_cast {
  s_point origin;
  float direction, half_cone_radians, range_inside_cone, range_outside_cone;
  size_t rays;
  bool ignore_surrounding;
} s_visibility_cast;
#define d_visibility_occluder_compare(r, l) ((d_rectangle_compare((l).area, (r).area)) && ((l).distance == (r).distance))
typedef struct s_visibility_occluder {
  s_rectangle area;
  float distance;
} s_visibility_occluder;
typedef struct s_visibility {
  s_visibility_occluder *occluders;
  size_t count;
} s_visibility;
extern float f_visibility_single_ray_cast(s_point origin, float angle_radians, float range, const s_rectangle *occluders, size_t count);
extern coremio_result f_visibility_add_occluder(s_visibility *visibility, const s_visibility_cast *cast, const s_rectangle *occluder);
extern coremio_result f_visibility_cast(s_visibility *visibility, const s_visibility_cast *cast, s_visibility_polygon *polygon);
extern void f_visibility_reset_occluders(s_visibility *visibility);
extern bool f_visibility_polygon_holds(const s_visibility_polygon *polygon, s_point point);
extern void f_visibility_polygon_free(s_visibility_polygon *polygon);
extern void f_visibility_free(s_visibility *visibility);
#endif // BARFETTO_VISIBILITY_H
