#include "scene.cpp"
int main() {
    Mesh m;
    float low = 1, high = 1, edge0 = 1, edge1 = 0, crayon = 1;
    for (int i = 0; i < 600; i++) {
        m.v.clear();
        Lens l = stage(m, i / 24.f);
        if (i <= 322) {
            auto c = grip[int(l.t * 96)];
            V v = Sheet{i / 24.f, c}.point(c.x, c.y) + V(0, 0, c.h) - l.target;
            v = {v.x * cosf(l.yaw) + v.y * sinf(l.yaw), v.y * cosf(l.yaw) - v.x * sinf(l.yaw), v.z};
            float d =
                l.distance / (l.distance + v.y * sinf(l.angle) - v.z * cosf(l.angle)) / l.width;
            float x = v.x * d + .5f,
                  y = .5f - (v.y * cosf(l.angle) + v.z * sinf(l.angle)) * d * 16 / 9;
            if (c.p > .02f)
                crayon = std::min(crayon, std::min({x, 1 - x, y, 1 - y}));
            if (c.p > .02f && (x < .04 || x > .96 || y < .04 || y > .96))
                fprintf(stderr, "crayon %d %.3f %.3f\n", i, x, y);
        }
        if (i < 248)
            continue;
        if (i >= 318 && i <= 378) {
            V p = V(-54, -31, 0) - l.target;
            float x = p.x * cosf(l.yaw) + p.y * sinf(l.yaw),
                  y = p.y * cosf(l.yaw) - p.x * sinf(l.yaw);
            float v = .5f + x * l.distance /
                                (l.distance + y * sinf(l.angle) - p.z * cosf(l.angle)) / l.width;
            edge0 = std::min(edge0, v);
            edge1 = std::max(edge1, v);
        }
        float top = 1, bottom = 1, left = 1, right = 1;
        for (auto &a : m.v)
            if (a.mat >= 6 && a.mat < 12 && a.mat - floorf(a.mat) < .408) {
                V p = a.p - l.target;
                p = {p.x * cosf(l.yaw) + p.y * sinf(l.yaw), p.y * cosf(l.yaw) - p.x * sinf(l.yaw),
                     p.z};
                float c = cosf(l.angle), s = sinf(l.angle);
                float d = l.distance / (l.distance + p.y * s - p.z * c) / l.width;
                float y = (p.y * c + p.z * s) * d * 16 / 9;
                top = std::min(top, .5f - y);
                bottom = std::min(bottom, .5f + y);
                left = std::min(left, .5f + p.x * d);
                right = std::min(right, .5f - p.x * d);
            }
        high = std::min(high, top);
        low = std::min(low, bottom);
        if (i % 6 == 0 || top < .02f || bottom < .02f)
            printf("%d %.3f %.3f %.3f %.3f\n", i, top, bottom, left, right);
    }
    fprintf(stderr, "min top %.4f bottom %.4f\n", high, low);
    fprintf(stderr, "tip minimum margin during pressure %.4f\n", crayon);
    fprintf(stderr, "paper x fraction at left edge 318-378 %.4f to %.4f\n", edge0, edge1);
    return (low < .045 || high < .045 || crayon < .025 || edge1 - edge0 > .03);
}
