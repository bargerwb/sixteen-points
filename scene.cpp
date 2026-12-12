#include "stage.h"
#include <fstream>
#include <cstdio>
#include <random>
struct Lens {
    V target;
    float width, angle, distance, t, focus, yaw, iris, anchorX, anchorY;
};
V rgb(int k) { return V((k >> 16) & 255, (k >> 8) & 255, k & 255) / 255; }
struct Mark {
    int id, kind;
    float t, x, y;
};
struct Contact {
    float t, x, y, p, h;
};
std::vector<Mark> paths;
std::vector<Contact> grip;
void load() {
    std::ifstream f("path.dat"), g("grip.dat");
    Mark a;
    Contact b;
    while (f >> a.id >> a.kind >> a.t >> a.x >> a.y)
        paths.push_back(a);
    while (g >> b.t >> b.x >> b.y >> b.p >> b.h)
        grip.push_back(b);
    if (grip.empty() || paths.empty())
        abort();
}
float bell(float a) { return expf(-a * a); }
#include "vellum.h"
struct Sheet {
    float t;
    Contact c;
    V point(float x, float y) const {
        float dy = y + 31;
        float push =
            (.42 + .47 * smooth(0, 2, t) + .13 * sinf(2 * t)) * (1 - .66 * smooth(12, 14, t));
        // The pressure train leads a buckle, then decays into a ridge.
        float ridge = bell((dy - .1 * x + 3) / 4) * bell((x + 32) / 40);
        float q = (x - c.x) * (x - c.x) + (y - c.y) * (y - c.y);
        float near = expf(-q / 160);
        float drift = near * c.p;
        float fold = push * bell((x + y * .38 + 56) / 5) * bell((y + 14) / 44);
        float z = .65 + paper.at(x, y) + .24 * sinf(x * .07 + y * .022) + .13 * cosf(y * .09) +
                  fold * 3.25 + ridge * (.62 + push * .67) + .8 * bell((x + 54) / 3) +
                  1.5 * bell((y - 80) / 6) + .72 * bell((y + 68) / 6);
        z = .15 + (std::max(.15f, z) - .15) * (1 - .78 * drift) *
                      (1 - .85 * bell((x + 47) / 9) * bell((y + 38) / 9));
        return V(x + .43 * fold + .018 * (c.x - x) * drift,
                 y + .38 * ridge + .023 * (c.y - y) * drift, z);
    }
    void mesh(Mesh &m) {
        V last[240], prev, up;
        for (int j = 0; j <= 148; j++)
            for (int i = 0; i <= 198; i++) {
                float x = -54 + i * 174.f / 198, y = j - 68;
                if (i == 0 || i == 198)
                    x += .22 * sinf(y * .32) + .15 * cosf(y * 1.8);
                V p = point(x, y);
                V col = rgb(0xffefd2);
                if (i && j) {
                    m.tri(up, last[i], p, col, 13);
                    m.tri(up, p, prev, col, 13);
                }
                if (j)
                    up = last[i];
                prev = last[i] = p;
            }
    }
};
// Distance in time along the path out of the drawing. The first break
// occurs at the eye. The rack catches, the shoulder rolls, then the rump
// lets go. All timings live in rest coordinates so they survive a head turn.
float escapeTime(V rest) {
    float x = rest.x, z = rest.z;
    float neck = smooth(62, 33, z);
    float hip = smooth(-20, 30, x);
    float leg = smooth(31, 3, z);
    return 10.32f + .24f * smooth(70, 107, z) +
           .24f * smooth(1, 20, len(V(x + 38, 0, z - 65))) * (1 - neck) +
           neck * (.48f + .94f * hip) + leg * .51f + .034f * sinf(x * .16f + z * .053f) * neck;
}
V freePoint(V flat, V live, float t, float departure) {
    float f = t - departure;
    float pull = smooth(.03f, 1.06f, f), flight = smooth(-.01f, .99f, f);
    float head = smooth(43.f, 59.f, flat.z);
    // The front of the drawing buckles toward the child's viewpoint.
    float depth = smooth(.16f, .95f, f);
    float y = flat.z + (live.y - flat.z) * pull - 31;
    float z = .64f + live.z * flight;
    y -= 7.5f * head * bell((f - .61f) / .266f);
    z -= live.y * depth * (1 - pull) * .83f;
    return {flat.x + (live.x - flat.x) * smooth(0, .54f, f), y, std::max(.33f, z)};
}
void illustration(Mesh &m, Sheet &s) {
    float t = s.t, ear = bell((t - 9.34) / .084) - .39 * bell((t - 9.49) / .11) +
                         .26 * bell((t - 9.78) / .14);
    auto pos = [&](Mark a) {
        V p = s.point(a.x, a.y) + V(0, 0, .09);
        if (a.kind == 2)
            return p;
        float z = a.y + 31;
        float twitch = a.kind == 1 ? smooth(-32, -21, a.x) * ear : 0;
        z += twitch * 7 + .87 * bell((t - 10.18) / .3) * smooth(30, 52, z);
        V mark(a.x - 2 * twitch, 0, z);
        float leave = escapeTime(mark);
        V r = freePoint(mark, mark, t, leave);
        return mix(p + V(-2 * twitch, z - a.y - 31, 0), r, smooth(leave, leave + .35f, t)) +
               V(0, 0, .11);
    };
    std::mt19937 rng(884);
    auto u = [&]() { return float(rng() % 65536) / 65536; };
    auto dash = [&](V a, V b, float w, V c, int mat = 14) {
        V d = unit(cross(V(0, 0, 1), b - a)) * w;
        if (len(b - a) < .01)
            return;
        m.tri(a - d, b - d, b + d, c, mat);
        m.tri(a - d, b + d, a + d, c, mat);
    };
    auto scratch = [&](V a, V b, float w, V col) {
        int n = 2 + len(a - b) * 1.45;
        V prev;
        for (int i = 0; i <= n; i++) {
            V p = mix(a, b, float(i) / n);
            p.x += .39 * (u() - .5);
            p.y += .32 * (u() - .5) + .21 * sinf(i * .42);
            V f = s.point(p.x, p.y) + V(0, 0, .055);
            if (i)
                dash(prev, f, w * (.62 + .55 * u()), col * (.87 + .21 * u()));
            prev = f;
        }
    };
    for (int i = 0; i < 9; i++) {
        float x = -55 + u() * 37, y = -38 + u() * 7;
        scratch(V(x, y, 0), V(40 + 70 * u(), y + 5 * u(), 0), 1., rgb(i % 2 ? 0x477746 : 0x83a54d));
    }
    for (int i = 0; i < 50; i++) {
        float x = u() * 168 - 53;
        scratch(V(x, -39 + u() * 4, 0), V(x + u() * 9, -36 + u() * 10, 0), .46, rgb(0x578d55));
    }
    for (int i = 0; i < 4; i++)
        scratch(V(-50, -33 - i * 1.37, 0), V(30 + u() * 19, -29 - i * 1.96, 0), .67, rgb(0x9475a1));
    V sun(6, 55, 0);
    for (int i = 0; i < 15; i++) {
        float f = i * .419;
        V v(cosf(f), sinf(f), 0);
        scratch(sun + v * 12, sun + v * (15 + u() * 7), .91, rgb(0xe7930e));
    }
    for (int i = -10; i <= 10; i++) {
        float r = sqrtf(113 - i * i);
        scratch(sun + V(-r, i, 0), sun + V(r, i + u() * 2, 0), 1.1,
                rgb(i % 2 ? 0xfab91a : 0xe89812));
    }
    for (size_t i = 1; i < paths.size(); i++) {
        Mark a = paths[i - 1], b = paths[i];
        if (a.t > t)
            break;
        if (a.id != b.id)
            continue;
        if (b.t > t) {
            float f = (t - a.t) / (b.t - a.t);
            b.x = a.x + f * (b.x - a.x);
            b.y = a.y + f * (b.y - a.y);
        }
        float w = .56 + .38 * grip[int(a.t * 96)].p + .11 * sinf(i * .23) + .16 * u();
        if (a.kind != 2) {
            float begin = escapeTime(V(a.x, 0, a.y + 31));
            w *= 1 - smooth(begin + .035, begin + .28, t);
        }
        float streak = u(), crumb = u(), offset = u();
        if (w < .01)
            continue;
        V p = pos(a), q = pos(b);
        V color = rgb(0x77371e) * (.78 + .32 * streak);
        if (a.kind == 0 && (a.id == 5 || a.id == 6))
            color *= .57;
        V d = unit(q - p);
        dash(p - .18 * d, q + .18 * d, w, color, 15);
        V lateral = cross(d, V(0, 0, 1));
        dash(p + lateral * w * 1.12, q + lateral * w * 1.12, .14, color * .9, 15);
        if (crumb < .065) {
            V h = p + lateral * w * (1 + offset);
            m.ball(h, V(.19, .14, .12) * w, color, 4, 5, 3);
        }
    }
}
void props(Mesh &m, float t);
#include "kitchen.h"
#include "paperhands.h"
V muzzle(float);
float timeInDrawing(float t) {
    // The questioning dip in the nose hangs for a breath.
    float q = (t - 13.86f) / .372f;
    return t - .115f * q * expf(-q * q) * smooth(13.3f, 13.67f, t);
}
Lens stage(Mesh &m, float wall) {
    float clock = wall - smooth(13.45, 15.27, wall);
    float t = timeInDrawing(clock);
    if (paths.empty())
        load();
    paper.advance(t);
    float g = t * 96;
    Contact c = grip[int(g)], next = grip[int(g) + 1];
    float sub = g - int(g);
    c.x += (next.x - c.x) * sub;
    c.y += (next.y - c.y) * sub;
    c.h += (next.h - c.h) * sub;
    c.p += (next.p - c.p) * sub;
    Sheet s{t, c};
    if (t < 13.82) {
        V col(1);
        m.tri(V(-1300, -650, 0), V(1300, -650, 0), V(1300, 132, 0), col, 12);
        m.tri(V(-1300, -650, 0), V(1300, 132, 0), V(-1300, 132, 0), col, 12);
        s.mesh(m);
        props(m, t);
    }
    illustration(m, s);
    V pin = s.point(-47, -38) + V(-8, -6, 2.85) * smooth(12.42, 13.06, t);
    V greeting = muzzle(13.87) + V(-3.7, -31.8, -11.3);
    float wave = smooth(13.11, 13.764, clock);
    pin = mix(pin, greeting, wave) + V(-15, -6, 1.4) * bell((clock - 13.395) / .193);
    pin += V(-4, -1, -1) * bell((clock - 14.26) / .123) +
           V(-173, -60, -19) * smooth(14.09, 14.76, clock);
    V tip = s.point(c.x, c.y) + V(0, 0, c.h) + V(7, -4, 6) * bell((t - 13.96) / .26);
    tip += V(109, 30, 22) * smooth(13.45, 14.06, wall);
    if (t < 16.7)
        hands(m, t, tip, pin, c.p);
    if (t > 11.03) {
        album::outside(m, t);
        album::table(m, t);
        if (t < 16.7)
            drawnHands(m, t, tip, pin, c.p);
    }
    if (t >= 10.20) {
        size_t begin = m.v.size();
        stag(m, t);
        static Mesh rest;
        if (rest.v.empty())
            stag(rest, 10.29);
        size_t count = m.v.size() - begin;
        if (t < 13.6 && count != rest.v.size())
            abort();
        for (size_t j = 0; j < count; j++) {
            auto &a = m.v[begin + j];
            V p = a.p;
            if (t < 13.6) {
                V ref = rest.v[j].p;
                float leave = escapeTime(ref);
                float age = t - leave;
                a.p = freePoint(ref, p, t, leave);
                float depth = smooth(.02, .47, age);
                if (depth < 1.f)
                    a.p.z += std::max(0.f, s.point(a.p.x, a.p.y).z - .43f) * (1 - depth);
                a.mat += .42f * (1 - sat((age + .014f) / .56f));
                V n = a.n;
                a.n = unit(mix(V(n.x, n.z, -n.y), n, smooth(-.12, .64, age)));
            } else
                a.p = V(p.x, p.y - 31, p.z + .64f);
            if (p.z < 5)
                a.p.z += (1 - smooth(0, 5, p.z)) *
                         ((a.p.x >= -54 ? s.point(a.p.x, a.p.y).z : 0) - .635f);
        }
    }
    float a = smooth(0, 6.8, t), b = smooth(8.55, 13.28, t), d = smooth(13.45, 16.83, t),
          e = smooth(16.5, 23.9, t);
    V target = mix(V(-6, -3, 4), V(11, 20, 1), a);
    target = mix(target, V(1, -30, 55), b);
    target = mix(target, V(-94, -31, 56), d) + V(0, 0, 16) * bell((t - 15.35) / .46);
    target += V(-16, 0, 1) * e;
    float close = smooth(16.5, 18.42, t) - smooth(19.25, 20.86, t);
    target += V(-26, 0, -18) * close;
    target.z += 7 * bell((t - 11.45) / .65) + 5 * bell((t - 12.31) / .28);
    target += V(-9, -5, 0) * bell((t - 12.32) / .86);
    float look = bell((t - 9.5) / 1.f);
    target += V(-12, 5, 0) * look + V(-3, 2, 2) * bell((t - 10.2) / .86);
    target.z += 4 * bell((t - 22.4) / .55);
    target.z += 3 * bell((t - 17.31) / .37) + 5 * bell((t - 20) / .48) - 2.3 * e;
    float width = 143 + 97 * a + 25 * b + -8 * bell((t - 11.6) / .75) + 24 * bell((t - 15) / 1.25) -
                  21 * d - 17 * e - 70 * close - 21 * look + 18 * bell((t - 20) / .46) +
                  6 * bell((t - 17.31) / .42) + 10 * bell((t - 21.) / .91) +
                  14 * bell((t - 22.25) / .68);
    // A child's viewpoint opens from a raking macro into a plan view,
    // then lowers to the height of the animal instead of watching from above.
    float track = smooth(0, 3.42, t), arc = smooth(3.1, 9.7, t);
    float curtsy = bell((clock - 13.87f) / .71f);
    float yrot = .30f * (1 - track) - .128f * bell((t - 4.2f) / 2.11f) +
                 .061f * bell((t - 8.88) / 1.2f) - .12f * curtsy + .071f * bell((t - 17) / 1.6);
    float first = 1 - smooth(.08, 1.8, t);
    target += V(12, 24, 4) * first + V(-4, 3, 0) * bell((t - 4) / 1.12) + V(-26, 0, -2) * curtsy;
    width -= 51 * first + 12 * bell((t - 4.3) / 1.19) + 54 * curtsy;
    float angle = (33 - 9 * a + 38 * b + 17 * d + 2 * e + 21 * first + 4 * bell((t - 4) / 2) +
                   14.4 * curtsy) *
                  .0174533f;
    float distance = width * (1.74f - .13f * first - .12f * curtsy);
    float focus = -6 - 6 * e + 4 * smooth(9, 12, t) - 17 * bell((t - 11.42) / .47);
    float st = sinf(yrot), ct = cosf(yrot), sa = sinf(angle), ca = cosf(angle);
    auto view = [&](V p) {
        p -= target;
        float x = p.x * ct + p.y * st, y = p.y * ct - p.x * st, d = sa * y - ca * p.z;
        return V(x * distance / (distance + d) / width,
                 (y * ca + p.z * sa) * distance / (distance + d) / width, d);
    };
    // Let the near left paper edge hold its screen position until takeoff.
    float hold = smooth(11.96, 13.22, t) * (1 - smooth(14.76, 15.81, t));
    V edge = view(V(-54, -31, 0));
    target.x += (edge.x + .143f) * width * (1 + edge.z / distance) * hold;
    float df = 0;
    for (int j = -13; j <= 13; j++) {
        Contact u = grip[std::clamp(int(t * 96) + j, 0, 2303)];
        df += view(V(u.x, u.y, 3)).z / 27;
    }
    focus += (df - focus) * (1 - smooth(2.75, 9.05, t));
    focus += (view(V(-61, -38, 37)).z - focus) * curtsy;
    V k = view(V(64, 45, 1));
    return {target, width, angle, distance, t, focus, yrot, .093f + .19f * first + .014f * curtsy,
            k.x,    k.y};
}
#include "set.h"
