// A wet maple outside, a dry piece of it inside.
void props(Mesh &m, float t) {
    std::mt19937 gen(13921);
    auto u = [&]() { return float(gen() % 65536) / 65536; };
    auto wall = [&](float y, float x, float z, float w, float h, V c, int mat) {
        V a(x, y, z), b(x + w, y, z), v(0, 0, h);
        m.tri(a, b, b + v, c, mat);
        m.tri(a, b + v, a + v, c, mat);
    };
    wall(288, -600, -220, 1200, 650, V(1), 16);
    wall(175, -600, -55, 1200, 60, rgb(0x48606a), 18);
    wall(170, -600, 3, 1200, 4, rgb(0xd3a86e), 18);
    wall(169, -600, 6, 1200, 1, rgb(0xffe6b4), 18);
    wall(168, -600, -30, 1200, 30, rgb(0x2f2531), 18);
    for (float x : {-272.f, 101.f}) {
        wall(171, x, -6, 10, 220, rgb(0x39545f), 18);
        wall(170, x + 8, -6, 3, 220, rgb(0xb49068), 18);
    }
    // Hills and scattered bare orchard behind the pane
    for (int i = 0; i < 190; i++) {
        float x = i * 4 - 400;
        float y = 268 - 14 * u();
        float z = 5 + sinf(.04 * x) * 4 + u() * 7;
        V c = mix(rgb(0xbec3c2), rgb(0x7798a2), .3 + .7 * u());
        m.ball(V(x, y, z - 26), V(11 + u() * 9, 7, 30), c, 17, 9, 6);
        if (u() < .37)
            m.tube(V(x, y, -11), V(x + 2, y, z + 7 * u()), 4.5, .14, c, 17, 6);
    }
    auto tree = [&](V a, V b, float r, float q) {
        V col = rgb(0x4c4653);
        V pr = a;
        for (int i = 1; i <= 7; i++) {
            float f = i / 7.f;
            V p = mix(a, b, f) + V((u() - .5) * 2, 0, u() - .5) * sinf(f * M_PI);
            m.tube(pr, p, r + (q - r) * (f - .143) + .13, r + (q - r) * f + .13,
                   col * (.83 + .3 * u()), 17, 8);
            pr = p;
        }
    };
    V root(51, 234, -20), trunk(37, 234, 44), fork(11, 234, 65), end(-13, 234, 93);
    tree(root, trunk, 16, 10);
    tree(trunk, fork, 10, 6);
    tree(fork, end, 6, 3);
    tree(end, {-44, 234, 114}, 3, .71);
    tree(end, {-25, 234, 135}, 3, 1.1);
    tree(trunk, {38, 234, 83}, 8, 5);
    tree({38, 234, 83}, {29, 234, 137}, 5, .9);
    tree({38, 234, 83}, {104, 234, 104}, 4, 1);
    tree(fork, {-31, 234, 68}, 4, .4);
    tree({-289, 234, -18}, {-280, 234, 52}, 9, 6);
    tree({-280, 234, 52}, {-219, 234, 96}, 6, 2);
    tree({-219, 234, 96}, {-216, 234, 158}, 2, .2);
    tree({-219, 234, 96}, {-180, 234, 121}, 2, .31);
    for (V a : {end, V(-31, 234, 68), V(-44, 234, 114), V(38, 234, 83), V(76, 234, 95),
                V(-219, 234, 96), V(-267, 234, 61), V(3, 234, 56)}) {
        for (int j = 0; j < 5; j++) {
            V b = a + V(40 * (u() - .5), u() * 2, 9 + u() * 20);
            tree(a, b, 1.2, .14);
            for (int i = 0; i < 13; i++) {
                V p = b + V(35 * (u() - .5), u() * 3, 25 * (u() - .5));
                V c = mix(rgb(0xd85b25), rgb(0xffbf39), u());
                m.ball(p, V(1 + 3 * u(), .33, 1 + 1.9 * u()), c, 17, 6, 4);
            }
        }
    }
    // A handful of slanted beads and the longer tracks they leave
    for (int i = 0; i < 390; i++) {
        float x = -370 + u() * 610, z = 3 + u() * 186, r = .22 + 1.1 * u() * u();
        float time = std::max(0.f, t - 10.f);
        z -= std::min(time, 3.5f) * r * 2.6f;
        V p(x + .035 * z, 166, z);
        if (x > -192 && x < -54 && z > -7)
            continue;
        V c = rgb(0x96b4bc);
        m.ball(p, V(r, r * .45, r * 1.42), c, 19, 8, 6);
        m.ball(p + V(-r * .3, -r * .48, r * .72), V(.36, .15, .37) * r, V(1), 19, 6, 4);
        if (r > .87)
            m.tube(p, p + V(1, 0, 17 + 6 * u()), .34, .14, rgb(0xe9dbbf), 19, 5);
    }
    // The found twig, with snapped ends and a curled bud
    V a(-169, -42, 1.9), b(-139, -31, 9), c(-154, -36, 3.5);
    b += V(-1.15, .42, -.45) * bell((t - 18.51) / .17);
    auto wood = [&](V a, V b, float r, float q) {
        V f = unit(b - a), g = unit(cross(f, V(0, 0, 1))), h = cross(f, g);
        m.tube(a, b, r, q, rgb(0x704129), 20);
        for (int i = 0; i < 75; i++) {
            float t = u(), j = u() * 6.28;
            V n = cosf(j) * g + sinf(j) * h;
            V p = mix(a, b, t) + n * (r + t * (q - r));
            m.tube(p, p + f * (.43 + u() * .79), .11, .06, mix(rgb(0x43282a), rgb(0xd3a671), u()),
                   20, 4);
        }
        m.ball(b, V(q), rgb(0x71432d), 20, 9, 6);
    };
    wood(a, c, 1.9, 1.5);
    wood(c, b, 1.52, .85);
    wood(c, {-153, -23, 10}, 1.45, .72);
    wood({-153, -23, 10}, {-156, -19, 14}, .72, .4);
    wood({-153, -23, 10}, {-145, -21, 13}, .65, .34);
    // A second, much smaller miracle. The found maple answers his touch.
    for (int j = 0; j < 3; j++) {
        float bud = smooth(18.63 + .23 * j, 19.85 + .39 * j, t);
        if (bud < .005)
            continue;
        V start = j == 0 ? V(-156, -19, 14) : j == 1 ? V(-145, -21, 13) : V(-156, -19, 14);
        V dir = unit(V(j == 1 ? .63f : j == 2 ? -.05f : -1.65f, 0, 1.27f - .36f * j));
        V ortho(-dir.z, 0, dir.x);
        V tip = start + dir * (bud * (j == 1 ? 10 : 8));
        for (int k = 0; k < 13; k++) {
            float t0 = k / 13.f, t1 = (k + 1) / 13.f;
            V a = mix(start, tip, t0), b = mix(start, tip, t1);
            V d = ortho * (bud * 2.65 * sinf(M_PI * t0)),
              e = ortho * (bud * 2.65 * sinf(M_PI * t1));
            for (int side : {-1, 1}) {
                V o = a + d * side, p = b + e * side;
                V hue = rgb(side == 1 ? 0xffc329 : 0xf29012);
                m.tri(a, o, p, hue, 21);
                m.tri(a, p, b, hue, 21);
            }
            m.tube(a, b, .12f * bud, .12f * bud, rgb(0x8f4c1a), 20, 4);
        }
    }
    m.ball(b + V(.62, 0, .25), V(.5, .72, .65), rgb(0xe8a255), 20);
    // Acorn, oak scale cup, stem
    auto acorn = [&](V p, float rot) {
        V k(cosf(rot), sinf(rot), 0), l(-k.y, k.x, 0), z(0, 0, 1);
        auto pt = [&](float x, float r, float f) {
            return p + x * k + (l * cosf(f) + z * sinf(f)) * r;
        };
        for (int j = 0; j < 34; j++) {
            float f = j * .185;
            for (int i = 0; i < 40; i++) {
                float x = i * .5 - 10;
                auto ring = [&](float x, float f) {
                    return pt(x, 7.9 * sqrtf(std::max(0.f, 1 - x * x * .01f)) * (1 - x * .017f), f);
                };
                V col = rgb(0xb3561a) * (.9 + .08 * sinf(8 * f) + .16 * x / 10);
                V a = ring(x, f), b = ring(x + .5, f), c = ring(x + .5, f + .188),
                  d = ring(x, f + .188);
                m.tri(a, b, c, col, 20);
                m.tri(a, c, d, col, 20);
            }
        }
        m.tube(p + k * 9.5, p + k * 11, 1.4, .15, rgb(0x5f281a), 20);
        for (int j = 0; j < 10; j++) {
            float x = -12 + j * .94, r = 8.45 * sqrtf(1 - powf((x + 3) / 9.2, 2));
            for (int i = 0; i < 35; i++) {
                float f = i * .18 + j * .09;
                m.ball(pt(x, r, f), V(.88), rgb(0x82522d) * (.7 + .6 * u()), 20, 6, 4);
            }
        }
        wood(p - 11 * k, p - 15 * k + 2 * z, 1.3, .67);
    };
    acorn(V(-209, 71, 9.35), -.46);
    // Two companions for the short crayon
    auto pastel = [&](V p, V d, V color) {
        d = unit(d);
        m.tube(p, p + d * 6, .8, 4.1, color, 4, 18);
        m.tube(p + d * 6, p + d * 55, 4.1, 4.1, color, 4, 18);
        m.tube(p + d * 9, p + d * 51, 4.21, 4.21, mix(color, V(1), .23), 5, 24);
        for (float x : {10.f, 12.f, 46.f, 49.f})
            m.tube(p + d * x, p + d * (x + .76), 4.32, 4.32, color * .56, 5, 24);
        m.ball(p + d * 55, V(3.95), color, 4);
    };
    pastel({-181, 26, 4.1}, {-.94, .34, 0}, rgb(0xe59308));
    pastel({-181, 13, 4.1}, {-1, .14, 0}, rgb(0x236f54));
    // Hand-me-down mitten on the far edge
    for (int j = 0; j < 75; j++) {
        float x = j - 24.f, y = 105 + 4 * sinf(j * .056);
        float w = 17.7 * sqrtf(1 - powf(std::max(0.f, 1 - j / 23.f), 2));
        V p(x, y, 5.2);
        V dye = (j == 49 || j == 55) ? rgb(0xffc16b)
                : j >= 51 && j <= 53 ? rgb(0xffedd2)
                                     : rgb(0x14626b);
        m.ball(p, V(1.65, w + .65, 5.32 + 1.33 * sinf(j * .51)), dye, 3, 15, 7);
    }
    m.ball(V(13, 87, 5.1), V(16, 8, 5.3), rgb(0x1b646c), 3, 25, 12);
}
