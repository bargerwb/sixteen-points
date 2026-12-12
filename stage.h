#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
struct V {
    float x, y, z;
    V(float a = 0) : x(a), y(a), z(a) {}
    V(float a, float b, float c) : x(a), y(b), z(c) {}
    V operator-() const { return {-x, -y, -z}; }
};
#define OP(o)                                                                                      \
    inline V operator o(V a, V b) { return V(a.x o b.x, a.y o b.y, a.z o b.z); }                   \
    inline V &operator o## = (V & a, V b) { return a = a o b; }
OP(+)
OP(-)
OP(*)
OP(/)
#undef OP
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) {
    return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
inline float len(V a) { return sqrtf(dot(a, a)); }
inline V unit(V a) { return a / std::max(1.e-12f, len(a)); }
inline V mix(V a, V b, float f) { return a + (b - a) * f; }
inline float sat(float f) { return std::min(1.f, std::max(f, 0.f)); }
inline float smooth(float a, float b, float x) {
    float f = sat((x - a) / (b - a));
    return f * f * (3 - 2 * f);
}
struct Vertex {
    V p, n, c;
    float mat;
};
struct Mesh {
    std::vector<Vertex> v;
    void face(V a, V b, V c, V na, V nb, V nc, V ca, V cb, V cc, int mat = 0) {
        float k = mat;
        v.push_back({a, na, ca, k});
        v.push_back({b, nb, cb, k});
        v.push_back({c, nc, cc, k});
    }
    void tri(V a, V b, V c, V color, int mat = 0) {
        V n = unit(cross(b - a, c - a));
        face(a, b, c, n, n, n, color, color, color, mat);
    }
    void ball(V center, V radii, V color, int mat = 0, int slices = 16, int rings = 10) {
        V last[512];
        V prev, up;
        for (int i = 0; i <= rings; i++) {
            float a = M_PI * (float(i) / rings - .5f);
            for (int j = 0; j <= slices; j++) {
                float u = M_PI * 2 * j / slices;
                V n = V(cosf(u) * cosf(a), sinf(u) * cosf(a), sinf(a));
                auto p = [&](V f) { return center + f * radii; };
                auto h = [&](V f) { return unit(f / radii); };
                if (i && j) {
                    V q = last[j];
                    face(p(up), p(q), p(n), h(up), h(q), h(n), color, color, color, mat);
                    face(p(up), p(n), p(prev), h(up), h(n), h(prev), color, color, color, mat);
                }
                if (i)
                    up = last[j];
                last[j] = prev = n;
            }
        }
    }
    void tube(V a, V b, float ra, float rb, V color, int mat = 0, int sides = 10) {
        V u = unit(b - a), r = unit(cross(u, fabsf(u.z) > .9 ? V(0, 1, 0) : V(0, 0, 1))),
          s = cross(u, r), prev = r;
        V bias = u * ((ra - rb) / std::max(.00001f, len(b - a)));
        for (int j = 1; j <= sides; j++) {
            float t = 2 * M_PI * j / sides;
            V q = r * cosf(t) + s * sinf(t), n = unit(q + bias), p = unit(prev + bias);
            face(a + prev * ra, a + q * ra, b + q * rb, p, n, n, color, color, color, mat);
            face(a + prev * ra, b + q * rb, b + prev * rb, p, n, p, color, color, color, mat);
            prev = q;
        }
    }
};
void stag(Mesh &, float);
void hands(Mesh &, float, V, V, float);
