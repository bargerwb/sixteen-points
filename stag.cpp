// Sixteen Points. A breathing red deer cut from a stack of articulated lofts.
#include "stage.h"
#include <cmath>
#include <algorithm>
#include <vector>
#include <initializer_list>

namespace cervus {
constexpr float pi = 3.14159265358979323846f;
const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
V rgb(unsigned c) { return V(c >> 16, (c >> 8) & 255, c & 255) / 255.f; }
float bell(float x) { return expf(-x * x); }
V nod(V v, float a) { return V(v.x * cosf(a) - v.z * sinf(a), v.y, v.z * cosf(a) + v.x * sinf(a)); }
V turn(V v, float a) {
    return V(v.x * cosf(a) - v.y * sinf(a), v.y * cosf(a) + v.x * sinf(a), v.z);
}
V roll(V v, float a) {
    return V(v.x, v.y * cosf(a) - v.z * sinf(a), v.z * cosf(a) + v.y * sinf(a));
}
struct Knot {
    V p;
    float w, h;
    V c;
};
struct Vertex {
    V p, n, c;
};
template <class T> T cr(T a, T b, T c, T d, float f) {
    return b + (c - a + (a * 2 - b * 5 + c * 4 - d + ((b - c) * 3 + d - a) * f) * f) * (.5f * f);
}
struct Skin {
    Mesh &m;
    unsigned seed = 6282412;
    float rnd() {
        seed = 1664525u * seed + 1013904223u;
        return (seed >> 8) * (1.f / 16777216);
    }
    void patch(Vertex a, Vertex b, Vertex c, int mat) {
        m.face(a.p, b.p, c.p, a.n, b.n, c.n, a.c, b.c, c.c, mat);
    }
    // Catmull–Rom lofts with elliptical sections. Fur uses surface
    // coordinates so that changing pose never causes hairs to be re-scattered.
    template <class Fn>
    void loft(std::initializer_list<Knot> keys, int sides, int detail, V up, int mat, Fn style,
              V groom = V(), float hair = 0, int density = 0, V socket = V()) {
        const Knot *k = keys.begin();
        int last = (int)keys.size() - 1, N = detail * last;
        std::vector<Vertex> skin((N + 1) * sides);
        auto sample = [&](float u) {
            int i = std::min(last - 1, std::max(0, int(u)));
            float t = u - i;
            Knot a = k[std::max(0, i - 1)], b = k[i], c = k[i + 1], d = k[std::min(last, i + 2)];
            return Knot{cr(a.p, b.p, c.p, d.p, t), cr(a.w, b.w, c.w, d.w, t),
                        cr(a.h, b.h, c.h, d.h, t), cr(a.c, b.c, c.c, d.c, t)};
        };
        for (int i = 0; i <= N; i++) {
            float u = float(i) / detail;
            Knot f = sample(u);
            V axis = unit(sample(u + .003f).p - sample(u - .003f).p), b = unit(cross(axis, up)),
              a = cross(b, axis);
            for (int j = 0; j < sides; j++) {
                float r = j * (2 * pi / sides), s = sinf(r), c = cosf(r);
                Vertex &v = skin[i * sides + j];
                v.p = f.p + a * (c * std::max(f.w, .015f)) + b * (s * std::max(f.h, .015f));
                v.c = f.c;
                style(v, float(i) / N, c, s);
            }
        }
        for (int i = 0; i <= N; i++)
            for (int j = 0; j < sides; j++) {
                V du =
                    skin[std::min(i + 1, N) * sides + j].p - skin[std::max(0, i - 1) * sides + j].p;
                V dv = skin[i * sides + (j + 1) % sides].p -
                       skin[i * sides + (j + sides - 1) % sides].p;
                V normal = unit(cross(dv, du));
                if (socket.y != 0) {
                    float w = 1 - smooth(.17f, .46f, float(i) / N);
                    normal = unit(mix(normal, socket, w * .78f));
                }
                skin[i * sides + j].n = normal;
            }
        for (int i = 0; i < N; i++)
            for (int j = 0; j < sides; j++) {
                int a = i * sides + j, b = i * sides + (j + 1) % sides;
                Vertex A = skin[a], B = skin[b], C = skin[a + sides], D = skin[b + sides];
                patch(A, B, C, mat);
                patch(B, D, C, mat);
                float tuft = .83f + .41f * rnd();
                V fall = groom + V(rnd() - .5f, rnd() - .5f, rnd() - .5f) * .218f;
                float k = float(i) / N;
                float flow = sinf(k * 19.f + .53f * j + cosf(k * 7.f)) * .16f +
                             .065f * cosf(k * 31.f - .79f * j);
                fall += unit(B.p - A.p) * flow;
                float locks =
                    1 + .075f * cosf(k * 23.f - .83f * j) + .049f * sinf(k * 35.f + .62f * j);
                for (int h = 0; h < density; h++) {
                    float u = rnd(), v = rnd();
                    V p = mix(mix(A.p, B.p, u), mix(C.p, D.p, u), v);
                    V n = unit(mix(mix(A.n, B.n, u), mix(C.n, D.n, u), v));
                    V col = mix(mix(A.c, B.c, u), mix(C.c, D.c, u), v);
                    V g = fall + V(rnd() - .5f, rnd() - .5f, rnd() - .5f) * .316f;
                    V direction = unit(g - n * dot(n, g) + n * (.13f + .244f * rnd()));
                    V side = unit(cross(n, direction));
                    V w = side * (.055f + .039f * rnd());
                    float l = hair * (.39f + .71f * rnd()) * tuft;
                    if (hair > 2.5f)
                        l *= 1.f - .92f * smooth(.54f, .87f, float(i) / N);
                    V tip = p + direction * l;
                    col *= (.63f + .47f * rnd()) * (.34f + .66f * tuft) * locks;
                    V tipColor = col * (1.055f + .183f * rnd()) + V(.049f, .038f, .027f);
                    p -= n * .045f;
                    // A dark insulating undercoat carries a few longer bowed
                    // locks. Their bend follows the grain of the ruff.
                    if (hair > 2.5f && h % 3 == 0) {
                        float ripple = .19f * sinf(i * .94f + j * .27f);
                        V b = p + l * (.62f * direction + .1f * n + side * ripple * .31f);
                        V c = tip + l * (direction * .197f + side * ripple - .09f * Z);
                        V hn = unit(n + side * ripple), ep = unit(n + side * ripple * 2);
                        V warm = mix(col, tipColor, .44f);
                        V q = w * .72f;
                        m.face(p - w, p + w, b + q, n, n, hn, col, col, warm, 7);
                        m.face(p - w, b + q, b - q, n, hn, hn, col, warm, warm, 7);
                        m.face(b - q, b + q, c, hn, hn, ep, warm, warm, tipColor, 7);
                    } else
                        m.face(p - w, p + w, tip, n, n, unit(n + side * .13f), col, col, tipColor,
                               7);
                }
            }
    }
};
const auto plain = [](Vertex &, float, float, float) {};
const V ruff = rgb(0x76513d), umber = rgb(0x8b6044), copper = rgb(0xa76f4c), saddle = rgb(0x995f3f),
        straw = rgb(0xdeb887), cream = rgb(0xffdfae), dark = rgb(0x382318), jet = rgb(0x1c1311),
        bone = rgb(0x987456);
struct Rig {
    Skin s;
    float t, breath, load, drive, fly, land, reach, twist, bank, yaw, pitch, x, z;
    float spineYaw, chestRoll, headRoll, brace, tug, free, haul, listen, shift, plant;
    V poll;
    float step(float a, float b) const { return smooth(a, b, t); }
    float hump(float center, float w) const { return bell((t - center) / w); }
    V body(float a, float b, float h) const {
        // The rib cage twists before the rump can follow.
        V rib = roll(V(a, b, h - 42), chestRoll * smooth(17, -18, a));
        return V(x, 0, z + 42) + turn(nod(rib, bank), spineYaw);
    }
    V headVector(V v) const { return turn(nod(roll(v, headRoll), pitch), yaw); }
    V head(float a, float b, float h) const { return poll + headVector(V(a, b, h)); }
    Rig(Mesh &m, float time) : s{m}, t(time) {
        breath = sinf(3.58f * t + .33f * sinf(t * 2.12f)) * .45f;
        load = step(14.09f, 14.72f) - step(14.72f, 15.01f);
        drive = hump(15, .2f);
        fly = step(14.79f, 15.05f) - step(15.44f, 15.76f);
        land = hump(15.79f, .146f);
        reach = step(16.82f, 18.24f) - step(19.23f, 20.63f);
        twist = step(19.68f, 21.23f);
        // Constant horizontal velocity over release, ballistic height, delayed hind recovery.
        float f = sat((t - 15.f) / .62f);
        float a = sat((t - 14.72f) / .28f), b = sat((t - 15.62f) / .2f);
        x = 3 * load - 14 * a * a - 62 * f - 10 * (2 * b - b * b) - 2.5f * reach - .45f * twist;
        z = -9 * load + 6 * (step(14.73f, 15.01f) - step(15.61f, 15.81f)) + 76 * f * (1 - f) -
            7.4f * land + 1.48f * hump(16.1f, .135f) - 1.85f * reach + .31f * breath;
        bank = .043f * load - .293f * drive + .25f * hump(15.61f, .18f) -
               .095f * hump(15.97f, .135f) + .053f * reach;
        yaw = .035f - .525f * hump(21.88f, .44f) - .255f * hump(22.49f, .32f) +
              .055f * hump(23.08f, .23f) + .28f * hump(13.41f, .54f) + 1.446f * twist +
              .026f * sinf(3.75f * t) * twist + .1f * hump(20.96f, .31f);
        pitch = bank * .56f + .19f * hump(21.64f, .285f) - .158f * hump(22.48f, .37f) +
                .041f * hump(22.97f, .31f) + .16f * load - .095f * drive - .10f * fly +
                .14f * land + .54f * reach + .036f * breath - .102f * hump(13.43f, .4f) -
                .075f * hump(21.09f, .46f);
        float lean = 1.09f * reach + .32f * fly + .15f * load;
        // Each impulse has a different rise and release. First the rack
        // catches, then the neck unwinds. A short second effort frees the legs.
        tug = step(10.38, 10.76) - step(10.76, 11.16);
        listen = step(10.83, 11.46) - step(11.48, 12.13);
        brace = step(11.49, 11.98) - step(11.98, 12.31);
        free = step(12.02, 12.38) - step(12.39, 12.79);
        haul = step(12.28, 12.7) - step(12.72, 13.14);
        plant = hump(13.398, .154);
        shift = step(12.24, 13.72) - step(13.94, 14.79);
        float scent = step(13.22, 13.87) - step(13.88, 14.49);
        float recoil = hump(14.26, .184);
        x += 2.2f * tug - 2.36f * listen + 2.11f * brace + 2.01f * free - 6.36f * shift +
             1.24f * recoil;
        z += -2.2f * tug - 2.f * listen - 8.5f * brace - 2.53f * free - 4.8f * haul -
             6.55f * plant - 2.16f * scent;
        bank += .089f * tug - .068f * listen + .16f * brace - .262f * free + .146f * haul +
                .134f * plant + .071f * scent - .09f * recoil;
        spineYaw = .111f * listen - .063f * brace + .171f * free + .12f * shift;
        chestRoll = -.14f * listen + .085f * brace - .236f * free + .066f * haul + .053f * plant;
        yaw += .124f * tug + .912f * listen + .15f * brace + .32f * free - .206f * haul +
               .127f * recoil;
        pitch += .37f * tug - .09f * listen + .32f * brace - .168f * free + .24f * haul +
                 .25f * plant + .53f * scent - .14f * recoil;
        headRoll = .167 * hump(21.99, .43) - .082 * hump(22.61, .36) - .119f * tug +
                   .163f * listen - .13f * free + .146f * haul - .103f * plant;
        lean += .307f * tug - .13f * listen + .47f * brace - .178f * free + .39f * haul +
                .197f * plant + .52f * scent;
        V neck = nod(V(-13, 0, 21), lean);
        poll = body(-21, 0, 44) + turn(nod(neck, bank), spineYaw + .3f * listen + .087f * free) +
               V(-4.65f * twist, -6.5f * twist - 6.f * listen - 2.f * free,
                 breath * .86f - .52f * twist);
        // Sniff the fork twice with the nose, keeping the skull rigid.
        V contact = V(-139.15f, 0, 10.87f) +
                    V(.27f * sinf(t * 12), .37f * sinf(8.2f * t), 1.2f * hump(18.73f, .12f));
        poll += ((contact - head(-15, 0, -6)) * (step(17.28f, 18.31f) - step(19.14f, 20.12f)));
    }
    void torso() {
        auto B = [&](float a, float h) { return body(a, 0, h); };
        s.loft(
            {{B(-28, 43), .18f, .26f, ruff},
             {B(-26, 42), 5.3f, 8, ruff},
             {B(-21, 42), 8.2f, 12, umber},
             {B(-15, 42), 9.15f, 12.8f, copper},
             {B(-9, 41.5), 9.1f + breath, 12, copper},
             {B(0, 41.4), 8.9f + breath, 10.92f + breath, copper},
             {B(8, 42.3), 8.2f, 9.38f, saddle},
             {B(14, 43), 8.1f, 9.03f, copper},
             {B(21, 43.6), 8.9f, 9.39f, copper},
             {B(26, 43.6), 8.3f, 8.47f, copper},
             {B(30, 43.7), 5.4f, 6.22f, straw},
             {B(32, 44), .08f, .18f, straw}},
            56, 5, turn(Y, spineYaw), 6,
            [&](Vertex &v, float u, float c, float h) {
                float belly = smooth(.34f, .93f, -h), stripe = smooth(.82f, 1.f, h);
                float wave = .6f * sinf(u * 62 + h * 6) + .4f * cosf(u * 17 - h * 3);
                v.p.y += c * .23f * wave;
                v.c = mix(mix(v.c, straw, .84f * belly), ruff, .55f * stripe) *
                      (1 + .113f * wave - .13f * belly);
                float rump = smooth(.79f, .90f, u + .025f * h);
                v.c = mix(v.c, straw, rump * (1 - smooth(.3f, .85f, h)));
                float saddleLine = bell((h + .48f + .12f * cosf(8.f * u)) / .145f);
                v.c = mix(v.c, dark, .23f * saddleLine * smooth(.2f, .44f, u) * (1 - rump));
                float ridge = bell((u - .27f - .078f * h) / .032f);
                v.c *= 1 - .114f * ridge + .037f * cosf(84.f * u - 6.f * h);
                v.p += V(0, c, -.2f) * (.52f * ridge);
                // Scapular spine, lower rib border, hollow in front of the pelvis.
                float shoulder = bell((u - .295f - .052f * h) / .067f) * bell((h - .18f) / .73f);
                float rib = bell((u - .508f - .061f * h) / .074f) * bell((h + .08f) / .76f);
                float flank = bell((u - .603f + .019f * h) / .069f) * bell((h + .14f) / .58f);
                float withers = bell((u - .247f) / .091f) * smooth(.51f, 1.f, h);
                v.p += turn(Y, spineYaw) * (c * (.63f * shoulder + .28f * rib - .61f * flank));
                v.p += Z * (1.31f * withers);
                v.c *= 1 + .094f * shoulder - .18f * flank - .109f * withers + .069f * rib;
                v.c = mix(v.c, bone, .25f * smooth(.53f, .89f, h));
                v.c = mix(v.c, dark, .61f * smooth(.967f, .998f, h));
                float bib = bell((u - .903f) / .101f) * smooth(.56f, .1f, h);
                v.c = mix(v.c, cream, bib * .68f);
            },
            unit(V(1, 0, -.6)), 1.44, 15);
        V shoulder = B(-19, 43), d = poll - shoulder, n = unit(cross(d, Y));
        auto neck = [&](float u) {
            return shoulder + d * u + n * (sinf(pi * u) * (.75f - 3.8f * reach));
        };
        s.loft(
            {{neck(-.3), 5, 6, umber},
             {neck(-.05), 8.78f, 11.5f, umber},
             {neck(.18), 8.47f, 10.72f, ruff},
             {neck(.42), 7.7f, 9.26f, ruff},
             {neck(.67), 6.15f, 7.62f, ruff},
             {neck(.85), 5.03f, 5.4f, umber},
             {neck(1), 3.85f, 4.25f, umber},
             {neck(1.1), .1f, .1f, umber}},
            48, 6, Y, 6,
            [&](Vertex &v, float u, float c, float h) {
                v.c = mix(v.c, dark, .52f * smooth(.17f, .98f, h));
                float locks = .07f * sinf(h * 20 + u * 17) + .05f * cosf(c * 21 - u * 9);
                float beard = smooth(.15f, .76f, h + locks) * smooth(.32f, .83f, u);
                v.c = mix(v.c, straw, .51f * beard);
                v.p += n * (beard * 1.04f + sinf(pi * u) * locks * 2.17f);
                v.c *= .96f + .121f * sinf(c * 11 + u * 6) + .094f * cosf(h * 24 - u * 6) +
                       .059f * sinf(h * 51 - u * 13);
                float apron = bell((u - .53f) / .255f) * smooth(.24f, .93f, h);
                v.p += n * (apron * (1.36f + .52f * sinf(c * 17 + u * 4)));
                v.c = mix(v.c, ruff * .57f, apron * .83f);
                float tendon =
                    bell((h + .12f - .54f * (u - .52f)) / .215f) * bell((u - .52f) / .313f);
                float crest = bell((h + .81f) / .27f) * bell((u - .49f) / .294f);
                v.p += Y * (c * .47f * tendon) - n * (.88f * crest);
                v.c = mix(v.c, umber * 1.19f, tendon * .65f);
                v.c = mix(v.c, dark, crest * .58f);
            },
            unit(shoulder - poll + V(6, 0, -15)), 3.69, 22);
        V tail = B(29, 47);
        float lift = 3.5f * free + 1.63f * hump(13.55, .185) + 2.4f * fly +
                     3.7f * hump(16.39f, .16f) + 2.3f * hump(21.4f, .19f);
        s.loft({{tail, 1, 2, umber},
                {tail + V(2, 0, -2), 2.2f, 2, copper},
                {tail + V(3 + .3 * lift, 0, -5 + .19 * lift), 1.8f, 1.6f, umber},
                {tail + V(3 + lift, 0, -9 + .33 * lift), .13f, .22f, straw}},
               18, 4, Y, 6, plain, -Z, 1.32f, 5);
    }
    void leg(bool rear, float sign) {
        bool far = sign > 0;
        float side = (rear ? 5.1f : 5.25f) * sign;
        float off = rear ? (far ? 15 : 25) : (far ? -14 : -22);
        float arrival = rear ? (far ? 15.79f : 15.84f) : (far ? 15.68f : 15.62f);
        float leave = rear ? (far ? 14.966f : 15.f) : (far ? 14.732f : 14.79f);
        float u = sat((t - leave) / (arrival - leave)), swing = smooth(0, 1, u),
              bend = sinf(pi * u);
        float L = rear ? 22 : -20;
        V root = body(L, side, 44);
        V foot(off - 86 * swing, side, 0);
        // Ground constraints hold until the foot actually leaves the paper.
        // The far hoof braces. The near hoof rakes back then reaches ahead.
        float lift = 0, flex = 0;
        if (!rear) {
            float paw = far ? step(12.08, 12.37) - step(12.37, 12.71)
                            : step(11.92, 12.41) - step(12.42, 13.29);
            float aim = far ? step(12.28, 12.71) : step(12.43, 13.14);
            float rake = far ? 0.f : hump(12.41, .163f) * paw;
            float slide = far ? 0.f : hump(12.978, .194f);
            lift = (far ? 12.6f : 10.4f) * paw + 10.3f * rake + 3.5f * slide;
            foot.x += -(far ? 5.8f : 10.5f) * aim * (1 - swing) + (far ? 4.5f : -6.3f) * paw +
                      6.7f * rake - 7.1f * slide;
            foot.y -= (far ? 1.85f : 3.4f) * aim * (1 - swing) + 1.75f * paw;
            flex = (far ? .58f : .82f) * paw + .28f * rake - .22f * slide;
        } else {
            float move = far ? step(12.79, 13.17) : step(13.41, 13.799);
            lift = (far ? 6.9f : 8.7f) * sinf(pi * move);
            foot.x -= (far ? 6.1f : 6.4f) * move * (1 - swing);
            foot.y += 1.23f * move * (1 - swing);
            flex = .067f * lift;
        }
        // Hocks flex forward as the body passes the leading foreleg.
        if (rear) {
            float push = smooth(0, .68, u) - smooth(.68, 1, u);
            foot.x += 8.f * push;
            foot.z = (z + drive * 3 + 9 * swing + far * 3) * bend;
        } else {
            float tuck = smooth(.02, .5, u) - smooth(.5, .9, u);
            foot.x += 16 * tuck - 6 * bell((u - .83f) / .095f) * bend;
            foot.z = (z + 19 + far * 4) * bend;
        }
        foot.z = std::max(0.f, foot.z + lift);
        float toe = 1.05f * bend * (rear ? 1 : 1 - smooth(.57f, .83f, u)) + flex;
        auto toeAt = [&](float dx, float dy, float dz) { return foot + nod(V(dx, dy, dz), toe); };
        V ankle = toeAt(1.85, 0, 5);
        // Anatomical elbow / stifle, then rotate the lower leg toward the fixed contact.
        float compression = load + land + .85f * brace + .57f * haul + .69f * plant;
        V mid =
            rear ? root + V(-6.8 - 5.5 * compression + 2.7 * drive, .41 * sign,
                            -12 + .85 * compression)
                 : root + V(3.49 + 3.9 * compression - 4 * fly, .2 * sign, -12 + 2.6 * compression);
        if (!rear)
            mid += V(-2.8f * flex, .09f * sign * flex, 2.16f * flex);
        V axis = ankle - mid;
        float d = len(axis), u1 = rear ? 16.4f : 15.45f, u2 = rear ? 14.f : 12.19f;
        float along = (d * d + u1 * u1 - u2 * u2) / (2 * d);
        float bend2 = u1 * u1 - along * along;
        float depth = sqrtf(.5f * (sqrtf(bend2 * bend2 + 8) + bend2));
        if (!rear)
            depth *= .56f + .44f * smooth(.06f, .54f, compression + bend + flex);
        V knee = mid + unit(axis) * std::min(along, d * .76f) +
                 unit(cross(axis, Y)) * ((rear ? 1.f : -1.f) * depth);
        if (rear) {
            knee.x -= 3.4f * step(14.9, 15.11) * bend;
        }
        auto c = [&](V tint) { return tint * (far ? .76f : 1.f); };
        auto soften = [&](Vertex &v, float frac, float co, float h) {
            v.c *= .93f + .14f * co * sign + .052f * cosf(h * 12 + frac * 8);
            float tendon = bell((h + .2f * sin(frac * 5.f)) / .25f);
            float kneeLine = bell((v.p.z - knee.z) / 2.315f);
            float boneLine = bell((h - .46f) / .301f);
            float shin = smooth(knee.z + 6, knee.z - 1, v.p.z);
            v.c *= 1 - .22f * kneeLine - .187f * tendon + .21f * boneLine;
            v.c = mix(v.c, c(cream), .41f * shin * smooth(.42f, .94f, h));
            v.p += Y * co * ((.14f * boneLine - .09f * tendon) * shin);
            float join = bell((v.p.z - root.z + 5.25f) / 6.6f);
            float band = bell((h + (rear ? .21f : -.18f) + .19f * sin(frac * 8.f)) / .349f);
            v.p += Y * co * (join * (.74f * band - .24f));
            v.c *= 1 + join * (.19f * band - .09f);
            if (rear && v.p.z > root.z - 13) {
                float stripe = smooth(root.x + 2.f, root.x + 8.f, v.p.x + .45f * sinf(h * 12));
                v.c = mix(v.c, c(straw), stripe * .77f * smooth(root.z - 13, root.z - 9, v.p.z));
            }
        };
        V haunch = mix(root, mid, .47f), shin = mix(knee, ankle, .52f);
        if (rear) {
            s.loft({{root + Z * 6.5f, 1, 2, copper},
                    {root + V(0, -.57 * sign, 3.3), 3.64f, 6.4f, copper},
                    {root + V(.35, .25 * sign, 0), 4.55f, 8.28f, copper},
                    {haunch + X * 2.2f, 4.18f, 8.34f, c(copper)},
                    {mix(haunch, mid, .66) + X * 2.3f, 3.3f, 6.57f, c(saddle)},
                    {mid + X, 2.6f, 4.36f, c(umber)},
                    {mix(mid, knee, .3), 1.74f, 3.55f, c(umber)},
                    {mix(mid, knee, .67), 1.13f, 2.38f, c(umber)},
                    {knee, 1.43f, 1.64f, c(umber)},
                    {knee + unit(knee - mid) * 1.64f, .52f, .63f, c(umber)}},
                   26, 4, Y, 6, soften, unit(V(.86, 0, -1)), 1.43, 16, sign * Y);
        } else {
            s.loft({{root + V(1.1, -1.2 * sign, 7.5), 2.2f, 2.8f, umber},
                    {root + Z * 3.8f, 3.81f, 4.7f, umber},
                    {root, 4.21f, 6.62f, umber},
                    {haunch - X * 2, 3.95f, 5.8f, c(umber)},
                    {mid - X * 1.55f, 2.98f, 4.85f, c(umber)},
                    {mix(mid, knee, .36), 2.08f, 2.84f, c(umber)},
                    {mix(mid, knee, .68), 1.38f, 1.86f, c(umber)},
                    {knee, 1.42f, 1.59f, c(umber)},
                    {knee + unit(knee - mid), .71f, .85f, c(umber)}},
                   24, 4, Y, 6, soften, unit(V(.45, 0, -1)), 1.36, 12, sign * Y);
        }
        s.loft({{mix(knee, mid, .111), 1.13f, 1.12f, c(umber)},
                {knee, 1.46f, 1.72f, c(umber)},
                {mix(knee, ankle, .19), 1.07f, 1.24f, c(umber)},
                {shin, 1.03f, 1.15f, c(ruff)},
                {mix(knee, ankle, .78), 1.18f, 1.32f, c(ruff)},
                {ankle, 1.42f, 1.45f, c(ruff)},
                {toeAt(1.25, 0, 3.7), 1.24f, 1.32f, c(umber)},
                {toeAt(.45, 0, 2.07), 1.37f, 1.38f, c(ruff)},
                {toeAt(0, 0, 1.29), .4f, .48f, c(dark)}},
               18, 4, Y, 6, soften, -Z, .48f, 2);
        for (float y : {-.69f, .69f}) {
            V base = rgb(0x4d4139);
            s.loft({{toeAt(.4, y, 2.65), .48f, .7f, ruff},
                    {toeAt(.21, y, 2.22), .68f, 1.24f, base},
                    {toeAt(-.2, y * 1.077f, 1.01), .702f, 1.79f, base},
                    {toeAt(-.31, y * 1.123f, .22), .701f, 2.03f, jet},
                    {toeAt(-.33, y, .03), .18f, .24f, jet}},
                   18, 4, Y, 10, [&](Vertex &v, float u, float c, float h) {
                       v.c *= 1 + .14f * sinf(u * 29 + h * 3) -
                              .36f * smooth(.14f, .94f, -c * y * 1.43f);
                       v.p += Y * (y * .146f * smooth(.16f, .72f, u) * smooth(.26f, .92f, h));
                       v.p.z = std::max(v.p.z, .03f);
                   });
            s.m.tube(toeAt(2.98, y, 5.62), toeAt(3.55, y, 4.42), .39, .1, base, 10);
        }
    }
    void antler(float side) {
        // One continuous beam with seven lateral branches. Crown profiles are
        // intentionally offset in depth so both sides read after the turn.
        auto H = [&](float a, float b, float h) {
            float d = smooth(5, 42, h) * side;
            return head(a + 1.7f * d, b * side + .7f * d, h + .83f * d);
        };
        V up = headVector(X);
        auto grain = [](Vertex &v, float u, float c, float h) {
            float a = atan2f(h, c);
            float fluting = .135f * sinf(6 * a + 2 * u) + .147f * cosf(11 * a - 5.2f * u) +
                            .076f * sinf(78 * u + a * 3.f);
            v.c *= 1 + fluting * (1 - smooth(.54f, 1, u));
        };
        V coronet = H(0, 3.64, 6), brow = H(0, 4.78, 8), bay = H(.13, 6, 10.51),
          trez = H(4.38, 13.49, 19.8);
        V fork = H(11, 20.76, 27.8), cup = H(14.2, 22.02, 31.5), palm = H(15.1, 21.9, 34.4);
        V bleached = rgb(0xffe6bd), bark = rgb(0x64422f);
        V axis = unit(brow - H(.14, 2.91, 3)), u = unit(cross(axis, up)), v = cross(axis, u);
        // The pearled burr is a continuous rough flange around each pedicle.
        for (int j = 0; j < 34; j++) {
            float angle = j * (2 * pi / 34.f);
            V radial = u * sinf(angle) + v * cosf(angle);
            V base = coronet + radial * (1.94f + .21f * s.rnd()) + axis * (.14f + .24f * s.rnd());
            s.m.ball(base, V(.21f + .166f * s.rnd()), mix(bark, bone, s.rnd()), 9, 7, 5);
            for (int k = 0; k < 4; k++) {
                float f = s.rnd();
                V q = radial * (.83f + .47f * f) + axis;
                V start = coronet - axis * (1.29f + .38f * s.rnd()) + radial * (1.43f + .14f * f);
                s.m.tube(start, start + q * (.49f + .25f * s.rnd()), .127f, .006f,
                         mix(ruff, dark, s.rnd()), 7, 4);
            }
        }
        s.loft({{H(.14, 2.91, 3), 1.76f, 1.7f, ruff},
                {coronet, 1.75f, 1.8f, bark},
                {coronet + axis * .44f, 2.25f, 2.16f, bone},
                {brow, 1.76f, 1.72f, bark},
                {bay, 1.52f, 1.46f, bark},
                {H(.96, 8.86, 14), 1.35f, 1.41f, bone},
                {trez, 1.5f, 1.46f, bark},
                {H(7.34, 18, 24), 1.31f, 1.29f, bone},
                {fork, 1.36f, 1.35f, bone},
                {cup, 1.48f, 1.54f, bone},
                {palm, 1.03f, .97f, bone},
                {H(16.3, 22.53, 38.39), .62f, .62f, straw},
                {H(16, 22.1, 42.2), .14f, .13f, bleached}},
               32, 7, up, 9, [&](Vertex &vtx, float f, float c, float h) {
                   grain(vtx, f, c, h);
                   float a = atan2f(h, c);
                   float bark = .071f * sinf(8 * a + f * 8) + .041f * sinf(13 * a + f * 13) +
                                .038f * sinf(a * 4 - 249 * f);
                   vtx.p +=
                       (up * c + unit(cross(axis, up)) * h) * (bark * (1 - smooth(.31f, .84f, f)));
                   vtx.c *= .97f + .89f * bark;
               });
        auto tine = [&](V start, V p, V q, V end, float r) {
            s.loft({{start, r, r, bark},
                    {p, r * .75f, r * .71f, bone},
                    {q, r * .43f, r * .4f, straw},
                    {end, .094f, .087f, bleached}},
                   14, 7, headVector(Y), 9, grain);
        };
        tine(brow, H(-5, 7.52, 8.92), H(-10.84, 12.25, 10.65), H(-14.18, 15.97, 14.84), 1.17f);
        tine(bay, H(-3.44, 14.32, 15.41), H(-7.23, 21.05, 20.14), H(-8.77, 24.88, 25.38), .95f);
        tine(trez, H(-.1, 10.58, 21.85), H(-5.12, 7.82, 25.5), H(-7, 6.49, 31.63), 1.12f);
        tine(fork, H(7.64, 16.28, 30.15), H(5.84, 12.02, 33.21), H(5.44, 11.44, 37.18), .97f);
        tine(cup, H(15.4, 25.41, 32.97), H(14.68, 27.56, 36.44), H(12.86, 28.99, 40.98), .97f);
        tine(fork, H(15.29, 24.84, 27.88), H(19.4, 29.4, 27.24), H(21.1, 32.71, 29.92), .96f);
        tine(palm, H(17.2, 18.51, 35.31), H(19.54, 16.71, 38.92), H(22.91, 16.49, 42.14), .84f);
    }
    void skull() {
        auto H = [&](float a, float h) { return head(a, 0, h); };
        V axis = headVector(Y), aft = headVector(X), vertical = headVector(Z);
        s.loft(
            {{H(-15.79, -6.3), 1, 1, jet},
             {H(-14.3, -6.28), 2.83f, 2.17f, cream},
             {H(-12, -5.59), 3.27f, 3.27f, straw},
             {H(-9, -3.56), 3.57f, 3.78f, umber},
             {H(-6, -1.32), 4.15f, 4.42f, saddle},
             {H(-3.65, -.27), 5.06f, 5.45f, umber},
             {H(-1, .06), 5.59f, 6.35f, umber},
             {H(2, .42), 5.18f, 5.93f, ruff},
             {H(5, .65), 3.25f, 4.12f, ruff},
             {H(6, .42), .25f, .2f, ruff}},
            48, 6, axis, 6,
            [&](Vertex &v, float u, float c, float h) {
                v.c = mix(v.c, cream, smooth(.52f, .96f, -h) * .93f * (1 - smooth(.17f, .46f, u)));
                v.c = mix(v.c, dark, .46f * smooth(.33f, .87f, h));
                float ring = bell((u - .534f) / .123f) * bell((h - .12f) / .43f);
                v.c = mix(v.c, cream, ring * .86f);
                float blaze = smooth(.11f, .33f, u) * smooth(.92f, .68f, u);
                v.c = mix(v.c, straw, .55f * blaze * smooth(.92f, -.1f, h));
                v.c = mix(v.c, straw, .37f * blaze * smooth(.56f, .94f, h));
                v.c *= 1 + .045f * cosf(c * 16 + u * 2) + .1f * sinf(h * 10 - u * 4);
                float brow = bell((u - .495f) / .147f) * bell((h - .388f) / .097f);
                float tear =
                    bell((u - .361f) / .133f) * bell((h + .021f - .75f * (u - .34f)) / .112f);
                v.c = mix(v.c, cream, .53f * brow);
                v.c = mix(v.c, dark, .68f * tear);
                v.c = mix(v.c, ruff, .48f * smooth(.48f, .93f, h) * smooth(.46f, .62f, u));
                v.c = mix(v.c, cream, .71f * bell((u - .162f) / .098f) * smooth(-.19f, -.67f, h));
                // A narrow nasal crest, pale malar arch and dark preorbital hollow.
                float bridge = smooth(.93f, .995f, h) * bell((u - .418f) / .23f);
                float mask = bell((h - .76f) / .21f) * bell((u - .414f) / .22f);
                float malar =
                    bell((h + .17f - .41f * (u - .43f)) / .16f) * bell((u - .521f) / .156f);
                float hollow = bell((h - .164f) / .21f) * bell((u - .427f) / .079f);
                v.c = mix(v.c, ruff * .55f, mask * .79f);
                v.c = mix(v.c, cream, bridge * .24f + malar * .67f);
                v.c = mix(v.c, dark, .68f * hollow);
                v.p += axis * c *
                       (.23f * brow - .29f * tear + .27f * malar - .46f * hollow - .21f * ring);
                v.p += vertical * (.23f * bridge - .24f * mask);
                v.c = mix(v.c, ruff, .66f * bell((u - .592f) / .139f) * smooth(.45f, .91f, h));
            },
            aft - vertical * .26f, .58, 7);
        // Rhinarium. Sections share an axis so the lower front of the second
        // full section remains a precise, accessible contact for the fingertip.
        float sniff = hump(18.23, .11) + hump(18.85, .105) + .84f * hump(11.47, .101) +
                      .92f * hump(13.89, .152);
        V slate = rgb(0x312827);
        s.loft({{H(-16.91, -5.92), .08f, .055f, jet},
                {H(-16.84, -5.92), 1.07f, .56f, slate},
                {H(-16.53, -5.92), 1.89f, 1.02f, slate},
                {H(-16.12, -5.92), 2.34f, 1.35f, jet},
                {H(-15.41, -5.92), 2.72f, 1.61f, slate},
                {H(-14.6, -5.92), 2.79f, 1.48f, jet},
                {H(-13.26, -5.92), 1.92f, .38f, dark}},
               88, 10, axis, 11, [&](Vertex &v, float u, float c, float h) {
                   float y = dot(v.p - poll, axis), r = fabsf(y);
                   float ridge = bell(y / .137f) * smooth(.01f, -.39f, h);
                   float hole =
                       sqrtf(powf((u - .47f + .087f * h) / .174f, 2.f) +
                             powf((h - .14f - .18f * (u - .43f)) / (.344f + .064f * sniff), 2.f));
                   float hollow = smooth(1.12f, .47f, hole), curl = bell((hole - 1.145f) / .251f);
                   float grain =
                       sinf(146 * u + 15 * h) * cosf(21 * r + 8 * u) * sinf(31 * h - 19 * u);
                   float d = .49f * hollow - .169f * curl + .135f * ridge + .081f * grain;
                   v.p += aft * (d * .51f * smooth(.015f, .54f, r)) +
                          axis * c * (.25f * h - d + .11f * sniff * curl);
                   v.p += vertical *
                          (.83f * smooth(.36f, 1.f, u) + .12f * ridge * smooth(.01f, .41f, r) +
                           .23f * bell((h - .76f) / .37f) * r * .28f);
                   // Rough, damp skin breaks up the reflection of the high window.
                   float reflection = bell((u - .499f + .053f * h + .083f * grain) / .104f) *
                                      smooth(.11f, .79f, h);
                   float sparkle = bell((u - .508f + .045f * h + .085f * grain) / .055f) *
                                   smooth(.27f, .67f, h) * bell((y + 1.11f) / .86f);
                   v.c = mix(v.c * (.82f + .32f * grain + .56f * curl) +
                                 V(.22f, .26f, .31f) * reflection + V(.66f, .7f, .75f) * sparkle,
                             rgb(0x060407), hollow);
               });
        for (float sign : {-1.f, 1.f}) {
            V side = axis * sign;
            auto A = [&](float a, float y, float h) { return head(a, sign * y, h); };
            // Dark interior behind the rolled nostril lip.
            V hole = A(-16.16, 2.08, -5.79);
            V inside = unit(aft * .75f + side);
            s.loft({{hole - inside * .73f, .04f, .08f, jet},
                    {hole - inside * .35f, .32f, .17f, V(.025)},
                    {hole, .393f + .08f * sniff, .22f, V(.012)},
                    {hole + inside * .38f, .28f, .18f, V(.018)},
                    {hole + inside * .72f, .03f, .039f, jet}},
                   18, 5, vertical, 11, [&](Vertex &v, float u, float c, float h) {
                       v.p += vertical * ((.58f - u) * .49f) + inside * c * (h * .19f);
                   });
            for (int k = 0; k < 13; k++) {
                float u = float(k) / 12;
                V a = A(-15.02 + 2.76 * u, 2.42 + .62 * u, -6.97 + .48 * u + .14 * sinf(k * 13.f));
                V b = a + side * (.92f + 1.06f * s.rnd()) - vertical * s.rnd() -
                      aft * (1.4f * s.rnd());
                s.m.tube(a, b, .038, .004, k % 4 == 0 ? cream : dark, 6, 4);
            }
            V last = A(-16.09, .02, -7.27);
            for (V p : {A(-15.47, 1.6, -7.51), A(-14.27, 2.55, -7.48), A(-12.49, 2.98, -7.13),
                        A(-11.62, 3.14, -6.88), A(-10.8, 3.24, -6.78)}) {
                s.m.tube(last, p, .109, .097, jet, 11);
                last = p;
            }
            float blink = 0;
            for (float start : {11.39f, 12.77f, 14.6f, 15.79f, 18.94f, 20.32f, 22.75f}) {
                float f = t - start;
                blink += smooth(-.078f, 0, f) - smooth(.012f, .131f, f);
            }
            V eye = A(-4.52, 4.58, .79), away = unit(side - aft * .71f),
              horiz = unit(aft + side * .71f);
            // One corneal dome under the moving lids. The iris texture is
            // evaluated on the exposed part of that dome as the lids close.
            // Eyes settle shut for the middle of the nose touch.
            blink += smooth(13.841f, 13.861f, t) - smooth(13.882f, 13.919f, t);
            float open = 1 - blink;
            float gaze = -.24f - .22f * hump(12.06, .26f) - .14f * hump(14.22, .45f) +
                         .16f * hump(21.48, .37f);
            float look =
                .152f * hump(11.6, .35f) - .22f * hump(13.56, .38f) + .148f * hump(21.7, .49f);
            auto cornea = [&](float a, float h) {
                return eye + horiz * (a * 1.92f) + vertical * (h + .085f * a) +
                       away * (.955f - .64f * a * a - .263f * h * h);
            };
            auto height = [&](float a, float side) {
                float arc = powf(std::max(0.f, 1 - a * a), .76f) * (1 - .09f * a);
                return arc * (side * (.035f + 1.031f * open) - .25f * blink + .076f * open);
            };
            Vertex prev[33], current[33];
            for (int i = 0; i <= 48; i++) {
                float a = i / 24.f - 1;
                for (int j = 0; j <= 32; j++) {
                    float v = j / 32.f, h = height(a, 2 * v - 1);
                    float x = (a * 1.92f - gaze), y = (h - look);
                    float pupil = powf(fabsf(x) / 1.21f, 3.f) + powf(fabsf(y) / .484f, 2.5f);
                    float radius = sqrtf(x * x + y * y);
                    float theta = atan2f(y, x);
                    float fibres = .08f * sinf(theta * 63 + radius * 4) +
                                   .087f * sinf(theta * 31 - radius * 7);
                    V iris = mix(rgb(0xb87136), rgb(0x431e12), smooth(.41f, 1.39f, radius)) *
                             (1 + fibres);
                    V col = mix(rgb(0x0b080a), iris, smooth(.82f, 1.23f, pupil));
                    col = mix(col, rgb(0x1e0c0c), smooth(1.28f, 1.56f, radius));
                    col *= 1 - .59f * smooth(.45f, .96f, v);
                    current[j] = {cornea(a, h),
                                  unit(away + horiz * (.67f * a) + vertical * (.53f * h)), col};
                    if (i && j) {
                        s.patch(prev[j - 1], current[j - 1], current[j], 8);
                        s.patch(prev[j - 1], current[j], prev[j], 8);
                    }
                }
                std::copy_n(current, 33, prev);
            }
            float visible = smooth(.37f, .8f, open);
            V glint = cornea(-.346f, .389f) + away * (visible - 1.01f);
            s.m.ball(glint, V(.186, .18, .137) * std::max(.01f, visible), rgb(0xfff6e5) * 1.47f, 8,
                     12, 6);
            s.m.ball(glint - horiz * .319f + vertical * .037f - away * .075f,
                     V(.077) * std::max(.01f, visible), rgb(0xffecbf), 8, 10, 6);
            for (float j : {-1.f, 1.f}) {
                V lastFold;
                for (int i = 0; i <= 32; i++) {
                    float a = i / 16.f - 1, h = height(a, j);
                    V point = cornea(a, h);
                    V n = unit(away + horiz * (.67f * a) + vertical * (.53f * h));
                    float arc = 1 - a * a;
                    V fold = point + vertical * (j * (.18f + .22f * arc)) + n * .09f;
                    // Follow the orbit onto the cheek and brow in one curved patch.
                    for (int k = 0; k <= 12; k++) {
                        float v = k / 12.f;
                        V rim = eye + horiz * (a * 3.55f) +
                                vertical * (.47f * a + j * 2.89f * sqrtf(arc)) -
                                away * (1.25f + 1.11f * a * a + .37f * a);
                        V p = mix(point, rim, v) + away * ((.49f + .07f * j) * sinf(v * pi));
                        V normal = unit(away + vertical * (j * (.17f + .64f * v)) +
                                        horiz * (.41f * a + .17f * v));
                        V col = mix(j > 0 ? dark : ruff, cream,
                                    smooth(.21f, .69f, v) * (j > 0 ? .43f : .76f));
                        col = mix(col, umber, smooth(.62f, 1.f, v));
                        col = mix(col, jet, .77f * smooth(.24f, .02f, v));
                        col *= 1 + .074f * sinf(i * 17 + k * .78f);
                        current[k] = {p, normal, col};
                        if (i && k) {
                            s.patch(prev[k - 1], current[k - 1], current[k], 6);
                            s.patch(prev[k - 1], current[k], prev[k], 6);
                            // The pale guard hairs radiate from the lids.
                            for (int f = 0; f < 5; f++) {
                                V root = mix(mix(current[k].p, prev[k].p, s.rnd()),
                                             current[k - 1].p, s.rnd());
                                V w = (vertical * a - horiz * j) * (.024f + .026f * s.rnd());
                                V tip = root + (horiz * (.67f + .33f * a) +
                                                vertical * (.35f * j + .34f * s.rnd() - .17f) +
                                                normal * .32f) *
                                                   (.24f + .31f * s.rnd());
                                V color = col * (.73f + s.rnd() * .44f);
                                s.m.face(root - w, root + w, tip, normal, normal, normal, color,
                                         color, color * 1.23f, 7);
                            }
                        }
                    }
                    std::copy_n(current, 13, prev);
                    if (i) {
                        s.m.tube(last, point, .109, .109, j > 0 ? jet : rgb(0x361c15), 11, 7);
                        s.m.tube(lastFold, fold, .079, .079, j > 0 ? ruff : umber, 11, 6);
                    }
                    if (j > 0 && i > 5 && i < 32) {
                        V lash = point + n * (.33f + .14f * s.rnd()) +
                                 vertical * (.13f + .18f * open) + horiz * (.16f + .18f * a);
                        s.m.tube(point, lash, .044, .006, jet, 11, 4);
                    }
                    last = point;
                    lastFold = fold;
                }
            }
            // Cartilage clears the beam base. Asymmetric attention follows the twig and child.
            float flick = sign < 0
                              ? 1.24f * hump(10.83, .092) + hump(12.41, .17) + hump(13.82, .11) +
                                    hump(16.13, .099) + hump(19.47, .13) + 1.38f * hump(21.72, .16)
                              : hump(11.52, .113) + hump(12.75, .16) + hump(16.28, .14) +
                                    hump(19.66, .144) + 1.44f * hump(22.08, .19);
            V base = A(1.8, 3.3, 2.17);
            V tip = A(9.71 + fly * 3 - 5.7 * twist - 1.1 * flick, 12 + 2.5 * twist,
                      9.4 - 4.5 * flick - 5.3 * fly + .92 * sign - 4.72 * twist);
            V lateral = unit(side + aft * .45f - vertical * .24f);
            V front = unit(-aft + lateral * .63f + vertical * (.39f - .24f * flick));
            V up = unit(cross(tip - base, front)) * sign;
            s.loft(
                {{base, 1.31f, .85f, ruff},
                 {mix(base, tip, .19), 2.19f, 1.52f, umber},
                 {mix(base, tip, .54), 2.98f, 1.68f, straw},
                 {mix(base, tip, .81), 1.99f, 1.09f, umber},
                 {tip, .08f, .08f, dark}},
                42, 7, up, 11,
                [&](Vertex &v, float u, float c, float h) {
                    float facing = smooth(-.12f, .78f, -h * sign), r = fabsf(c + .09f);
                    float edge = bell((r - .77f) / .23f);
                    float bowl = bell((u - .473f) / .296f) * bell((c + .067f) / .54f) * facing;
                    float fold =
                        bell((c + .42f - .48f * u) / .15f) * bell((u - .33f) / .15f) * facing;
                    v.c = mix(v.c, rgb(0xffe6bb), facing * (.6f + .39f * edge));
                    v.c = mix(v.c, rgb(0x602717), .91f * bowl);
                    v.c = mix(v.c, straw, fold);
                    v.p += front * (.32f * edge * facing - 1.94f * bowl + .62f * fold);
                    v.c = mix(v.c, dark,
                              .96f * smooth(.82f, 1.f, fabsf(c)) + .12f * smooth(.8f, 1.f, u));
                },
                unit(tip - base) - up * .22f, 1.03f, 5);
            antler(sign);
        }
    }
    void make() {
        torso();
        for (float side : {-1.f, 1.f}) {
            leg(false, side);
            leg(true, side);
        }
        skull();
        // A fragment of the child's ochre sun remains caught in the coat.
        V p = body(-7, -9.55f - breath, 44.1f);
        for (int i = 0; i < 5; i++) {
            V a = p + V(i * .39, -.12, cosf(.9f * i) * .35);
            s.m.tube(a, a + V(.75, -.16, -1.15), .47f, .18f, rgb(0xffc13b), 6, 8);
        }
    }
};
} // namespace cervus
void stag(Mesh &m, float t) { cervus::Rig(m, t).make(); }
V muzzle(float t) {
    Mesh unused;
    return cervus::Rig(unused, t).head(-16.53f, 0, -6.94f);
}
