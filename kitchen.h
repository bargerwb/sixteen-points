#pragma once
// The illustrated set. An album of drawings on separate planes. Each pencil
// stroke has a width, path, broken edge, color and place on the paper.
namespace album {
using Path = std::vector<V>;
struct Draw {
    Mesh &m;
    V o, u, v, n;
    unsigned seed;
    float layer = 0;
    Draw(Mesh &mm, V origin, V right, V up, int state)
        : m(mm), o(origin), u(right), v(up), n(unit(cross(u, v))), seed(state) {}
    float r() {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) * 5.96046448e-8f;
    }
    V P(V p) { return o + p.x * u + p.y * v + (layer + p.z) * n; }
    void fill(Path b, V c, int mat = 30) {
        if (b.size() < 3)
            return;
        // Scan into trapezoids so that concave shapes keep their dents.
        std::vector<float> ys;
        for (V p : b)
            ys.push_back(p.y);
        std::sort(ys.begin(), ys.end());
        b.push_back(b.front());
        for (int i = 1; i < int(ys.size()); i++) {
            float y = ys[i - 1], h = ys[i] - y;
            if (h < .0001)
                continue;
            std::vector<std::pair<float, float>> x;
            for (int j = 1; j < int(b.size()); j++) {
                V a = b[j - 1], d = b[j] - a;
                if ((a.y > y + h * .5) == (b[j].y > y + h * .5))
                    continue;
                float q = a.x + (y - a.y) * d.x / d.y;
                x.emplace_back(q, q + h * d.x / d.y);
            }
            std::sort(x.begin(), x.end(),
                      [](auto a, auto b) { return a.first + a.second < b.first + b.second; });
            for (int j = 1; j < int(x.size()); j += 2) {
                V a = P({x[j - 1].first, y, 0}), b = P({x[j].first, y, 0}),
                  d = P({x[j - 1].second, y + h, 0}), e = P({x[j].second, y + h, 0});
                m.tri(a, b, d, c, mat);
                m.tri(b, e, d, c, mat);
            }
        }
    }
    void line(Path a, V c, float width, float way = .38, int mat = 31) {
        float phase = r() * 6.28f;
        for (int i = 1; i < int(a.size()); i++) {
            V d = a[i] - a[i - 1];
            float l = len(d);
            if (l < .01)
                continue;
            V side = unit(V(-d.y, d.x, 0)), prev = a[i - 1];
            int count = 1 + int(l / std::max(.68f, width * .91f));
            for (int j = 1; j <= count; j++) {
                float f = float(j) / count;
                float drift = (.47f * sinf(phase + j * .8) + .5f * sinf(phase + j * .31) +
                               1.25f * (r() - .5f)) *
                              way;
                V p = a[i - 1] + d * f + side * (j == count ? 0 : drift);
                V b = side * (width * (.34 + .31 * r())), off = unit(d) * (.15f * width);
                V a0 = P(prev - off + b), a1 = P(prev - off - b), b0 = P(p + off + b),
                  b1 = P(p + off - b);
                V tone = c * (.93 + .12 * r());
                m.tri(a0, a1, b0, tone, mat);
                m.tri(a1, b0, b1, tone, mat);
                prev = p;
            }
        }
    }
    void shape(Path a, V paint, V edge, float w) {
        fill(a, paint);
        layer += .043;
        a.push_back(a.front());
        line(a, edge, w, w * .26);
        layer += .043;
    }
    Path oval(float x, float y, float a, float b, float irregular = .065, int steps = 20) {
        Path q;
        for (int i = 0; i < steps; i++) {
            float angle = i * 6.2831853 / steps, wig = 1 + irregular * (r() - .5);
            q.emplace_back(x + a * cosf(angle) * wig, y + b * sinf(angle) * wig, 0);
        }
        return q;
    }
    void loop(float x, float y, float a, float b, V c, float w) {
        auto p = oval(x, y, a, b, .17);
        p.push_back(p.front());
        line(p, c, w, .21);
    }
};
V ink = rgb(0x603648), bark = rgb(0x844126), violet = rgb(0x745b8e), ochre = rgb(0xf7ae22),
  gold = rgb(0xfcc141), rust = rgb(0xc54520), milk = rgb(0xffefd0), teal = rgb(0x236f78),
  pine = rgb(0x39684f), denim = rgb(0x42557e), slate = rgb(0x808fb7);
