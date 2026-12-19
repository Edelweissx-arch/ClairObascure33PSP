/* ============================================================================
 * math_utils.h — математика для 2.5D без math.h.
 *
 * ЧТО ТУТ:
 *   Целочисленные и плавающие утилиты, проекция изометрии, обратная
 *   проекция, таблица синусов, интерполяция цвета, проверка пересечений.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Подключай из любого модуля. Все функции чистые, без состояния.
 * ==========================================================================*/

#ifndef CO_MATH_UTILS_H
#define CO_MATH_UTILS_H

#define MATH_FIXED_SHIFT   16
#define MATH_ONE           (1 << MATH_FIXED_SHIFT)
#define MATH_PI_X1000      3142

int   math_abs(int v);
int   math_sign(int v);
int   math_clamp(int v, int lo, int hi);
int   math_min(int a, int b);
int   math_max(int a, int b);

float math_lerp(float a, float b, float t);
float math_clampf(float v, float lo, float hi);
float math_ease_out(float t);
float math_ease_in(float t);
float math_smooth(float current, float target, float rate);

int   math_fixed_mul(int a, int b);
int   math_fixed_div(int a, int b);
int   math_fixed_from_int(int v);
int   math_fixed_to_int(int v);

void  math_iso_project(float wx, float wy, float wz,
                       int tile_w, int tile_h, int z_step,
                       int *sx, int *sy);
void  math_iso_unproject(int sx, int sy, int tile_w, int tile_h,
                         float *wx, float *wy);

int   math_distance(int x0, int y0, int x1, int y1);
int   math_manhattan(int x0, int y0, int x1, int y1);
float math_sin(int degrees);
float math_cos(int degrees);

unsigned int math_color_lerp(unsigned int a, unsigned int b, int t);
int   math_rect_overlap(int ax, int ay, int aw, int ah,
                        int bx, int by, int bw, int bh);
int   math_point_in_rect(int px, int py, int rx, int ry, int rw, int rh);

#endif