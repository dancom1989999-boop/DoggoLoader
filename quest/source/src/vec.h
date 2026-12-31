// Small vector maths, the same way round as Unity.
#pragma once
#include "il2.h"
#include <math.h>
#include <stdlib.h>
#define PI 3.14159265f
static inline V3 vadd(V3 a, V3 b) { return (V3){ a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline V3 vsub(V3 a, V3 b) { return (V3){ a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline V3 vmul(V3 a, float f) { return (V3){ a.x * f, a.y * f, a.z * f }; }
static inline float vdot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 vcross(V3 a, V3 b) { return (V3){ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline float vlen(V3 a) { return sqrtf(vdot(a, a)); }
static inline float vdist(V3 a, V3 b) { return vlen(vsub(a, b)); }
static inline V3 vunit(V3 a) { float l = vlen(a); return l > 1e-5f ? vmul(a, 1 / l) : (V3){ 0, 0, 1 }; }
static inline V3 vlerp(V3 a, V3 b, float t) { return vadd(a, vmul(vsub(b, a), t < 0 ? 0 : t > 1 ? 1 : t)); }
static inline V3 vup(V3 a, float y) { a.y += y; return a; }
static inline int vfine(V3 a) { return isfinite(a.x) && isfinite(a.y) && isfinite(a.z) && vlen(a) < 1e5f; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float clamp01(float v) { return clampf(v, 0, 1); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * clamp01(t); }
static inline float smooth(float t) { t = clamp01(t); return t * t * (3 - 2 * t); }
static inline float angle_to(float a, float b) { float d = fmodf(b - a, 360); return d > 180 ? d - 360 : d < -180 ? d + 360 : d; }
static inline float yaw_of(V3 v) { return atan2f(v.x, v.z) * 180 / PI; }
static inline Q4 qmul(Q4 a, Q4 b)
{
    return (Q4){ a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y + a.y * b.w + a.z * b.x - a.x * b.z,
                 a.w * b.z + a.z * b.w + a.x * b.y - a.y * b.x, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
}
static inline Q4 qturn(float x, float y, float z)               // Quaternion.Euler
{
    x *= PI / 360; y *= PI / 360; z *= PI / 360;
    return qmul(qmul((Q4){ 0, sinf(y), 0, cosf(y) }, (Q4){ sinf(x), 0, 0, cosf(x) }), (Q4){ 0, 0, sinf(z), cosf(z) });
}
static inline V3 qrot(Q4 q, V3 v)
{
    V3 u = { q.x, q.y, q.z }, t = vmul(vcross(u, v), 2);
    return vadd(vadd(v, vmul(t, q.w)), vcross(u, t));
}
static inline Q4 qlook(V3 v) { v = vunit(v); return qturn(-asinf(clampf(v.y, -1, 1)) * 180 / PI, yaw_of(v), 0); }
static inline float rnd(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }
static inline V3 rball(void) { V3 v; do v = (V3){ rnd(-1, 1), rnd(-1, 1), rnd(-1, 1) }; while (vdot(v, v) > 1); return v; }