V p(float x, float y) { return {x, y, 0}; }
void leaf(Draw &d, V a, V dir, float size, V c) {
    V u = unit(dir) * size, v = V(-u.y, u.x, 0);
    Path shape{a,           a + u * .31 + v * .24, a + u * .58 + v * .29,
               a + u * 1.1, a + u * .58 - v * .23, a + u * .39 - v * .24};
    float grown = smooth(4.f, 10.f, size);
    d.shape(shape, c, mix(ink, rgb(0x48253f), grown), .48 + size * .042 + .61 * grown);
    d.fill({a, a + u * .31 + v * .24, a + u * .58 + v * .29, a + u * 1.1}, mix(c, milk, .32));
    d.layer += .075;
    d.line({a - v * .025, a + u * .87}, rust, .52, .1);
    if (grown > .01f)
        d.line({a + u * .14 + v * .063, a + u * .52 + v * .168, a + u * .92 + v * .035}, milk,
               .92 * grown, .09);
    for (float s : {-1.f, 1.f})
        d.line({a + u * .34, a + u * .57 + v * (s * .18)}, rust, .38, .05);
}
// Uneven bands of rubbed-in color. Their lower edges are traced twice,
// first with the side of the stick and again with its chipped point.
V plum = rgb(0x402350), night = rgb(0x2f3064), iris = rgb(0x6564ae), apricot = rgb(0xff9a57),
  geranium = rgb(0xd94638), skyBlue = rgb(0x91a7ef);
