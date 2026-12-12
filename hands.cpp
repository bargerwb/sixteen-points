#include "stage.h"
#include <array>

// A small hand, built once in the two poses. A narrow-band implicit field
// fuses metacarpals to the palm while leaving the finger pads independent.
// Surface nets give a single pliable envelope, even at the thumb web.
namespace drawing {
constexpr float tau = 6.283185307f;
const V rod = unit(V(.56f, -.30f, .77f));
float sq(float x) { return x * x; }
float g(float x) { return expf(-x * x); }
float join(float a, float b, float k) {
    float h = std::max(k - fabsf(a - b), 0.f);
    return std::min(a, b) - h * h * .25f / k;
}
struct Lattice {
    const float step = .705f;
    int nx, ny, nz, ys, zs;
    V o;
    std::vector<float> D;
    std::vector<int> index;
    Lattice(V min, V max) : o(min) {
        V s = (max - min) / step + 3;
        nx = s.x;
        ny = s.y;
        nz = s.z;
        ys = nx;
        zs = nx * ny;
        D.resize(nx * ny * nz, 20.f);
        index.resize(D.size(), -1);
    }
    V pos(int i, int j, int k) { return o + V(i, j, k) * step; }
    void bone(V a, V b, float r, float R, float blend) {
        V u = b - a;
        float il = 1.f / std::max(dot(u, u), 1.e-7f);
        float d = std::max(r, R) + blend + 3;
        V p = (a - o) / step, q = (b - o) / step;
        auto lo = [&](float l, float h) { return std::max(0, int(std::min(l, h) - d / step)); };
        auto hi = [&](float l, float h, int n) {
            return std::min(n, int(std::max(l, h) + d / step) + 1);
        };
        for (int k = lo(p.z, q.z); k < hi(p.z, q.z, nz); ++k)
            for (int j = lo(p.y, q.y); j < hi(p.y, q.y, ny); ++j)
                for (int i = lo(p.x, q.x); i < hi(p.x, q.x, nx); ++i) {
                    V x = pos(i, j, k) - a;
                    float s = sat(dot(x, u) * il);
                    float f = len(x - u * s) - (r + s * (R - r));
                    float &v = D[i + j * ys + k * zs];
                    v = join(v, f, blend);
                }
    }
    float ray(V p, V v) const {
        // Sample the skin field along a short hemisphere ray. Occlusion
        // under a folded finger stays attached to the hand while drawing.
        V start = (p - o) / step, delta = v / step;
        float shade = 0;
        for (float u : {1.5f, 3.f, 5.f, 8.f, 12.f, 17.f}) {
            V q = start + delta * u;
            int i = int(q.x + .5f), j = int(q.y + .5f), k = int(q.z + .5f);
            if (i < 0 || j < 0 || k < 0 || i >= nx || j >= ny || k >= nz)
                break;
            float d = D[i + j * ys + k * zs];
            shade = std::max(shade, (1 - smooth(-.48f, 1.3f, d)) * (1 - u * .04f));
        }
        return shade;
    }
    float shade(V p, V n) const {
        V u = unit(cross(n, fabsf(n.z) > .8f ? V(0, 1, 0) : V(0, 0, 1))), v = cross(n, u);
        float ao = 0;
        for (int i = 0; i < 16; i++) {
            float a = 2.39996f * i, c = sqrtf(.96f - .05f * i);
            V w = n * c + (u * cosf(a) + v * sinf(a)) * sqrtf(1 - c * c);
            ao += ray(p, w);
        }
        return 1 - .53f * ao / 16;
    }
    V grad(int i) {
        return unit(V(D[i + 1] - D[i - 1], D[i + ys] - D[i - ys], D[i + zs] - D[i - zs]));
    }
};
struct Part {
    V p, n, c;
    int m;
};
struct Hand {
    std::vector<Part> skin;
    std::vector<V> reference;
    // Compute a local frame from both diagonals, so the pigment, skin relief
    // and glints respond to the finger bends as well as the wrist rotation.
    void surfaceNormals(const std::vector<Part> &vertices, std::vector<V> &out) const {
        out.assign(vertices.size(), V());
        for (auto &ids : cells) {
            V a = vertices[ids[2]].p - vertices[ids[0]].p;
            V b = vertices[ids[3]].p - vertices[ids[1]].p;
            V n = cross(a, b);
            for (int i : ids)
                out[i] += n;
        }
        for (auto &n : out)
            n = unit(n);
    }
    std::vector<std::array<int, 4>> cells;
    struct Joint {
        V p, a, n;
        float r;
    };
    std::vector<Joint> folds, nails;
    bool right;
    Hand(bool R) : right(R) {
        Lattice L(R ? V(-8, -80, -5) : V(-107, -116, -5), R ? V(130, 28, 62) : V(28, 35, 49));
        auto bone = [&](V u, V v, float a, float b, float k = 3.f) { L.bone(u, v, a, b, k); };
        auto joint = [&](V a, V b, V c, V up, float r) {
            V x = unit(unit(b - a) + unit(c - b));
            folds.push_back({b, x, unit(up - x * dot(up, x)), r});
        };
        auto digit = [&](V a, V b, V c, V d, V up, V nail, float r, float k = 1.6f) {
            bone(a, b, 1.32f * r, 1.13f * r, k);
            bone(b, c, 1.09f * r, .975f * r, 1.45f);
            bone(c, d, .97f * r, r, 1.f);
            joint(a, b, c, up, r);
            joint(b, c, d, nail, r);
            V x = unit(d - c);
            nails.push_back({d, x, unit(nail - x * dot(nail, x)), r});
        };
        V z(0, 0, 1);
        if (R) {
            // Palm pitches onto its ulnar edge. No reflected copies.
            bone({109, -52, 21}, {79, -31, 21}, 16.8, 17, 5);
            bone({82, -31, 23}, {51, -9, 34}, 14.6, 11, 8);
            // Three visible metacarpals fan out from the narrow wrist.
            bone({73, -28, 29}, {46, -6, 39}, 9.7, 8.5, 6);
            bone({75, -25, 27}, {47, 1, 31}, 10.7, 8.2, 4);
            bone({78, -23, 23}, {51, 2, 21}, 9.3, 7.25, 3.6);
            bone({81, -29, 16}, {55, -8, 13}, 14, 10, 7);
            bone({76, -29, 20}, {46, -5, 25}, 15, 9, 6);
            bone({64, -19, 27}, {42, -6, 39.6}, 13, 8.38, 6);
            bone({67, -24, 21}, {46, -23, 23}, 14, 11, 7);
            // Thenar pad, saddle and adductor. Carry the top of the web
            // to the stub so its flat end nestles under the index base.
            bone({51, -19, 27}, {32, -14.9, 28.45}, 11, 7.1, 5);
            bone({43, -8, 33}, {29, -9.3, 32.3}, 10.4, 7.4, 4.9);
            bone({37, -8.5, 32.3}, {25.1, -8.1, 32.6}, 7.7, 6.18, 4.2);
            bone({33, -11, 29}, {26.1, -17, 27.3}, 6.7, 4.72, 2.4);
            bone({47, -22.4, 23.5}, {33.6, -23.53, 25.56}, 10, 8.82, 4.4);
            bone({47, -24.1, 21.3}, {39.8, -25.4, 21.4}, 10.6, 8.95, 4.7);
            V root(33.5, -23.6, 25.1), pip(22.6, -20.8, 22.6), pad(11.55, -14.42, 16.25);
            bone(root, pip, 8.2, 7.32, 3.9);
            bone(pip, pad, 6.8, 6.88, 1.24);
            V th(-.23, -.93, .81), xa = unit(pad - pip);
            joint(root, pip, pad, th, 6.6);
            joint({46, -25, 21}, root, pip, {-.1, -1, .62}, 7.8);
            nails.push_back({pad, xa, unit(th - xa * dot(th, xa)), 6.65});
            // A child's loosely curled tripod. The small distal pads push
            // down and in, rather than hovering on top of the jacket.
            digit({42, -6, 39.3}, {21.35, 1.16, 40.36}, {9.1, 3.7, 28.8}, {5.66, -.13, 17.01},
                  {-.37, .34, 1}, {-.95, -.34, .53}, 5.79, 5.15);
            bone({34.2, -1.36, 39.6}, {24.11, 1.2, 40.1}, 6.94, 6.44, 2.4);
            digit({44, -2, 30}, {26.4, 10.5, 24.6}, {16.2, 8.2, 11.2}, {13.42, -6.3, 7.02},
                  {.25, 1, .64}, {-.7, .1, -.8}, 5.78, 4);
            digit({51, -1.8, 20}, {37.5, 11.6, 13}, {24.5, 3.8, 5.8}, {24.5, -12.25, 5.24},
                  {.4, 1, .2}, {-.2, 0, -1}, 5.42, 4);
            digit({57, -5, 10}, {47, 8.6, 7.8}, {36.3, 1.5, 5}, {35.6, -10.8, 4.4}, {.8, 1, .2},
                  {-.15, 0, -1}, 4.69, 4);
        } else {
            bone({-83, -95, 18}, {-61, -69, 15}, 15, 17, 5);
            bone({-65, -74, 14}, {-43, -40, 12}, 17, 12, 7);
            bone({-60, -63, 13}, {-57, -25, 10}, 13, 9.5, 7);
            bone({-51, -68, 14}, {-27, -45, 11}, 13, 9.7, 7);
            bone({-44, -59, 11}, {-22, -63, 8}, 12, 8, 6);
            digit({-29, -43, 12}, {-14, -25, 11.3}, {-6, -11, 7.8}, {0, 0, 4.75}, z, z, 5.6, 4);
            digit({-39, -35, 13}, {-27, -13, 10.3}, {-20, 1.5, 7.8}, {-17, 13, 5.1}, z, z, 5.65, 4);
            digit({-50, -29, 12}, {-44, -9, 10.9}, {-39, 4, 8.7}, {-37, 15, 5.15}, z, z, 5.3, 4);
            digit({-61, -26, 9}, {-61, -9, 9.6}, {-60, 1, 7.6}, {-59, 10, 5.4}, z, z, 4.55, 4);
            bone({-23, -63, 8}, {-4, -57, 7.1}, 8, 6.7, 3);
            V a = unit(V(13, 7, -1)), n(0, -.71, .75);
            bone({-4, -57, 7.1}, {9, -50, 6.1}, 6.8, 6.2, 1.3);
            joint({-23, -63, 8}, {-4, -57, 7.1}, {9, -50, 6.1}, n, 6.2);
            nails.push_back({{9, -50, 6.1}, a, unit(n - a * dot(n, a)), 6.2});
        }
        for (int k = 0; k < L.nz; k++)
            for (int j = 0; j < L.ny; j++)
                for (int i = 0; i < L.nx; i++) {
                    float &f = L.D[i + j * L.ys + k * L.zs];
                    if (f > 3)
                        continue;
                    V p = L.pos(i, j, k);
                    f = -join(-f, p.z, R ? 1.55f : .72f);
                    if (R && p.x < 37) {
                        // Flat cap at the thumb web. A round subtractor leaves a
                        // second dark socket above the crayon when the grip slides.
                        float d =
                            std::max(len(p - rod * dot(p, rod)) - 4.37f, dot(p, rod) - 42.91f);
                        f = -join(-f, d, 1.46f);
                    }
                }
        int off[3] = {1, L.ys, L.zs};
        for (int k = 1; k < L.nz - 2; k++)
            for (int j = 1; j < L.ny - 2; j++)
                for (int i = 1; i < L.nx - 2; i++) {
                    int c = i + j * L.ys + k * L.zs;
                    auto &d = L.D;
                    if (fabsf(d[c]) > 2.3)
                        continue;
                    V X[3] = {{L.step, 0, 0}, {0, L.step, 0}, {0, 0, L.step}};
                    V p = 0, n = 0;
                    int count = 0;
                    bool edge[3] = {};
                    for (int h = 0; h < 3; h++) {
                        int v = (h + 1) % 3, w = (h + 2) % 3;
                        for (int r = 0; r < 4; r++) {
                            int a = r & 1, b = (r >> 1) & 1;
                            int s = c + a * off[v] + b * off[w], t = s + off[h];
                            if ((d[s] < 0) == (d[t] < 0))
                                continue;
                            if (!r)
                                edge[h] = true;
                            float u = d[s] / (d[s] - d[t]);
                            p += X[h] * u + X[v] * a + X[w] * b;
                            n += mix(L.grad(s), L.grad(t), u);
                            ++count;
                        }
                    }
                    if (!count)
                        continue;
                    L.index[c] = skin.size();
                    Part item = paint(p / float(count) + L.pos(i, j, k), unit(n));
                    item.c *= L.shade(item.p, item.n);
                    skin.push_back(item);
                    for (int h = 0; h < 3; h++)
                        if (edge[h]) {
                            int v = off[(h + 1) % 3], w = off[(h + 2) % 3];
                            if (d[c] > 0)
                                std::swap(v, w);
                            if (std::min({L.index[c - v], L.index[c - v - w], L.index[c - w]}) >= 0)
                                cells.push_back({L.index[c], L.index[c - v], L.index[c - v - w],
                                                 L.index[c - w]});
                        }
                }
        surfaceNormals(skin, reference);
    }
    Part paint(V p, V n) {
        V color(.89, .639, .481);
        float dye = 0, ao = 0;
        float indent = 0;
        V slope = 0;
        for (auto f : folds) {
            V q = p - f.p;
            if (dot(q, q) > 150)
                continue;
            float a = dot(q, f.a), v = dot(q, cross(f.a, f.n)), side = sat(dot(n, f.n));
            if (side > .08f) {
                // Light catches the stretched dorsal joint and the soft
                // skin wrinkles up where the joint meets the short digit.
                float swell = g(a / 3.3f) * g(v / (f.r * .79f)) * side;
                indent -= .39f * swell;
                slope += f.a * (a * swell * .093f);
                float d = a + .66f * sinf(v * .52f + f.p.z) - .031f * v * v;
                for (int j : {-1, 1}) {
                    float u = (d + j * 2.66f) / .36f;
                    float k = g(u) * g((v - j * .65f) / 3.7f) * side;
                    slope -= f.a * (.39f * u * k);
                    indent += .096f * k;
                    ao += .121f * k;
                }
            }
            dye += .26f * g(a / 4.1f) * g(v / 8.f);
            float spread = side * g(v / (f.r * .75f));
            float x = a - .053f * v * v - .36f * sinf(v * .69f + f.p.x * .24f);
            float dorsal = smooth(2.f, 5.f, dot(q, f.n));
            spread *= dorsal;
            if (right && f.p.x > 30)
                spread *= .49f;
            if (right && f.p.y < -18 && f.p.x < 24) {
                // A compressed fold wraps around the near side of the thumb.
                float wrap = sat(dot(n, unit(f.n + V(.1f, -.82f, 0))));
                float u = (a + .73f + .25f * sinf(v * 1.32f) + .043f * v * v);
                float w = g(v / 4.9f) * g(u / 1.06f) * wrap;
                indent += .19f * w;
                ao += .09f * w;
                slope -= f.a * (.45f * u * w);
            }
            for (int i = -1; i <= 1; i++) {
                float bias = .62f * sinf(i * 2.9f + f.p.z);
                float u = (x - (1.1f + .29f * sinf(v * .49f + f.p.z)) * i + bias) / .49f;
                float strength =
                    (i == 0 ? .28f : .148f) * spread * g(u) * (.93f + .13f * cosf(v + i));
                indent += strength * .68f;
                ao += strength * .63f;
                slope += f.a * (strength * (-2.2f * u));
            }
        }
        for (auto f : nails) {
            V q = p - f.p;
            if (dot(q, q) > 120)
                continue;
            float r = f.r, x = dot(q, f.a) / r, y = dot(q, cross(f.a, f.n)) / r,
                  z = dot(q, f.n) / r;
            dye += .42f * g(x * .81f);
            if (z < .45f)
                continue;
            float u = (x + .167f) / .641f,
                  v = (y + .034f * sinf(x * 4.18f + f.p.y)) /
                      ((right && f.p.y < -10 ? .61f : .556f) * (1 + .074f * u));
            u += .021f * v * sin(f.p.y) + .027f * sinf(4.15f * v + f.p.x);
            float d = powf(fabsf(u * u * u) + fabsf(v * v * v), 1.f / 3);
            float bed = smooth(1.072f, .886f, d);
            float crescent = smooth(.58f, .706f, u + .21f * v * v - .029f * cosf(13 * v));
            V pink = mix(V(.947, .657, .597), V(.997, .915, .844), crescent);
            pink = mix(pink, V(.985, .822, .751), .75f * smooth(-.53f, -.73f, u - .58f * v * v));
            float groove = g((d - 1.08f) / .096f);
            if (d < 1.29f) {
                float rim = g((d - 1.195f) / .112f);
                float lip =
                    bed * (.094f + .128f * g((u - .62f) / .31f)) - .196f * groove + .134f * rim;
                float blanch = g((u - .4f) / .24f) * g(v / .61f);
                pink += V(.017, .061, .061) * blanch;
                pink += V(.009, .012, .012) * sinf(v * 16.f + u * .65f);
                if (right && f.p.y < -10) {
                    // A trace of the green wax left on the child's thumbnail.
                    float pigment = g((u + .6f * v + .1f) / .106f) * g((v + .79f) / .28f);
                    pink = mix(pink, V(.22, .355, .145), pigment * (.73f + .18f * sinf(62.f * v)));
                }
                pink += V(.034, .037, .05) * g((u - .05f) / .56f) * g((v - .25f) / .27f);
                color = mix(color, pink, bed) * (1.f - .178f * groove + .045f * rim);
                if (!right) {
                    V blot = p - V(4.8, -2, 8.4);
                    color = mix(color, V(.39, .49, .16),
                                g(blot.x / 1.3f) * g(blot.y / 2.3f) * g(blot.z / 1.5f) * .66f);
                }
                p += f.n * lip;
                V inside = unit(f.n + (.51f * y + .021f * sinf(v * 15)) * cross(f.a, f.n) +
                                .33f * x * f.a);
                V outward = unit(f.a * u + cross(f.a, f.n) * v);
                inside += outward * (.36f * g((d - .94f) / .16f));
                n = unit(mix(n, inside, bed * .73f));
                return {p, n, color, bed > .5f ? 2 : 1};
            }
        }
        // Soft flush over the knuckles. Slightly hollow spots just
        // behind the raised joints catch the light as the grip rocks.
        if (right) {
            for (V pt :
                 {V(44, -7, 47), V(52, -23, 40), V(34, -29, 31), V(38, -20, 34), V(60, -18, 39)}) {
                V q = p - pt;
                float spot = g(q.x / 3.6f) * g(q.y / 3.2f) * g(q.z / 5.8f);
                indent += .66f * spot;
                slope -= V(q.x, q.y, q.z * .65f) * (.112f * spot);
                dye += .22f * spot;
            }
        }
        if (right) {
            // Slender changes in skin relief on the back of the hand,
            // from the extensor tendons below the loose skin.
            V U = unit(V(.74, -.67, -.21)), W = unit(V(.59, .78, -.03));
            V q = p - V(43, -8, 47);
            float x = dot(q, U), y = dot(q, W);
            float back =
                smooth(.23f, .84f, n.z) * smooth(32, 43, p.z + .37f * x) * g((x - 16) / 23);
            for (int i : {-1, 0, 1}) {
                float center = i * (9.8f - .112f * x) + .45f * sinf(.23f * x + i) - 2.f;
                float d = y - center;
                float k = back * g(d / 3.4f);
                indent -= .62f * k;
                slope += W * (d * .135f * k);
                color += V(.018, .011, .006) * k;
            }
            float vein = g((y + .205f * x - 2.34f * sinf(x * .27f) - 1.52f) / 1.55f) * back;
            color = mix(color, V(.479, .514, .453), .173f * vein);
            float creases = (p.x - 72) * .85f - .51f * (p.y + 23) - 1.3f * sinf(.31f * p.z);
            float wrist = g((p.x - 72) / 13.f) * g((p.y + 25) / 12) * g((p.z - 36) / 9.4f);
            ao += wrist * .127f * (g(creases / .42f) + .79f * g((creases + 2.3f) / .58f));
        }
        // Warm transitions around the nail folds and a little translucent
        // colour on the sides, without turning the whole knuckle red.
        color = mix(color, V(.964, .493, .372), sat(dye));
        color += V(.023, .008, .004) * (1.f - fabsf(n.z)) * smooth(37, 22, p.z);
        float stipple = sinf(p.y * 1.3f + p.z * .4f) * sinf(p.x * 2.1f - p.z);
        if (right) {
            V fingertip = p - V(6, -5.02f, 20.96f);
            float umber = g((fingertip.x + fingertip.z * .47f) / 1.12f) * g(fingertip.y / 2.5f) *
                          g(fingertip.z / 2.4f);
            color = mix(color, V(.377f, .178f, .083f), umber * (.51f + .21f * stipple));
        }
        float mottled = cosf(p.x * .6f + p.z * .25f) * sinf(p.y * .82f - .39f * p.z);
        color += V(.006, .017, .019) * mottled;
        slope += V(sinf(p.y * 3 + p.z), cosf(p.z * 3 - p.x), sinf(p.x * 4)) * .024f;
        color += V(.008, .009, .012) * stipple;
        // Transfer from the grass the child drew before the shot.
        if (!right) {
            V q = p - V(2, -8.3, 8.3);
            float daub = g((q.x - .19f * q.y) / 1.27f) * g(q.y / 2.86f) * g(q.z / 2.2f);
            color = mix(color, V(.18, .45, .05), daub * (.51f + .26f * sinf(8 * q.x + q.y)));
        }
        if (right) {
            float gap = std::max(len(p - rod * dot(p, rod)) - 4.33f, dot(p, rod) - 42.91f);
            ao += .31f * g(gap / 1.75f);
            V q = p - V(7, -17.7, 18);
            float smudge = g(q.x / 2) * g(q.y / 2.63f) * g(q.z / 1.39f) *
                           (.48f + .28f * sinf(9 * p.x + 8 * p.y));
            color = mix(color, V(.38, .24, .12), smudge);
        }
        ao += .18f * g(p.z / 2.3f) + .035f * (1.f - n.z);
        return {p - n * indent, unit(n + slope), color * (1 - sat(ao)), 1};
    }
    template <class Move> void draw(Mesh &m, Move move) const {
        auto live = skin;
        for (auto &v : live)
            v.p = move(v.p);
        std::vector<V> normals;
        surfaceNormals(live, normals);
        for (int i = 0; i < live.size(); i++) {
            V a = reference[i], b = normals[i], axis = cross(a, b);
            float agreement = dot(a, b);
            if (agreement < .18f)
                continue;
            V n = live[i].n;
            live[i].n = unit(n + cross(axis, n) + cross(axis, cross(axis, n)) / (1 + agreement));
        }
        auto add = [&](Part a, Part b, Part c) {
            m.face(a.p, b.p, c.p, a.n, b.n, c.n, a.c, b.c, c.c, (a.m + b.m + c.m) > 4 ? 2 : 1);
        };
        for (auto ids : cells) {
            auto a = live[ids[0]], b = live[ids[1]], c = live[ids[2]], d = live[ids[3]];
            add(a, b, c);
            add(a, c, d);
        }
    }
};
V yaw(V q, float angle) {
    float c = cosf(angle), s = sinf(angle);
    return {q.x * c - q.y * s, q.x * s + q.y * c, q.z};
}
struct Strip {
    Mesh &m;
    int mat;
    Part last[512], left, upper;
    void add(int i, int j, V p, V n, V c) {
        if (i && j) {
            Part a = upper, b = last[j], d = left;
            m.face(a.p, b.p, p, a.n, b.n, n, a.c, b.c, c, mat);
            m.face(a.p, p, d.p, a.n, n, d.n, a.c, c, d.c, mat);
        }
        if (i)
            upper = last[j];
        last[j] = left = {p, n, c, mat};
    }
};
void pencil(Mesh &m, V tip, float angle, float spin) {
    V z = yaw(rod, angle), x = unit(cross(V(0, 0, 1), z)), y = cross(z, x);
    auto radial = [&](float a) { return x * cosf(a + spin) + y * sinf(a + spin); };
    Strip skin{m, 4};
    V brown(.39, .173, .084), edge(.58, .293, .158), gold(.945, .752, .421);
    // A worn slant on the writing end, with the lowest point always
    // riding the paper. Grain and chips stay in pencil coordinates.
    const float heights[] = {0,   .52, 1,  1.75, 3.1,   5.65, 6.8, 7.4,
                             8.4, 10,  39, 41.8, 42.65, 43,   43};
    const float radii[] = {0,    .87, 1.29, 1.65, 2.27, 3.29, 3.74, 4.02,
                           4.15, 4.2, 4.2,  4.2,  4.13, 3.82, 0};
    for (int i = 0; i < 15; ++i)
        for (int j = 0; j <= 80; ++j) {
            float a = j * tau / 80, u = heights[i], r = radii[i];
            float flake =
                .046f * sinf(13 * a) + .027f * sinf(29 * a + i * .56f) + .029f * sinf(7 * a + i);
            float dent = -.35f * g((a - 3.92f) * 5) * g((u - 7) * .6f);
            V n = radial(a);
            V p = z * u + n * (r + (r > 0 ? (flake + dent) : 0));
            p.z = std::max(0.f, p.z);
            float taper =
                (radii[std::min(14, i + 1)] - radii[std::max(0, i - 1)]) /
                std::max(.02f, heights[std::min(14, i + 1)] - heights[std::max(0, i - 1)]);
            V col = mix(brown, edge, .35f + .15f * sinf(7 * a) + flake + dent);
            float wear = g((u - 3.2f) / 3.5f);
            float cut = sinf(21 * a + u * .37f) * cosf(31 * a);
            col += V(.093, .066, .038) * wear * (.56f + cut);
            if (i < 10)
                n = unit(n + radial(a + tau * .25f) * (.058f * cut + .042f * sinf(a * 9)));
            if (i == 13 || i == 14) {
                n = z;
                V streak = p - rod * u;
                float scratch = sinf(streak.x * 4.41f + streak.y * 6.42f);
                col = mix(brown, edge, i == 14 ? .43f : .21f) * (.96f + .061f * scratch);
                taper = 0.f;
            }
            skin.add(i, j, tip + p, unit(n - z * taper), col);
        }
    // Fibrous jacket, torn hem and two printed fine rules.
    Strip wrap{m, 5};
    float rows[] = {0,   .001, .016, .045, .059, .073, .092, .115, .20, .30, .4,   .55,
                    .68, .79,  .81,  .83,  .85,  .866, .88,  .90,  .95, .97, .995, 1};
    for (int i = 0; i < 24; ++i)
        for (int j = 0; j <= 144; ++j) {
            float a = j * tau / 144, u = rows[i];
            float tooth =
                .25f * sinf(a * 36) + .18f * sinf(a * 47) + .46f * sinf(7 * a) + .24f * sinf(2 * a);
            float tear = 1.36f * sinf(a * 3) + 4.1f * g((a - 2.5f) * 3.4f) + tooth * .64f;
            float d = 9.62f + 28.9f * u + tear * expf(-u * 6) + tooth * .26f * sq(u);
            V dark(.255, .129, .107), rust(.792, .384, .192);
            V c = i < 2 || i > 21                          ? V(.935, .762, .516)
                  : i == 4 || i == 6 || i == 15 || i == 17 ? dark
                  : i == 5 || i == 16                      ? gold
                                                           : rust;
            float rub =
                (.55f + .45f * sinf(a * 23 + i * .5f)) * g((a - 3.f) * 1.8f) * g((u - .76f) * 10);
            c = mix(c, gold, rub * .7f);
            float seam = g((a - 3.27f + .062f * u) * 21);
            c *= 1 - .28f * seam;
            c = mix(c, V(.958f, .76f, .55f), .77f * g((a - 3.19f + .062f * u) * 28));
            float r =
                (i == 0 || i == 23 ? 4.14f : 4.35f) + .18f * g((a - 2.6f) * 5) * expf(-u * 24);
            V n = radial(a);
            wrap.add(i, j, tip + z * d + n * r, n, c * (1 + tooth * .048f));
        }
}
void jumper(Mesh &m, V wrist, V axis, float twist) {
    V Z(0, 0, 1), X = unit(cross(Z, axis)), Y = cross(axis, X);
    auto radial = [&](float a) { return X * cosf(a) + Y * sinf(a); };
    V teal(.118, .321, .357), peacock(.16, .435, .453), ivory(.926, .822, .624),
        ochre(.85, .48, .192);
    auto shade = [&](float u) {
        return u < 1    ? teal * .66f
               : u < 4  ? peacock
               : u < 8  ? teal
               : u < 10 ? ivory
               : u < 12 ? ochre
               : u < 14 ? ivory
               : u < 25 ? teal
                        : peacock;
    };
    auto center = [&](float u) { return wrist + axis * u + V(0, 0, 1) * smooth(1, 39, u) * 7; };
    auto radius = [&](float u, float a) {
        // The top folds over the gathered seam. Two diagonal creases
        // disappear around the arm at different positions.
        float side = 1.f - cosf(a - 1.78f);
        float joinLine = u - 24.7f - 1.5f * cosf(a * 3 + twist);
        float roll = 2.6f * g((joinLine - 6) / 4) - 1.07f * g(joinLine / 2.5f);
        float pleatA = (u - 44 - 11 * sinf(a + .59f * twist) - 3 * sinf(a * 3.0f)) * .19f;
        float pleatB = (u - 68 + 13 * sinf(a * 2 - .47f * twist)) * .18f;
        float drape = 2.56f * cosf(3 * a + .043f * u) + 1.2f * sinf(5 * a - .035f * u + twist);
        float pleats =
            (-4.95f * g(pleatA) + 1.61f * g((pleatA - .94f) * .88f)) * (1 - .28f * side) +
            (-3.6f * g(pleatB) + 1.38f * g((pleatB + .95f) * .78f));
        float gather = 1.14f * sinf(9 * a + .074f * u + twist) * g((u - 31) / 14.4f);
        return 20.52f + 1.27f * g((u - 2.6f) / 2.2f) + .47f * sinf(3 * a + u * .13f) + roll +
               smooth(22, 34, u) * (6.7f + drape + pleats + gather);
    };
    auto clamp = [](V p) {
        p.z = .18f + .5f * (p.z + sqrtf(p.z * p.z + 2));
        return p;
    };
    Strip cuff{m, 3};
    for (int i = 0; i <= 85; ++i)
        for (int j = 0; j <= 144; ++j) {
            float a = tau * j / 144, u = i < 42 ? std::max(0.f, i * .625f - 1.25f)
                                                : 25 + (i - 42) * 1.97f + std::max(0, i - 71) * 6.f;
            float rib = 36 * a + .39f * sinf(4 * a + u * .24f) + u * .081f;
            float wave = sinf(rib);
            float marl = sinf(a * 61 + u * .96f) * cosf(a * 35 - u * 1.43f);
            float r = radius(u, a) + (.42f - .23f * smooth(24, 33, u)) * wave + .113f * marl;
            if (i < 2)
                r = i ? 18.2f : 14.6f;
            V n = radial(a);
            V p = center(u) + n * r + axis * (1.2f * sinf(a * 4 + twist) + .45f * cosf(7 * a));
            float slope = (radius(u + .1f, a) - radius(u - .1f, a)) * 5.f;
            float crossSlope = (radius(u, a + .012f) - radius(u, a - .012f)) / (.024f * r);
            float ridge = (.45f - .28f * smooth(24, 33, u)) * cosf(rib);
            n = unit(n - axis * (i < 3 ? 1.4f : slope) -
                     radial(a + tau / 4) * (crossSlope + ridge + .067f * marl));
            cuff.add(i, j, clamp(p), n,
                     shade(u) * (.953f + .071f * wave + .097f * marl - .19f * g((u - 25) / 2.2f)));
        }
    // Picked V stitches in the folded rib. A few pulled loops fray
    // along the top, where they catch the window.
    for (int j = 0; j < 36; ++j) {
        float a = (j + .25f) * tau / 36;
        auto p = [&](float u, float v, float depth) {
            float b = a + v / 21 - .0022f * u;
            return clamp(center(u) + axis * (1.2f * sinf(b * 4 + twist) + .45f * cosf(7 * b)) +
                         radial(b) * (radius(u, b) + depth));
        };
        if (sinf(a) < -.26f)
            continue;
        // Short nap standing proud of the rib. The fine ends soften its
        // silhouette, especially against the wood and warm page.
        for (int k = 0; k < 18; k++) {
            float seed = j * 14.31f + k * 17.29f;
            float d = 1.47f + k * 1.39f + .57f * sinf(seed), v = 1.67f * cosf(seed * 2.31f);
            V c = shade(d) * (.95f + .27f * cosf(seed + 2.3f));
            V root = p(d, v, .24f);
            V end =
                p(d + .56f * sinf(seed), v + .86f * cosf(seed), .94f + .53f * sinf(seed * 1.68f));
            m.tube(root, end, .075f, .024f, c, 3, 3);
        }
        for (int k = 0; k < 11; k++) {
            float d = 1.6f + k * 2.17f;
            V c = shade(d + .8f) * (1.f + .12f * sinf(17 * j + k * 22.f));
            for (int side : {-1, 1}) {
                V a0 = p(d, 0, .36f), a1 = p(d + 1.34f, .62f * side, .66f),
                  a2 = p(d + 2.52f, 1.1f * side, .41f);
                m.tube(a0, a1, .34f, .47f, c, 3, 5);
                m.tube(a1, a2, .47f, .31f, c, 3, 5);
            }
        }
        for (int k = 0; k < 5; k++) {
            float u = .53f + .24f * k, v = sinf(k * 3 + j) * 1.8f,
                  b = .75f + .58f * sinf(j * 13 + k * 4);
            if (j == 8 && k == 2) {
                // A single pulled loop in profile.
                V first = p(.6f, 0, .2f);
                for (int l = 1; l <= 19; ++l) {
                    float f = l / 19.f;
                    V next = p(.6f - 4.65f * sinf(tau * f * .5f), v - 1.5f * sinf(tau * f),
                               .42f + 3.9f * sinf(tau * .5f * f));
                    m.tube(first, next, .139f, .139f, peacock, 3, 6);
                    first = next;
                }
            }
            V root = p(u, v, .3);
            V mid = p(u - b, v + .35f, .88f + b * .8f);
            m.tube(root, mid, .063f, .043f, peacock, 3, 3);
            m.tube(mid, p(u - 2 * b, v - .31f, 1.24f + b), .04f, .013f, peacock, 3, 3);
        }
    }
}
// Low frequency elbow path sampled at quarter seconds. The tip is
// prescribed by contact. Large sweeps carry the arm, while rapid zigzags
// pivot around the wrist and bend the index instead of shaking the sleeve.
V drift(float t) {
    static const float path[][2] = {
        {-10, 21}, {10, 17},  {7, 6},    {-18, 5},  {-21, -7}, {-19, -17}, {-13, -11}, {-2, -14},
        {16, -14}, {22, -11}, {26, -7},  {18, 7},   {-1, 11},  {-16, 17},  {-31, 27},  {-31, 20},
        {-32, 24}, {-42, 28}, {-37, 34}, {-30, 39}, {-37, 48}, {-43, 61},  {-39, 60},  {-29, 56},
        {-18, 66}, {-8, 64},  {11, 31},  {37, -13}, {51, -15}, {50, 13},   {38, 35},   {36, 34},
        {54, 12},  {64, -17}, {61, -5},  {70, 20},  {80, 35},  {82, 44},   {81, 42},   {80, 38},
        {79, 34},  {76, 29},  {67, 23},  {61, 29},  {66, 42},  {66, 47},   {63, 54},   {60, 60},
        {63, 59},  {67, 57},  {60, 44},  {51, 49},  {43, 59},  {45, 62},   {50, 63},   {58, 49},
        {70, 22},  {81, 0},   {86, -10}, {87, -12}};
    int i = int(t * 4);
    auto at = [&](int j) {
        auto a = path[std::max(0, std::min(59, j))];
        return V(a[0], a[1], 0);
    };
    float u = t * 4 - i;
    V p = at(i - 1), q = at(i), r = at(i + 1), s = at(i + 2);
    return q + (r - p) * (.5f * u) + (p * 2 - q * 5 + r * 4 - s) * (.5f * u * u) +
           (q * 3 - p - r * 3 + s) * (.5f * u * u * u);
}
// The barrel is rigid in the pinch. Motion travels up the fingers and
// dissipates before it reaches the cuff, which follows the forearm.
struct Grip {
    float t, load, arc, squeeze, bend, shift, wristArc, slide, rot, raise;
    V tip, follow;
    Grip(float time, V contact, float weight) : t(time), load(weight), tip(contact) {
        V arm = drift(t), delta = tip - arm;
        float release = smooth(13.38f, 14.4f, t);
        float pause = smooth(9.12f, 9.43f, t) - smooth(10.01f, 10.27f, t);
        float roll = .08f * pause - .085f * release;
        rot = .278f * tanhf((delta.y + .16f * delta.x) * .039f);
        // Most of a 30 mm side-to-side flick is elbow travel and rotation.
        // Share the remaining excursion between wrist and MCP extension.
        follow = V(-4.12f * tanhf(delta.x * .064f), -8.36f * tanhf(delta.y * .046f), 0);
        squeeze = tanhf((delta.x - .31f * delta.y) * .069f);
        arc = .456f - .0019f * arm.y - .00069f * arm.x + .036f * sinf(t * 3.f) +
              .082f * smooth(6.25, 9.2, t) + roll - rot;
        wristArc = arc - .348f + .035f * sinf(5.7f * t) - .0007f * arm.x + .64f * rot;
        shift = .32f * sinf(4.2f * t) + .96f * release;
        slide = 6.04f + .37f * sinf(t * 4.55f) - .52f * load + 1.25f * release + .98f * pause +
                .47f * smooth(6.35f, 6.65f, t);
        bend = .68f * load + .17f * sinf(t * 6.28f);
        raise = std::min(12.f, std::max(0.f, contact.z - 1.f));
    }
    V move(V p) const {
        float k = smooth(25, 82, p.x);
        // The barrel rises clear before the side of the hand follows.
        p.z += k * (shift - .69f * raise) * smooth(2, 16, p.z);
        float tense = g((p.x - 22) / 13.f) * smooth(23, 38, p.z) * smooth(-10, 2, p.y);
        p.z += tense * (2.21f * squeeze - 1.43f * bend);
        // The index yields at its distal joint. The thumb rolls around the
        // shaft in opposition and settles as the child leans on a stroke.
        float thumb = smooth(-8, -17, p.y) * smooth(37, 19, p.x) * smooth(8, 17, p.z);
        float finger = smooth(-6, 2, p.y) * smooth(19, 9, p.x) * smooth(11, 20, p.z);
        float rock =
            (thumb + .56f * finger) * (.044f * squeeze - .037f * load + .029f * sinf(t * 2.4f));
        p += cross(rod, p) * rock;
        p += rod * (.62f * thumb * squeeze - .51f * finger * bend);
        float tuck = smooth(19, 8, p.z) * g((p.x - 29) / 11.f) * smooth(2, -8, p.y);
        p.y -= tuck * (1.38f * bend + .89f * squeeze);
        p.z += tuck * (1 - load) * .51f;
        p.y += tense * (.92f * squeeze + .44f * (1 - load));
        p.x += tense * .81f * squeeze;
        // The pads spread against the jacket when pressure builds.
        float u = dot(p, rod);
        V radial = p - rod * u;
        float gap = len(radial) - 4.37f;
        float pinch = g((u - 19) / 10) * g((gap - 3.5f) / 3.5f) * smooth(.1f, 1.f, gap);
        p -= unit(radial) * (.49f * load * pinch);
        p += rod * slide * (1 - smooth(23, 43, u));
        p.x -= 5.8f * squeeze * smooth(17, 60, p.x);
        p.y += 1.6f * squeeze * k;
        V axis(26, -10, 23);
        V w = yaw(p - axis, wristArc) + yaw(axis, arc);
        V r = mix(yaw(p, arc), w, smooth(27, 62, p.x)) + follow * k;
        // Respect the paper jacket even as the metacarpals rotate around
        // the grip. Soften only the last quarter-millimetre of the pad.
        if (p.x < 36) {
            V axis = yaw(rod, arc);
            float s = dot(r, axis);
            V offset = r - axis * s;
            float gap = len(offset) - 4.361f;
            if (s > 7 && s < 45 && gap < .37f) {
                float limit = smooth(7, 9, s) * smooth(45, 43, s);
                r += unit(offset) * (.5f * (sqrtf(gap * gap + .0025f) - gap) * limit);
            }
        }
        return tip + r;
    }
    V wrist() const { return move({78, -30, 21}); }
};
} // namespace drawing
void gripAxes(float t, V tip, float pressure, V &shaft, V &wrist) {
    drawing::Grip pose(t, tip, pressure);
    shaft = drawing::yaw(drawing::rod, pose.arc);
    wrist = pose.wrist();
}
void hands(Mesh &m, float t, V tip, V pin, float pressure) {
    using namespace drawing;
    if (t < 18.f && tip.x < 210) {
        static Hand grip(true);
        Grip pose(t, tip, pressure);
        grip.draw(m, [&](V p) { return pose.move(p); });
        pencil(m, tip, pose.arc, .108f * sinf(3.2f * t));
        jumper(m, pose.wrist(), yaw(unit(V(.785, -.62, 0)), pose.wristArc),
               .25f * sinf(t * 1.7f) - .2f * pose.rot);
    }
    if (t < 17.f && pin.y > -170) {
        static Hand support(false);
        pin += V(-59, -45, 5) * smooth(14.2, 15.7, t);
        float relax = smooth(9, 10, t) - smooth(10, 11, t) + smooth(13.7, 15, t);
        float arc = .035f * sinf(t * 1.5f) + .08f * relax;
        auto move = [&](V p) {
            float w = smooth(-10, -44, p.x);
            p.z += smooth(7, 20, p.z) * (.45f * sinf(t * 2.2f) - .4f * pressure);
            float squash = g(p.x / 8.f) * g(p.y / 8.f) * pressure;
            p.x *= 1 + .056f * squash;
            p.z *= 1 - .037f * squash;
            float settle = 1.f - smooth(13.15f, 14.25f, t);
            float middle = g((p.x + 17) / 7.6f) * smooth(-17, 13, p.y);
            float ring = g((p.x + 37) / 7.3f) * smooth(-15, 13, p.y);
            float curl = (g((t - 3.72f) / .53f) + 1.21f * g((t - 9.49f) / .42f)) * middle +
                         (g((t - 3.86f) / .51f) + 1.05f * g((t - 9.68f) / .44f)) * ring;
            p.z += w * (smooth(-12, 12, p.y) * (1.5f * relax + .35f * (1 + sinf(t * 4.f))) +
                        1.6f * curl * settle);
            p.y -= 1.08f * curl * settle;
            return pin + yaw(p, arc);
        };
        support.draw(m, move);
        jumper(m, move({-62, -70, 18}), yaw(unit(V(-.59, -.81, 0)), arc), .1f * sinf(t));
    }
}
