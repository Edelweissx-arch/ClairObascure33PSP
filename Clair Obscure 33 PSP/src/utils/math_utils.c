/* ============================================================================
 * math_utils.c — реализация математики 2.5D.
 *
 * ЧТО ДЕЛАЕТ:
 *   Считает изометрическую проекцию и обратную, целочисленную арифметику
 *   16.16, синус/косинус по таблице на 91 значение (без math.h),
 *   интерполяцию цвета ABGR и проверки пересечений прямоугольников.
 *
 * КАК ПОЛЬЗОВАТЬСЯ:
 *   Файл кладётся в src/utils/. Зависимостей от других модулей нет.
 * ==========================================================================*/

#include <string.h>
#include "math_utils.h"

/* sin(0..90) * 4096, шаг 1 градус. */
static const short SIN_TABLE[91] = {
       0,   71,  143,  214,  285,  356,  427,  497,  568,  638,
     708,  777,  846,  915,  983, 1051, 1118, 1185, 1251, 1317,
    1382, 1446, 1510, 1573, 1635, 1697, 1758, 1818, 1877, 1936,
    1994, 2051, 2107, 2162, 2217, 2270, 2323, 2374, 2425, 2474,
    2523, 2570, 2616, 2662, 2706, 2749, 2791, 2832, 2871, 2910,
    2947, 2983, 3018, 3052, 3084, 3115, 3145, 3174, 3201, 3227,
    3252, 3275, 3297, 3318, 3337, 3355, 3371, 3386, 3400, 3412,
    3423, 3432, 3440, 3447, 3452, 3456, 3458, 3459, 3458, 3456,
    3452, 3447, 3440, 3432, 3423, 3412, 3400, 3386, 3371, 3355,
    3337
};

int math_abs(int v)
{
    return (v < 0) ? -v : v;
}

int math_sign(int v)
{
    if (v > 0) { return 1; }
    if (v < 0) { return -1; }
    return 0;
}

int math_clamp(int v, int lo, int hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

int math_min(int a, int b)
{
    return (a < b) ? a : b;
}

int math_max(int a, int b)
{
    return (a > b) ? a : b;
}

float math_lerp(float a, float b, float t)
{
    if (t < 0.0f) { t = 0.0f; }
    if (t > 1.0f) { t = 1.0f; }
    return a + (b - a) * t;
}

float math_clampf(float v, float lo, float hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

float math_ease_out(float t)
{
    float inv;
    t = math_clampf(t, 0.0f, 1.0f);
    inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

float math_ease_in(float t)
{
    t = math_clampf(t, 0.0f, 1.0f);
    return t * t * t;
}

float math_smooth(float current, float target, float rate)
{
    rate = math_clampf(rate, 0.0f, 1.0f);
    return current + (target - current) * rate;
}

int math_fixed_mul(int a, int b)
{
    int result;
    int hi;
    int lo;
    hi = (a >> MATH_FIXED_SHIFT) * b;
    lo = ((a & 0xFFFF) * b) >> MATH_FIXED_SHIFT;
    result = hi + lo;
    return result;
}

int math_fixed_div(int a, int b)
{
    int whole;
    int rem;
    if (b == 0) { return 0; }
    whole = a / b;
    rem = a % b;
    return (whole << MATH_FIXED_SHIFT) + ((rem << MATH_FIXED_SHIFT) / b);
}

int math_fixed_from_int(int v)
{
    return v << MATH_FIXED_SHIFT;
}

int math_fixed_to_int(int v)
{
    return v >> MATH_FIXED_SHIFT;
}

void math_iso_project(float wx, float wy, float wz,
                      int tile_w, int tile_h, int z_step,
                      int *sx, int *sy)
{
    float fx;
    float fy;
    if (tile_w < 2) { tile_w = 2; }
    if (tile_h < 1) { tile_h = 1; }
    fx = (wx - wy) * (float)(tile_w / 2);
    fy = (wx + wy) * (float)(tile_h / 2) - wz * (float)z_step;
    if (sx != NULL) { *sx = (int)fx; }
    if (sy != NULL) { *sy = (int)fy; }
}

void math_iso_unproject(int sx, int sy, int tile_w, int tile_h,
                        float *wx, float *wy)
{
    float a;
    float b;
    if (tile_w < 2) { tile_w = 2; }
    if (tile_h < 1) { tile_h = 1; }
    a = (float)sx / (float)(tile_w / 2);
    b = (float)sy / (float)(tile_h / 2);
    if (wx != NULL) { *wx = (a + b) * 0.5f; }
    if (wy != NULL) { *wy = (b - a) * 0.5f; }
}

int math_distance(int x0, int y0, int x1, int y1)
{
    int dx = x1 - x0;
    int dy = y1 - y0;
    int sum = dx * dx + dy * dy;
    int root = 0;
    int step = 1;
    if (sum <= 0) { return 0; }
    while (sum >= step) {
        sum -= step;
        step += 2;
        root++;
    }
    return root;
}

int math_manhattan(int x0, int y0, int x1, int y1)
{
    return math_abs(x1 - x0) + math_abs(y1 - y0);
}

float math_sin(int degrees)
{
    int d = degrees % 360;
    int q;
    int idx;
    float v;

    if (d < 0) { d += 360; }
    q = d / 90;
    idx = d % 90;

    if (q == 0) {
        v = (float)SIN_TABLE[idx];
    } else if (q == 1) {
        v = (float)SIN_TABLE[90 - idx];
    } else if (q == 2) {
        v = -(float)SIN_TABLE[idx];
    } else {
        v = -(float)SIN_TABLE[90 - idx];
    }
    return v / 4096.0f;
}

float math_cos(int degrees)
{
    return math_sin(degrees + 90);
}

unsigned int math_color_lerp(unsigned int a, unsigned int b, int t)
{
    unsigned int ar, ag, ab, aa;
    unsigned int br, bg, bb, ba;
    unsigned int r, g, bl, al;

    t = math_clamp(t, 0, 255);
    ar = a & 0xFFu; ag = (a >> 8) & 0xFFu;
    ab = (a >> 16) & 0xFFu; aa = (a >> 24) & 0xFFu;
    br = b & 0xFFu; bg = (b >> 8) & 0xFFu;
    bb = (b >> 16) & 0xFFu; ba = (b >> 24) & 0xFFu;

    r  = (ar * (255 - t) + br * t) / 255u;
    g  = (ag * (255 - t) + bg * t) / 255u;
    bl = (ab * (255 - t) + bb * t) / 255u;
    al = (aa * (255 - t) + ba * t) / 255u;
    return r | (g << 8) | (bl << 16) | (al << 24);
}

int math_rect_overlap(int ax, int ay, int aw, int ah,
                      int bx, int by, int bw, int bh)
{
    if (ax + aw <= bx) { return 0; }
    if (bx + bw <= ax) { return 0; }
    if (ay + ah <= by) { return 0; }
    if (by + bh <= ay) { return 0; }
    return 1;
}

int math_point_in_rect(int px, int py, int rx, int ry, int rw, int rh)
{
    if (px < rx || py < ry) { return 0; }
    if (px >= rx + rw || py >= ry + rh) { return 0; }
    return 1;
}