void evening(Draw &sky) {
    auto pigment = [](V a) {
        float x = a.x, y = a.y;
        float dist = fabsf(x + 135);
        float top = y + .00205 * dist * dist + 3 * sinf(.021 * x);
        V d = mix(rgb(0xffd791), rgb(0xfff1bd), bell((x + 144) / 92) * bell((y - 71) / 60));
        d = mix(d, rgb(0xff9767), smooth(76, 126, top));
        d = mix(d, rgb(0xdd6884), smooth(117, 150, top));
        d = mix(d, rgb(0x8778c0), smooth(136, 160, top));
        return mix(d, night, smooth(157, 218, top));
    };
    auto tile = [&](V a, V b, V c) {
        sky.m.face(sky.P(a), sky.P(b), sky.P(c), sky.n, sky.n, sky.n, pigment(a), pigment(b),
                   pigment(c), 30);
    };
    for (int y = -240; y < 500; y += 12)
        for (int x = -548; x < 520; x += 16) {
            V a = p(x, y), b = a + p(16, 0), c = b + p(0, 12), d = a + p(0, 12);
            tile(a, b, c);
            tile(a, c, d);
        }
    for (int row = 0; row < 8; row++) {
        sky.layer += .075;
        for (int i = 0; i < 21; i++) {
            float x = -383 + sky.r() * 623, h = 104 + row * 9 + sky.r() * 14;
            float w = 19 + sky.r() * 46;
            auto up = [&](float x) {
                return p(x, h - .0019f * (x + 125) * (x + 125) + 3 * sinf(x * .044 + row));
            };
            V a = up(x), b = up(x + w * .55), c = up(x + w);
            V color = mix(pigment(b),
                          row < 4 ? (i % 3 ? apricot : milk) : (i % 3 ? iris : rgb(0xff9575)), .6);
            sky.line({a, b, c, b + p(4, 3), a + p(4, 4)}, color, 2 + sky.r() * 5, 1.7, 32);
        }
    }
    // A long running stitch in the evening sky.
    sky.layer += .12;
    for (int i = 0; i < 41; i++) {
        float x = sky.r() * 516 - 320;
        float y = 112 - .0019f * (x + 123) * (x + 123) + sky.r() * 26;
        sky.line({p(x - 12, y - 1), p(x + 2, y), p(x + 6, y + sky.r() * 2)}, i % 2 ? gold : milk,
                 1.6, .7, 32);
    }
}
void valley(Draw &hill) {
    // The open saddle drops below the muzzle as the head turns.
    V rows[] = {rgb(0xf48b73), rgb(0xaf85be), rgb(0x676cb6), rgb(0x364387)};
    for (int k = 0; k < 4; k++) {
        size_t first = hill.m.v.size();
        auto ridge = [&](float x) {
            return 40 - 11 * k + 11 * sinf(x * .021 + 1.98 * k + .44) +
                   4 * sinf(x * .043 + .52 * k) - 16 * bell((x + 215) / 39) -
                   21 * bell((x + 138) / 55) - 12 * bell((x + 36) / 40) + 11 * bell((x - 24) / 53) +
                   6 * bell((x + 268) / 46);
        };
        Path crest;
        for (int x = -378; x <= 273; x += 7)
            crest.push_back(p(x, ridge(x) + 3 * hill.r()));
        for (size_t j = 1; j < crest.size(); j++) {
            V a = hill.P(crest[j - 1]), b = hill.P(crest[j]), c = hill.P(p(crest[j].x, -100)),
              d = hill.P(p(crest[j - 1].x, -100));
            hill.m.tri(a, b, c, rows[k], 30);
            hill.m.tri(a, c, d, rows[k], 30);
        }
        hill.layer += .08;
        hill.line(crest, mix(rows[k], plum, .29), 2.3, .96);
        hill.layer += .09;
        for (int i = 1; i < int(crest.size()) - 1; i++) {
            V a = crest[i] + p(-1, -2 - hill.r() * 5);
            V color = mix(rows[k], i % 3 ? night : milk, i % 3 ? .3 : .43);
            if (i % 8 < 5)
                hill.line({a + p(-6, -6), a, a + p(-1, -5), a + p(4, 0)}, color, 2.7, .91, 32);
            else
                hill.line({a + p(-6, -2), a, a + p(9, 2)}, color, 1.65, .73, 32);
            if (k == 2 && i % 12 < 9) {
                float ht = 5 + hill.r() * 12;
                V u = a + p(0, ht);
                hill.line({a + p(0, -4), u}, night, 1.62, .44);
                hill.line({u, a + p(-3, ht * .55), a + p(2, ht * .62), a + p(-4, 1), a + p(4, 1)},
                          i % 3 ? night : iris, 3, .41);
            }
            if (k == 3 && i % 5 < 2)
                hill.line({a, a + p(.6, 2)}, gold, 2.1, .31);
        }
        // November haze lifts the saddle in the middle, so the camera can
        // look down through the tines when the animal stoops to the finger.
        for (size_t i = first; i < hill.m.v.size(); i++) {
            Vertex &v = hill.m.v[i];
            float mist = bell((v.p.x + 48) / 52) * (.85f - .079f * k);
            v.c = mix(v.c, mix(rgb(0xffca8e), rgb(0xc8b7ea), .33 * k), mist);
        }
        hill.layer += .13;
    }
}
void hearth(Mesh &m, float t) {
    Draw d(m, {31, 242, 19}, {1, 0, 0}, {0, 0, 1}, 941);
    // Chimney smoke curls left past a sleeping attic.
    Path smoke;
    for (int i = 0; i < 35; i++)
        smoke.push_back(p(7 - .49 * i + sin(i * .4 - t * 1.28) * 3, 31 + i * .82));
    d.line(smoke, milk, 4.3, .91, 32);
    d.layer += .12;
    d.line(smoke, rgb(0xe99489), 1.55, .43, 32);
    // Keep the house registered as the distance between smoke samples changes.
    d.seed = 42316;
    d.shape({p(5, 13), p(4, 29), p(10, 28), p(10, 14)}, rust, plum, 1.37);
    d.shape({p(-19, -11), p(-19, 10), p(-8, 21), p(16, 9), p(16, -10)}, rgb(0xb64445), plum, 1.94);
    for (int i = -15; i < 13; i += 4)
        d.line({p(i, -9), p(i - 1, 8)}, geranium, 2.1, .8);
    d.shape({p(-22, 9), p(-9, 24), p(7, 23), p(20, 10), p(3, 9), p(-9, 21), p(-20, 7)}, night, plum,
            1.83);
    d.line({p(-24, 8), p(-10, 24), p(7, 24)}, apricot, 2.64, .68);
    d.line({p(-6, 21), p(4, 11), p(1, 19), p(9, 11), p(7, 18), p(15, 11)}, iris, 2.3, .7);
    d.shape({p(-9, -10), p(-10, 3), p(-4, 2), p(-3, -10)}, night, plum, 1.1);
    d.line({p(-6, -4), p(-5, -4)}, gold, 1.7);
    for (V a : {p(-16, 1), p(-1, 1), p(8, 1), p(-11, 10)}) {
        d.shape({a, a + p(0, 6), a + p(5, 6), a + p(5, -.28)}, rgb(0xffe771), plum, 1.2);
        d.line({a + p(1, 1), a + p(2, 5), a + p(4, 1)}, milk, 1.6, .44);
        d.layer += .06;
        d.line({a + p(2.6, 7), a + p(2.4, -1)}, rust, .68, .17);
        d.line({a + p(-1, 3), a + p(6, 3)}, rust, .67, .21);
    }
    d.line({p(-22, -11), p(-8, -10), p(18, -10)}, night, 3.5);
    d.line({p(-7, -11), p(-15, -14), p(-12, -17), p(-26, -20)}, gold, 2.6, .75);
}
void orchard(Draw &tree, float t, int side) {
    // The branch that carries the last leaves repeats the fork on the sheet.
    Path trunk{p(-19, -10), p(-10, 12), p(-11, 42), p(-27, 64), p(-33, 81), p(-21, 69),
               p(-5, 58),   p(5, 45),   p(2, 18),   p(6, 2),    p(18, -9)};
    tree.shape(trunk, plum, night, 4.35);
    tree.line({p(-16, -5), p(-6, 15), p(-9, 38), p(-11, 17), p(-10, 46), p(-22, 62)}, rust, 3.6,
              1.);
    tree.line({p(-2, 1), p(-5, 29), p(-2, 16), p(1, 38), p(-8, 49)}, iris, 2.44, .71);
    tree.loop(-5, 30, 2.8, 5.1, geranium, 1.63);
    tree.line({p(-13, 5), p(-10, 25), p(-12, 43), p(-23, 63)}, apricot, 1.7, .58);
    tree.line({p(-3, 46), p(14, 63), p(23, 70), p(25, 92), p(32, 106)}, night, 6.4, 1.);
    tree.line({p(-3, 46), p(14, 63), p(23, 70), p(25, 91)}, plum, 3.4, 1.);
    for (Path a :
         {Path{p(21, 71), p(46, 78), p(60, 94)}, Path{p(-21, 64), p(-45, 69), p(-57, 64)},
          Path{p(-29, 74), p(-37, 88), p(-46, 97), p(-47, 122)},
          Path{p(-37, 88), p(-63, 92), p(-74, 117)}, Path{p(24, 87), p(14, 102), p(9, 119)},
          Path{p(-8, 46), p(-26, 50), p(-39, 59)}}) {
        tree.line(a, plum, 3.6, .7);
        tree.layer += .06;
        V start = a.back();
        for (int i = 0; i < 5; i++) {
            V end = start + p(tree.r() * 33 - 16, 4 + tree.r() * 16);
            tree.line({start, end + p(-2, -6), end}, plum, 1.63, .53);
            for (int j = 0; j < 5; j++) {
                V l = end + p(tree.r() * 20 - 9, tree.r() * 18 - 9);
                if (side < 0 && l.x < -59 && l.y < 92)
                    continue;
                V c = j == 0   ? gold
                      : j == 1 ? rgb(0xdd4c29)
                      : j == 2 ? rust
                      : j == 3 ? rgb(0xee6f24)
                               : rgb(0xb12c42);
                if (i == 0)
                    tree.loop(l.x, l.y, 4.8, 3.3, c, 2.3);
                else
                    tree.line({l, l + p(3, 5), l + p(3, -2), l + p(7, 4)}, c, 3.8, .73);
            }
        }
    }
    tree.layer += .14;
    for (int i = 0; i < 8; i++) {
        float s = fmodf(19 * i + t * (2.4 + .23 * i), 73);
        V a = p(-10 + sin(i * 3.f + s * .1) * 37, 99 - s);
        leaf(tree, a, p(sin(t + i), -.67), 3.5, gold);
    }
}
void outside(Mesh &m, float t) {
    Draw sky(m, {0, 292, 0}, {1, 0, 0}, {0, 0, 1}, 432);
    evening(sky);
    Draw hill(m, {0, 262, 0}, {1, 0, 0}, {0, 0, 1}, 8472);
    valley(hill);
    hearth(m, t);
    Draw sun(m, {-215, 247, 61}, {1, 0, 0}, {0, 0, 1}, 303);
    sun.fill(sun.oval(0, 0, 14, 13, .22), gold);
    sun.layer = .16;
    for (int j = 0; j < 10; j++) {
        float y = j * 2.35 - 10.4, x = sqrtf(196 - y * y);
        sun.line({p(-x, y + 1), p(x + .9, y)}, j % 2 ? ochre : rgb(0xffdf48), 2.7, .9);
    }
    sun.layer = .24;
    sun.loop(0, 0, 14, 13, rgb(0xe86c12), 1.85);
    sun.loop(.4f, 1, 13, 12, ochre, 1.39);
    for (int i = 0; i < 15; i++) {
        float f = i * .419;
        V dir = p(cosf(f), sinf(f));
        sun.line({dir * 16, dir * (20 + sun.r() * 8)}, rgb(0xf3901a), 2.21, .44);
    }
    for (int side : {1, -1}) {
        Draw tree(m, {side == 1 ? 82.f : -303.f, 219, 0}, {float(side), 0, 0}, {0, 0, 1},
                  8312 + side);
        if (side < 0)
            tree.n = -tree.n;
        orchard(tree, t, side);
    }
    Draw glass(m, {0, 169, 0}, {1, 0, 0}, {0, 0, 1}, 541);
    // The rain in the side panes leaves a pale thread and a little loop.
    // Keep these out of both the house and the central stretch of sky.
    for (V drop :
         {p(-244, 33), p(-231, 83), p(-221, 69), p(-269, 45), p(-288, 87), p(48, 19), p(55, 65),
          p(74, 47), p(101, 43), p(107, 74), p(125, 29), p(163, 62), p(168, 79), p(207, 38)}) {
        float h = 6 + glass.r() * 9;
        glass.line({drop + p(-2, h), drop + p(-.6, 5), drop}, skyBlue, 1.42, .21);
        glass.loop(drop.x, drop.y, 1.27, 2.35, skyBlue, 1.1);
        glass.line({drop + p(-.68, .74), drop + p(-.93, -.53)}, milk, .67, .04);
    }
    glass.layer = .34;
    for (float x : {-265.f, 138.f}) {
        glass.shape({p(x, -9), p(x + 3, 247), p(x + 13, 247), p(x + 15, -9)}, rgb(0x385996), night,
                    3.5);
        glass.line({p(x + 3, 1), p(x + 4, 140)}, iris, 3.1, .9);
        glass.line({p(x + 10, 0), p(x + 9, 64), p(x + 11, 145)}, skyBlue, 2.2, 1.1);
        glass.line({p(x + 14, 5), p(x + 13, 136)}, apricot, 1.8, .84);
    }
    glass.layer += .17;
    glass.shape({p(-500, -80), p(-500, 8), p(4, 6), p(500, 11), p(500, -80)}, rgb(0x4d5899), night,
                3.2);
    glass.line({p(-414, 4), p(-172, 3), p(-53, 4), p(103, 2), p(332, 5)}, skyBlue, 2, 1.2);
    glass.line({p(-414, 9), p(-172, 9), p(-53, 7), p(103, 8), p(332, 8)}, apricot, 2.1, .77);
    for (int i = 0; i < 97; i++) {
        V a = p(-336 + 6 * i, -6 + glass.r() * 3);
        glass.line({a, a + p(4, 5), a + p(3, -2), a + p(9, 5)}, iris, 2.8, .69, 32);
    }
}
void table(Mesh &m, float t) {
    Draw board(m, {0, 0, -.53}, {1, 0, 0}, {0, 1, 0}, 165);
    board.fill({p(-600, -690), p(600, -690), p(600, 132), p(-600, 132)}, rgb(0xffba69), 33);
    // Three planks. Fold the direction of the scribble around every maple eye.
    for (int j = -3; j <= 2; j++) {
        float y = 49 * j + 3;
        board.layer = .03;
        auto bend = [&](float x, float h) {
            float w = 13 * sin(x * .022 + j) * bell((h - 25) / 16);
            return p(x, y + h + 1.2 * sinf(x * .06f + j) + w * .34f);
        };
        Path seam;
        for (int i = 0; i < 35; i++)
            seam.push_back(bend(-346 + 16 * i, board.r() * 1.4));
        board.line(seam, rust, 2.2, .96, 33);
        board.layer += .029;
        for (int i = 0; i < 91; i++) {
            float x = board.r() * 449 - 335, h = board.r() * 42 + 4, w = 17 + board.r() * 60;
            V a = bend(x, h), b = bend(x + w * .46, h + board.r() * 4), c = bend(x + w, h);
            V dye = i % 4 == 0   ? milk
                    : i % 4 == 1 ? rgb(0xffe56a)
                    : i % 4 == 2 ? apricot
                                 : rgb(0xe58646);
            board.line({a, b, c, b + p(5, 4), a + p(3, 3)}, dye, 3.4 + board.r() * 5, 1.62,
                       i % 5 ? 34 : 33);
        }
        board.layer += .05;
        for (int i = 0; i < 26; i++) {
            float x = board.r() * 492 - 317, h = board.r() * 48 + 2;
            board.line({bend(x, h), bend(x + 28, h - board.r() * 5), bend(x + 61, h + 2)},
                       i % 2 ? rust : milk, 1.62, .92, 34);
        }
    }
    board.layer = .16;
    for (V root : {p(-181, -64), p(-32, -75), p(-146, 82), p(-75, 31), p(74, 45), p(-261, 47)}) {
        for (int i = 0; i < 3; i++)
            board.loop(root.x + i, root.y, 6 + i * 6, 2.4 + i * 2.1, i % 2 ? rust : bark, 1.3);
        for (int i : {-1, 1})
            board.line({root + p(-56, 5 * i), root + p(-24, 4 * i), root + p(-2, 10 * i),
                        root + p(21, 6 * i), root + p(38, 5 * i)},
                       rust, 2.2, .95, 34);
    }
    // The cold side of the window crosses the near edge of the maple.
    board.layer = .21;
    auto shaft = [&](float x, float w, V dye) {
        Path a;
        for (int i = 0; i <= 50; i++)
            a.push_back(p(x - 23 + i * 2.74 + board.r() * 8, 134 - 5.8 * i));
        for (int i = 50; i >= 0; i--)
            a.push_back(p(x + w + i * 2.08 + board.r() * 5, 134 - 5.8 * i));
        board.fill(a, dye, 33);
        board.layer += .04;
        for (int i = 0; i < 132; i++) {
            float y = board.r() * 261 - 132;
            V q = p(x + (128 - y) * .41 - 13 + board.r() * 9, y);
            board.line({q, q + p(19, 2), q + p(w + 7, -1), q + p(w - 6, 5)}, i % 3 ? iris : apricot,
                       3.65, 1., 34);
        }
    };
    shaft(-312, 31, rgb(0x966396));
    shaft(-245, 16, rgb(0xeb8661));
    shaft(-44, 19, rgb(0xc68392));
    auto shade = [&](float x, float y, float w, float h) {
        board.layer += .025;
        board.fill(board.oval(x, y, w, h, .27), iris, 33);
        board.layer += .02;
        for (int i = 0; i < 9; i++) {
            float l = sqrtf(1 - powf((i - 4) * .21f, 2)) * w;
            board.line({p(x - l, y + h * (i - 4) * .21f), p(x + l, y + h * (i - 4) * .21f + 1)},
                       i % 3 ? night : skyBlue, h * .48, .68, 34);
        }
    };
    shade(-203, 68, 21, 8);
    shade(-150, -39, 22, 6);
    shade(-201, 12, 32, 10);
    shade(-200, 30, 34, 8);
    shade(16, 91, 44, 12);
    // The child traced the edge of the page and missed the corner.
    Draw paper(m, {0, 0, .18}, {1, 0, 0}, {0, 1, 0}, 771);
    Path sheet{p(-54, -68), p(-52, 14),  p(-55, 80),  p(72, 79),
               p(120, 81),  p(119, -26), p(121, -69), p(32, -68)};
    paper.fill(sheet, rgb(0xfff4d9), 33);
    paper.layer = .072;
    sheet.push_back(p(-54, -68));
    paper.line(sheet, denim, 1.02, .4);
    paper.line({p(-56, 77), p(-55, 58), p(-56, -48), p(-54, -71), p(42, -69)}, violet, .71, .63);
    // The green crayon has escaped the edge of the scrap.
    for (int i = 0; i < 14; i++) {
        V a = p(-61 + paper.r() * 10, -40 + paper.r() * 6);
        paper.line({a, a + p(7, 2), a + p(15, 2)}, i % 3 ? pine : rgb(0x86a645), .86, .61);
    }
    // Acorn cap with hand-counted scales
    Draw oak(m, {-209, 71, .48}, {.96, -.23, 0}, {.16, .62, .79}, 911);
    oak.shape({p(-9, 14), p(-9, 6), p(-4, 1), p(1, 0), p(8, 4), p(9, 14)}, rgb(0xdc742c), plum,
              1.81);
    oak.line({p(-6, 11), p(-5, 6), p(-2, 9), p(-2, 3)}, gold, 2.48);
    oak.line({p(6, 11), p(5, 5), p(1, 2), p(4, 9)}, rust, 2.44);
    oak.layer += .07;
    oak.line({p(-7, 10), p(-6, 6)}, milk, 1.12);
    oak.shape({p(-11, 12), p(-8, 17), p(-2, 19), p(5, 18), p(10, 14), p(10, 11)}, ink, plum, 1.6);
    oak.line({p(-1, 18), p(-3, 22), p(-6, 22)}, plum, 1.95);
    for (int i = -3; i <= 3; i++)
        oak.line({p(i * 2 - 1, 15), p(i * 2, 13), p(i * 2 + 2, 16)}, ochre, .86, .23);
    for (int i = -2; i <= 2; i++)
        oak.line({p(i * 2 - 1, 17), p(i * 2, 15), p(i * 2 + 2, 17)}, apricot, .79, .23);
    oak.line({p(-11, 11), p(-3, 10), p(9, 12)}, plum, 1.7);
    // The two crayons and the mitten are independent flat illustrations.
    for (int j = 0; j < 2; j++) {
        Draw stick(m, {-181.f, 12.f + 15 * j, .47}, {-1, .14f + .18f * j, 0}, {0, .76, .65},
                   44 + j);
        stick.n = -stick.n;
        V dye = j ? ochre : rgb(0x146458);
        stick.shape({p(0, 4), p(8, 0), p(56, 0), p(57, 7), p(8, 8)}, dye, ink, 1.33);
        stick.shape({p(10, 0), p(10, 8), p(49, 8), p(48, 0)}, mix(dye, milk, .36), plum, 1.11);
        for (float x : {13.f, 16.f, 43.f, 46.f})
            stick.line({p(x, 1), p(x + 1, 8)}, ink, 1.28);
        stick.line({p(18, 3), p(23, 6), p(27, 3), p(31, 6), p(36, 3), p(40, 6)}, j ? rust : teal,
                   1.4);
        stick.line({p(4, 5), p(21, 7), p(30, 6)}, milk, .98, .41);
        stick.line({p(7, 1), p(23, 1), p(54, .4)}, j ? rust : night, 1.62, .41);
    }
    Draw knit(m, {0, 88, .61}, {1, 0, 0}, {0, .91, .41}, 5821);
    knit.shape({p(-25, 18), p(-21, 27), p(-16, 31), p(32, 33), p(48, 31), p(49, 1), p(25, 3),
                p(7, -6), p(-2, -5), p(-4, 0), p(2, 6), p(-15, 5), p(-22, 9)},
               rgb(0x14787d), night, 2.3);
    for (int j = -17; j < 43; j += 4)
        knit.line({p(j, 9), p(j + 1, 25), p(j + 3, 10), p(j + 4, 28)}, teal, 2.6, .8);
    knit.line({p(-23, 15), p(-17, 8), p(1, 7), p(0, -3), p(7, -4), p(18, 2)}, denim, 3.1, .85);
    knit.layer += .07;
    for (int j : {28, 34})
        knit.line({p(j, 3), p(j + 1, 31)}, ochre, 3.5);
    knit.line({p(30, 3), p(32, 32)}, milk, 2.25);
    for (int j = 0; j < 5; j++) {
        V a = p(37 + j * 2, 4);
        knit.line({a, a + p(2, 24)}, j % 2 ? night : skyBlue, 1.25, .64);
    }
    for (int j = 0; j < 5; j++) {
        V a = p(-18 + 8 * j, 15);
        knit.line({a, a + p(4, 7), a + p(8, 0), a + p(4, -6), a}, milk, 1.71, .4);
        knit.line({a + p(4, 1), a + p(4, 2)}, gold, 2.3);
        knit.line({a + p(2, 12), a + p(6, 12)}, gold, 1.6);
    }
    knit.line({p(-18, 30), p(-7, 30), p(4, 32), p(21, 31)}, skyBlue, 1.45);
    knit.line({p(46, 22), p(54, 23), p(54, 28), p(48, 30), p(45, 25)}, teal, 1.96);
    // The forked twig. The last three strokes open into ochre leaves.
    Draw sprig(m, {-154, -36, .28}, {1, .25, 0}, {0, .24, 1}, 322);
    float give = bell((t - 18.5) / .16);
    sprig.line({p(-16, 1), p(-7, 1), p(1, 3), p(15 - give, 9 - .45 * give)}, ink, 3.36, .23);
    sprig.seed = 391;
    sprig.line({p(0, 3), p(1, 9), p(-3, 15)}, ink, 2.5, .23);
    sprig.line({p(1, 9), p(8, 13)}, ink, 2.16, .17);
    sprig.layer += .12;
    sprig.line({p(-16, 1.3), p(-3, 2.5), p(15 - give, 9.55 - .45 * give)}, bark, 1.2, .12);
    float catchlight = smooth(17.84, 18.46, t);
    if (catchlight > .001) {
        sprig.layer += .105;
        sprig.line({p(-15, 2.5), p(-7, 2.4), p(1, 4.2), p(14 - give, 10.5 - .45 * give)},
                   mix(bark, apricot, catchlight), 1.05 * catchlight, .12);
        sprig.line({p(-.9, 3.8), p(.2, 8.9), p(-3.77, 15.12)}, mix(bark, ochre, catchlight),
                   .8 * catchlight, .14);
        sprig.line({p(1, 10), p(8, 13.8)}, mix(bark, apricot, catchlight), .9 * catchlight, .12);
    }
    sprig.seed = 832;
    sprig.line({p(1, 3), p(2, 9), p(7.3, 13)}, rust, .78, .1);
    for (int i = 0; i < 3; i++) {
        float b = smooth(18.55 + i * .21, 19.54 + i * .32, t);
        if (b < .05)
            continue;
        sprig.seed = 548 + i;
        V a = i == 1 ? p(8, 13) : p(-3, 15);
        V u = p(i == 0 ? -1.4 : i == 1 ? .91 : .026, .9 + sin(2.4 * t + i) * .12);
        // The child's breath takes one of the three leaves. A folded paper
        // shape rotates around its stem as it passes the stag's cheek.
        if (i == 0) {
            float q = smooth(21.03, 23.55, t), h = q * 6.283185f;
            float roll = sin(h * 1.55f) * .78f - .53f * sin(h * 2.74f) + h * .46f;
            float x = -12 * sinf(h * 1.25f) - 4 * sin(h * 2.6f) - 30 * q * q * q;
            float z = 74 * q + 9 * sin(h) + 41 * q * q * q;
            float a1 = cosf(roll), b1 = sinf(roll);
            V base = sprig.P(a) + V(x, -116 * q * q - 11 * q, z);
            float fold = .82 + .18 * cos(3.6 * h);
            Draw wind(m, base, {a1, .25f * cos(h) + .8f * sin(h * 3.6f), b1},
                      {-b1 * fold, .24f * cos(h * 2), a1 * fold}, 2141);
            leaf(wind, p(0, 0), u, b * 14.3f, rgb(0xffbc0a));
        } else
            leaf(sprig, a, u, b * (i == 1 ? 13.45 : 12.8), i == 1 ? rgb(0xffad00) : rgb(0xffdf2e));
    }
}
} // namespace album
