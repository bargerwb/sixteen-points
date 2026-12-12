#pragma once
#include "stage.h"
#include <initializer_list>

// Two original drawings. Local coordinates are in millimetres.
// Layer offsets go towards the viewer, leaving the pencil tip planted.
namespace smallhands {
struct PT {
    float x = 0, y = 0;
    PT operator+(PT a) const { return {x + a.x, y + a.y}; }
    PT operator-(PT a) const { return {x - a.x, y - a.y}; }
    PT operator*(float s) const { return {x * s, y * s}; }
    float dp(PT p) const { return x * p.x + y * p.y; }
    float mag() const { return sqrtf(x * x + y * y); }
    PT perp() const { return {-y, x}; }
};
using Line = std::vector<PT>;
inline V tint(unsigned rgb) { return V((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255) / 255; }
const V peach = tint(0xffd4a5), coral = tint(0xf38b69), sepia = tint(0x853e2a),
        plum = tint(0x6e405c), cream = tint(0xffefc0), nail = tint(0xffe6cc), sea = tint(0x348a82),
        pine = tint(0x17465b), ice = tint(0x8fbc9e), gold = tint(0xffbe38);
struct Pad {
    Mesh &m;
    V o, X, Y, n;
    float depth = 0;
    unsigned seed = 101, order = 0;
    float wig() {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) * (1.f / 16777216.f) - .5f;
    }
    float curl = 0;
    PT bent(PT p) const {
        float r = curl * smooth(-5.7, -11.7, p.x - .42 * p.y) * smooth(-36, 15, p.y);
        return {p.x - r * 3.f, p.y - r * 20};
    }
    V at(PT p) const {
        p = bent(p);
        return o + X * p.x + Y * p.y + n * depth;
    }
    void next() {
        depth += .016f;
        seed = 101u + 363403u * (++order);
    }
    void mark(PT a, PT b, V c, float w, int mat = 31, float rough = 1.f) {
        const unsigned keep = seed * 1664525u + 1013904223u;
        auto vec = b - a;
        int count = std::max(1, int(vec.mag() * .69f));
        PT N = vec.perp() * (1 / std::max(.01f, vec.mag()));
        PT last = a;
        float r = w * (1 + wig() * .2f);
        PT extend = vec * (.11f / std::max(.01f, vec.mag()));
        for (int i = 1; i <= count; i++) {
            float f = i / float(count);
            PT p = a + vec * f + N * (i == count ? 0.f : .46f * wig() * rough);
            float s = w * (1 + wig() * .39f);
            V A = at(last - N * r - extend), B = at(last + N * r - extend),
              C = at(p + N * s + extend), D = at(p - N * s + extend);
            V col = c * (1 + .145f * wig());
            m.tri(A, B, C, col, mat);
            m.tri(A, C, D, col, mat);
            last = p;
            r = s;
        }
        seed = keep;
    }
    // A loose contour, then a weaker attempt that misses the first one.
    void stroke(const Line &p, V c, float w = .53f, bool loop = false, int mat = 31) {
        next();
        int count = int(p.size()) - !loop;
        for (int i = 0; i < count; i++)
            mark(p[i], p[(i + 1) % p.size()], c, w, mat);
    }
    void outline(const Line &p, V c, float w) {
        stroke(p, c, w, true);
        float phase = wig() * 7;
        Line repeat;
        for (int i = 0; i < (int)p.size(); i++)
            repeat.push_back(p[i] + PT{.56f * sinf(i * .31f + phase) + .27f * wig(),
                                       .69f * cosf(i * .44f) + .22f * wig()});
        stroke(repeat, mix(c, coral, .15f), w * .38f, true, 32);
    }
    Line curve(const Line &p) {
        Line s;
        int size = p.size();
        for (int i = 0; i < size; i++) {
            PT a = p[(i + size - 1) % size], b = p[i], c = p[(i + 1) % size], d = p[(i + 2) % size];
            int k = std::clamp(int((b - c).mag() * .44f), 2, 14);
            for (int j = 0; j < k; j++) {
                float f = float(j) / k;
                s.push_back(
                    b +
                    ((c - a) + ((a * 2 - b * 5 + c * 4 - d) + ((b - c) * 3 + d - a) * f) * f) *
                        (.5f * f) +
                    PT{wig(), wig()} * .31f);
            }
        }
        return s;
    }
    // Cut a simple concave polygon into triangles, keeping finger webs open.
    void fill(Line vertices, V color) {
        float keep = curl;
        for (auto &v : vertices)
            v = bent(v);
        curl = 0;
        next();
        float area = 0;
        for (int i = 0; i < vertices.size(); i++)
            area += vertices[i].perp().dp(vertices[(i + 1) % vertices.size()]);
        if (area < 0)
            std::reverse(vertices.begin(), vertices.end());
        int tries = 0;
        while (vertices.size() >= 3) {
            int count = vertices.size();
            if (tries >= count)
                break;
            int i = tries++, j = (i + 1) % count, k = (i + 2) % count;
            PT a = vertices[i], b = vertices[j], c = vertices[k];
            auto side = [](PT a, PT b, PT p) { return (b - a).perp().dp(p - a); };
            if (side(a, b, c) < 0)
                continue;
            bool ok = true;
            for (int u = 0; u < count && ok; u++) {
                if (u == i || u == j || u == k)
                    continue;
                PT p = vertices[u];
                if (side(a, b, p) >= 0 && side(b, c, p) >= 0 && side(c, a, p) >= 0)
                    ok = false;
            }
            if (ok) {
                m.tri(at(a), at(b), at(c), color, 30);
                vertices.erase(vertices.begin() + j);
                tries = 0;
            }
        }
        curl = keep;
    }
    // Individual broad, overlapping strokes run at a different slant on each part.
    void hatch(const Line &p, float a, V c, float pitch = 1.53f) {
        next();
        PT dir = {cosf(a), sinf(a)}, s = dir.perp();
        float low = 500, high = -500;
        for (auto v : p) {
            low = std::min(low, v.dp(s));
            high = std::max(high, v.dp(s));
        }
        Line intersections;
        int index = 0;
        for (float y = low + .34f; y < high; y += pitch) {
            intersections.clear();
            for (int i = 0; i < p.size(); i++) {
                PT b = p[i], e = p[(i + 1) % p.size()];
                float l = b.dp(s), r = e.dp(s);
                if ((l <= y) == (r <= y))
                    continue;
                intersections.push_back(b + (e - b) * ((y - l) / (r - l)));
            }
            std::sort(intersections.begin(), intersections.end(),
                      [&](PT a, PT b) { return dir.dp(a) < dir.dp(b); });
            for (int i = 0; i + 1 < intersections.size(); i += 2) {
                PT b = intersections[i] - dir * (.5f + wig() * 2.9f),
                   e = intersections[i + 1] + dir * (.2f + wig() * 2.1f) + s * (wig() * 2.3f);
                if (index++ % 2)
                    std::swap(b, e);
                mark(b, e, c * (1 + .15f * wig()), pitch * (.42f + wig() * .33f), 32, 1.6f);
            }
        }
    }
    void skin(const Line &points, float angle, V base = peach, float w = .68f) {
        Line p = curve(points);
        fill(p, base);
        hatch(p, angle, coral);
        outline(p, sepia, w);
    }
    void smallNail(PT center, PT d, float height = 3.f, float width = 3.25f) {
        PT x = d.perp() * width, y = d * height;
        Line p = curve({center - y * .75f - x * .85f, center - y, center - y * .61f + x * .9f,
                        center + y * .83f + x * .81f, center + y, center + y * .8f - x * .87f});
        fill(p, nail);
        hatch(p, .17f, peach, 1.3f);
        stroke(p, sepia, .36f, true);
        stroke({center + y * .47f - x * .66f, center + y * .66f, center + y * .56f + x * .63f},
               cream, .4f);
    }
    void fold(PT center, PT axis, float w) {
        PT a = axis.perp() * w;
        stroke({center - a, center - axis * .62f, center + a}, sepia, .32f);
        stroke({center - a * .56f - axis * 1.36f, center - axis * 1.84f,
                center + a * .88f - axis * 1.3f},
               coral, .39f);
    }
    void cuff(PT origin, PT dir, float radius) {
        auto P = [&](float u, float v) { return origin + dir * u + dir.perp() * v; };
        Line edge =
            curve({P(-1, -radius), P(10, -radius - 2), P(14, -radius - 1), P(26, -radius - 5),
                   P(36, -radius - 3), P(53, -radius - 6), P(142, -radius - 6), P(140, radius + 7),
                   P(49, radius + 6), P(32, radius + 3), P(26, radius + 6), P(11, radius + 1),
                   P(1, radius), P(-2, 1)});
        fill(edge, sea);
        hatch(edge, atan2f(dir.y, dir.x) + .087f, pine, 2.31f);
        outline(edge, pine, .8f);
        for (int j = 0; j < 7; j++) {
            float v = (j - 3) * radius * .3f;
            stroke({P(2, v), P(8, v + .74f), P(15, v - 1)}, pine, .52f);
            stroke({P(20, v - 1.5f), P(25, v + 2), P(31, v + .4f), P(35, v - 1), P(54, v + 2),
                    P(80, v)},
                   j % 2 ? ice : pine, .77f);
        }
        for (int j = 0; j < 4; j++) {
            float u = j == 3 ? 18.5f : j == 2 ? 15.f : j == 1 ? 11 : 2.5f;
            Line p;
            for (int k = -10; k <= 10; k++)
                p.push_back(P(u + (.45f + wig()) * cosf(k * 2.f), k * radius * .1f));
            stroke(p, j == 2 ? gold : j == 3 ? pine : cream, j == 2 ? 1.83f : .83f);
        }
        stroke({P(4, radius), P(-3, radius + 3), P(-5, radius + 1), P(3, radius - 1)}, pine, .41f);
    }
};
inline void grip(Pad &s, float t, float pressure) {
    float shift = .155f * sinf(t * 5.6f) - pressure * .34f;
    s.skin({{30, 27},
            {44, 36},
            {61, 29},
            {81, 26},
            {100, 16},
            {94, -7},
            {70, -4},
            {47, -2},
            {34, -3},
            {21, 4},
            {14, 12}},
           -.35f);
    s.skin({{34, 6}, {38, 12}, {48, 12}, {51, 6}, {45, -4}, {41, -6}, {36, -5}}, .44f,
           tint(0xe98c65));
    s.skin({{21, 9}, {23, 16}, {33, 16}, {40, 8}, {36, -3}, {31, -4.5f}, {27, -3}, {24, 1}}, -.45f,
           tint(0xffb080));
    s.skin({{11, 8}, {17, 19}, {25, 21}, {30, 16}, {26, 4}, {21, -1}, {16, -1}, {13, 1}}, .63f,
           tint(0xffb98d));
    s.stroke({{19, 6}, {21, 8}, {20, 12}}, plum, .41f);
    // Short bitten stick, two loops of gilded wrapper, torn paper.
    Line rod = {{0, 0}, {1, 5}, {7, 12}, {26, 33}, {30, 35}, {34, 31}, {32, 27}, {11, 5}, {4, .4f}};
    s.fill(rod, tint(0x9d4921));
    s.hatch(rod, .82f, tint(0x6a331d));
    s.outline(rod, tint(0x602d25), .61f);
    s.stroke({{1, 4}, {3, 3}, {6, 2}}, plum, .61f);
    s.stroke({{6, 10}, {8, 9}, {7, 7}, {12, 5}}, gold, .54f);
    s.stroke({{10, 15}, {14, 10}, {15, 10}}, cream, .56f);
    s.stroke({{21, 24}, {24, 22}, {27, 19}}, gold, .79f);
    s.stroke({{5, 9}, {11, 16}, {26, 32}}, cream, .36f);
    // Finger arches around the stub and leads the action.
    s.skin({{4, 16},
            {7, 27},
            {16, 38 + shift},
            {25, 43 + shift},
            {41, 42},
            {47, 39},
            {56, 37},
            {63, 33},
            {78, 29},
            {83, 11},
            {60, 7},
            {40, 12},
            {31, 23},
            {23, 28},
            {16, 22},
            {13, 14 + shift},
            {8, 12 + shift}},
           -.64f);
    s.smallNail({8, 18 + shift}, {-.37f, -.88f}, 3.4f, 2.43f);
    s.fold({12, 26}, {-.39f, -.93f}, 2.8f);
    s.fold({24, 38}, {-.83f, -.46f}, 2.54f);
    s.stroke({{15, 31}, {18, 36}, {27, 40}, {35, 39}}, cream, 1.14f);
    s.stroke({{17, 21}, {24, 29}, {27, 27}, {35, 20}}, plum, .53f);
    s.stroke({{37, 31}, {43, 33}, {47, 31}}, coral, .6f);
    s.stroke({{44, 38}, {47, 37}, {49, 34}}, sepia, .47f);
    s.stroke({{46, 27}, {56, 30}, {70, 25}}, cream, .76f);
    // Thumb overlaps the barrel. The line stops in the web.
    s.skin({{10, 7},
            {10, 13},
            {16, 17 + shift},
            {26, 17},
            {41, 17},
            {50, 15},
            {65, 5},
            {68, -2},
            {52, -5},
            {39, -4},
            {22, 1},
            {14, 3}},
           .37f);
    s.smallNail({15, 11 + shift}, {-.95f, .28f}, 3.8f, 3.46f);
    s.fold({25, 10}, {-.99f, .11f}, 2.79f);
    s.stroke({{12, 5}, {17, 4}, {26, 1}, {38, -2}, {49, -3}}, plum, .6f);
    s.stroke({{23, 14}, {36, 15}, {46, 13}}, cream, .77f);
    s.stroke({{56, 24}, {53, 22}, {51, 20}}, coral, .4f);
    s.cuff({73, 13}, {.997f, -.076f}, 20.f);
}
inline void anchor(Pad &s, float t, float pressure) {
    // A continuous silhouette connects the backs of the fingers to the palm.
    float u = .37f * sinf(4 * t), push = pressure * .35f;
    s.skin(
        {{-73, -80},    {-68, -49},    {-67, -30},    {-65, -15},    {-64, 7},      {-63, 13},
         {-59, 15},     {-55, 13},     {-54, 8},      {-54, -12},    {-53, -15},    {-48, 0},
         {-43, 15 + u}, {-39, 20 + u}, {-34, 20 + u}, {-32, 16 + u}, {-35, 1},      {-39, -16},
         {-37, -16},    {-26, 6},      {-20, 17},     {-15, 19},     {-11, 15},     {-12, 9},
         {-23, -17},    {-21, -18},    {-9, -3},      {-4, 4},       {1, 5 + push}, {5, 3 + push},
         {6, -2},       {-5, -19},     {-16, -39},    {-15, -46},    {4, -43},      {12, -45},
         {15, -50},     {12, -55},     {2, -60},      {-21, -69},    {-48, -89}},
        .68f);
    s.stroke({{-62, -13}, {-60, 5}, {-60, 10}}, cream, 1.21f);
    s.stroke({{-43, -26}, {-37, -20}, {-35, -16}}, coral, .67f);
    s.stroke({{-31, -24}, {-28, -19}, {-25, -17}}, coral, .67f);
    s.stroke({{-66, -53}, {-52, -43}, {-44, -48}, {-38, -43}, {-26, -49}}, coral, 1.27f);
    s.smallNail({9, -51}, {.88f, .41f}, 3.8f, 3.1f);
    // Each finger takes a different direction. Blunt tips meet the paper.
    auto finger = [&](PT end, PT slope, float radius) {
        auto p = [&](float u, float v) { return end + slope * u + slope.perp() * v; };
        float a = radius * (1 + .02f * pressure);
        s.stroke({p(-1, -a * .71f), p(-22, -a * .73f), p(-31, -a * .81f)}, coral, 1.64f);
        s.smallNail(p(-1.15f, .1f), slope, a * .64f, a * .57f);
        s.fold(p(-12, .45f), slope, a * .5f);
        s.fold(p(-24, .4f), slope, a * .56f);
        s.stroke({p(2, a * .58f), p(-9, a * .66f), p(-19, a * .86f)}, cream, .79f);
        s.stroke({p(-7, -a * .76f), p(-24, -a * .89f), p(-31, -a)}, plum, .43f);
    };
    finger({-59, 10}, {-.04f, 1}, 4.9f);
    finger({-37, 15 + .37f * sinf(4 * t)}, {.265f, .964f}, 5.43f);
    finger({-17, 13}, {.415f, .91f}, 5.76f);
    finger({0, 0}, {.55f, .836f}, 5.58f);
    s.stroke({{-48, -47}, {-43, -42}, {-38, -41}}, coral, .55f);
    s.stroke({{-31, -54}, {-22, -52}, {-19, -47}}, sepia, .41f);
    s.cuff({-60, -63}, {-.57f, -.822f}, 21.f);
}
} // namespace smallhands
void gripAxes(float t, V tip, float pressure, V &shaft, V &wrist);
inline void drawnHands(Mesh &m, float t, V tip, V pin, float pressure) {
    if (t < 9.8f || t > 17.f)
        return;
    if (tip.x < 210) {
        // Attach the new depiction to three points shared with the rig
        // (contact, end of wax, centre of the cuff), not any of its surfaces.
        V shaft, wrist;
        gripAxes(t, tip, pressure, shaft, wrist);
        V b = shaft * 43.f, w = wrist - tip;
        V X = (w * 32.f - b * 13.f) / 1946.f, Y = (b * 73.f - w * 30.f) / 1946.f;
        // Ease the lower edge of the sleeve and the curled fingers above the page.
        X.z = std::max(X.z, .184f - smooth(2.f, 12.f, tip.z) * .057f);
        Y.z = (b.z - 30 * X.z) / 32.f;
        smallhands::Pad pencil{m, tip + V(0, 0, .38f), X, Y, unit(cross(X, Y))};
        smallhands::grip(pencil, t, pressure);
    }
    if (pin.y > -170) {
        float lift = smooth(13.08, 13.78, t);
        pin += V(-59, -45, 5) * smooth(14.55, 15.7, t);
        float arc = .035f * sinf(t * 1.5f) + .08f * (smooth(13.7, 15, t));
        V X(cosf(arc), sinf(arc), .251f * lift), Y(-sinf(arc), cosf(arc), -.198f + .77f * lift);
        smallhands::Pad still{m, pin + V(0, 0, 8.25f), X, Y, unit(cross(X, Y))};
        still.curl = lift;
        smallhands::anchor(still, t, pressure);
        if (t > 13.79f) {
            // An ochre mark remains on the finger after the touch.
            float q = smooth(13.79, 13.955, t);
            still.stroke({{2, 3}, {2 - 5 * q, 3 - 4 * q}, {2 + q, 3 - 4 * q}}, smallhands::gold,
                         1.7f * q);
            still.stroke({{2, 3}, {2 - q, 3 - 4 * q}}, smallhands::cream, .46f * q);
        }
    }
}
