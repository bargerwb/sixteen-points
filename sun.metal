#include <metal_stdlib>
using namespace metal;
typedef float3 F;
struct Lens {
    packed_float3 target;
    float width, angle, distance, t, focus, yaw, iris, anchorX, anchorY;
};
struct Vertex {
    packed_float3 p, n, c;
    float mat;
};
struct Inter {
    float4 pos [[position]];
    F p, n, c;
    float m, d;
#ifdef MESH_VIEW
    F bary;
#endif
};
struct Output {
    float4 col [[color(0)]], aux [[color(1)]];
};
constant F L = F(-.552, .451, .702), X = F(.632, .775, 0), Y = F(-.544, .444, -.713);
F project(F p) { return F(dot(p, X) / 300, dot(p, Y) / 300, .55 - dot(p, L) / 650); }
vertex float4 sun(uint i [[vertex_id]], device const Vertex *v [[buffer(0)]],
                  constant Lens &l [[buffer(1)]]) {
    Vertex a = v[i];
    F p = a.p;
    if (a.mat >= 30 || (a.mat >= 16 && a.mat <= 19) ||
        (a.mat >= 6 && a.mat < 12 && fract(a.mat) > .408) ||
        (l.t > 11.07 && (a.mat == 12 || a.mat == 13 || a.mat == 14 || a.mat == 15)))
        return float4(project(p).xy, 2, 1);
    return float4(project(p), 1);
}
vertex Inter camera(uint i [[vertex_id]], device const Vertex *v [[buffer(0)]],
                    constant Lens &l [[buffer(1)]]) {
    Vertex a = v[i];
    F p = a.p, r = p - F(l.target);
    r.xy = float2(r.x * cos(l.yaw) + r.y * sin(l.yaw), r.y * cos(l.yaw) - r.x * sin(l.yaw));
    float s = sin(l.angle), c = cos(l.angle), d = l.distance + r.y * s - r.z * c;
    float4 pos = float4(float2(r.x, r.y * c + r.z * s) * float2(2, 3.555556) * l.distance / l.width,
                        1.001 * d - 8, d);
#ifdef MESH_VIEW
    // The CPU submits independent triangles. Assign one basis vector per corner.
    F corner = F(i % 3 == 0, i % 3 == 1, i % 3 == 2);
    return {pos, p, a.n, a.c, a.mat, d, corner};
#else
    return {pos, p, a.n, a.c, a.mat, d};
#endif
}
float hash(float2 p) {
    float3 a = fract(float3(p.xyx) * float3(.1031, .1030, .0973));
    a += dot(a, a.yzx + 33.33);
    return fract((a.x + a.y) * a.z);
}
float noise(float2 p) {
    float2 a = floor(p), f = fract(p);
    f = f * f * (3 - 2 * f);
    return mix(mix(hash(a), hash(a + float2(1, 0)), f.x),
               mix(hash(a + float2(0, 1)), hash(a + 1), f.x), f.y);
}
float S(float a, float b, float x) {
    float t = saturate((x - a) / (b - a));
    return t * t * (3 - 2 * t);
}
float shadowAt(depth2d<float> sh, F p, F n) {
    constexpr sampler samp(coord::normalized, address::clamp_to_edge, filter::linear,
                           compare_func::less_equal);
    constexpr sampler point(coord::normalized, address::clamp_to_edge, filter::nearest);
    F q = project(p + n * .24);
    float2 uv = .5 + float2(.5, -.5) * q.xy;
    float diff = max(0.f, (q.z - sh.sample(point, uv)) * 650.f);
    float rad = min(6.2f, .18 + diff * .129);
    float sum = 0;
    float2 rot = float2(.73, .68);
    for (int j = 0; j < 24; j++) {
        rot = float2(-.73737 * rot.x - .67549 * rot.y, .67549 * rot.x - .73737 * rot.y);
        sum += sh.sample_compare(samp, uv + rot * sqrt((j + .5) / 24.) * rad / 600., q.z - .00036);
    }
    return sum / 24.;
}
fragment Output shade(Inter a [[stage_in]], depth2d<float> sh [[texture(0)]],
                      constant Lens &l [[buffer(1)]]) {
    F p = a.p, n = normalize(a.n), c = a.c;
    int m = int(a.m + .5);
    bool deer = m >= 6 && m <= 11;
    // The transition chooses one set per pixel. The drawn set has its own
    // meshes and palette. It never reads the shaded frame of the kitchen.
    float2 screen;
    F rel = p - F(l.target);
    rel.xy =
        float2(rel.x * cos(l.yaw) + rel.y * sin(l.yaw), rel.y * cos(l.yaw) - rel.x * sin(l.yaw));
    screen =
        float2(rel.x, rel.y * cos(l.angle) + rel.z * sin(l.angle)) * l.distance / (a.d * l.width);
    float2 local = screen - float2(l.anchorX, l.anchorY);
    float inkDistance = length(local * float2(1., .87));
    float border =
        inkDistance +
        S(.0, .13, inkDistance) *
            (.021 * sin(18. * local.x + 9. * local.y) + .022 * (noise(local * 31.) - .5) +
             .051 * (noise(float2(local.x * 24., (local.y + local.x * .38) * 93.)) - .5) +
             .013 * (noise(local * 277.) - .5));
    bool page = m >= 30;
    if (!deer && m != 14 && m != 15) {
        float alongGrip = S(.0, .19, local.x) * S(.205, .085, abs(local.y));
        // Broad, irregular strokes race along each fork from the same point of touch.
        float edge = local.y + local.x * .26 + .043 * sin(local.x * 17. + .7);
        float reach = S(.11, .36, inkDistance);
        float run = powr(.5 + .5 * cos(edge * 69. + 1.9 * noise(local * 18.)), 3.);
        border -= reach * (.042 * run + .075 * noise(float2(edge * 8., inkDistance * 3.1)));
        border += .034 * reach * sin(29. * edge + local.x * 4.);
        bool newSet = (l.t - 11.25) * .391 > border * (1. - .58 * alongGrip);
        if (newSet != page)
            discard_fragment();
    }
    if (deer && fract(a.m) > .408)
        discard_fragment();
#ifdef MESH_VIEW
    // Distances to the three edges in screen pixels, including the diagonal.
    // Fine triangles fade to clay as the line width approaches the face width.
    F fw = max(fwidth(a.bary), F(.00001));
    F dist = a.bary / fw;
    float edge = (1 - smoothstep(.08, .68, min3(dist.x, dist.y, dist.z))) *
                 (1 - smoothstep(.22, 1.05, min3(fw.x, fw.y, fw.z)));
#ifdef PRISM
    // A second mesh palette. Two waves of light spread from actual contacts.
    // Both fill and edges belong to the same triangles as the shaded cut.
    F mint = F(.23, 1., .91), coral = F(1., .225, .30), lemon = F(1., .89, .32);
    F blue = F(.18, .37, .98), iris = F(.69, .29, .98);
    float lit = saturate(.28 + .72 * dot(n, L));
    float vis = shadowAt(sh, p, n);
    float meshRim = powr(saturate(1. - abs(dot(n, F(0., -sin(l.angle), cos(l.angle))))), 2.);
    float t = l.t;
    float fromFinger = distance(p, F(-61., -38., 37.));
    float transfer = t - 13.80 - fromFinger / 92.;
    float twig = t - 18.46 - distance(p, F(-110., -26., 4.)) / 147.;
    F tint = iris;
    F line = mint;
    float amount = .68;
    float glow = .0;
    if (deer) {
        float changed = S(-.05, .24, transfer);
        tint = mix(coral, mint, changed);
        line = mix(lemon, F(.45, .91, 1.), changed);
        amount = .52;
        glow = .18 + .55 * S(.34, 0., abs(transfer));
        if (m == 8) tint *= .22;
        if (m == 9) tint = mix(tint, lemon, .37);
    } else if (page) {
        // Distinguish overlapping stroke planes by depth, pigment and height.
        float ink = dot(c, F(.33,.54,.13));
        float warm = S(.23,.67,c.r - c.b);
        float far = S(127., 200., p.y);
        float night = S(-.1, .9, twig);
        tint = mix(F(.085,.035,.24), F(.22,.14,.58), ink);
        tint = mix(tint, F(.08,.49,.73), night * ink);
        line = mix(iris, mint, night);
        amount = mix(.33,.21,far);
        if (m == 33 || m == 34) {
            tint *= .67;
            amount = .21;
        } else if (far > .5) {
            tint *= .72;
            glow = .12 + .15 * warm;
            line = mix(line, coral, warm);
        } else if (p.z > 1.) {
            tint = mix(iris, coral, warm);
            line = mix(F(.92,.69,1.), lemon, warm);
            glow = .15;
            amount = .48;
            if (p.x < -103. && t > 18. && c.r > .83 && c.b < .54) {
                tint = lemon;
                glow = .66;
            }
        }
        glow += .45 * S(.18, 0., abs(transfer)) + .37 * S(.17, 0., abs(twig));
    } else if (m == 14 || m == 15 || m == 4 || m == 5) {
        tint = coral;
        line = lemon;
        glow = .32;
    } else if (m == 12 || m == 13) {
        tint = m == 13 ? F(.094,.055,.31) : F(.06,.025,.15);
        line = F(.45,.37,1.);
        amount = .31;
    } else {
        tint = mix(blue, iris, S(.12, -.24, screen.y));
        line = mix(mint, F(.73,.81,1.), S(.12,-.24,screen.y));
    }
    F bed = F(.022,.012,.075) + tint * ((.07 + .46 * lit) * (.39 + .61 * vis) + glow);
    F mesh = bed + line * (edge * amount + (page ? .0 : .22 * meshRim));
    F excess = max(mesh - .78, F(0));
    mesh += .22 * (1. - exp(-4.55 * excess)) - excess;
    return {float4(mesh, a.d), float4(n, 0)};
#else
    F under = deer ? F(.93, .55, .23) : m == 14 || m == 15 ? F(.99, .70, .32) :
              page ? F(.11, .29, .40) : F(.35, .66, .72);
    float diffuse = .32 + .68 * saturate(dot(n, L));
    float occlusion = .52 + .48 * shadowAt(sh, p, n);
    F clay = under * diffuse * occlusion + F(.03, .05, .095);
    F wire = deer ? F(1, .90, .60) : F(.52, .92, .96);
    return {float4(mix(clay, wire, edge * (page ? .28 : .61)), a.d), float4(n, 0)};
#endif
#endif
    float meet = exp(-pow(abs((l.t - 13.875) * 8.), 2.)) *
                 exp(-dot(p - F(-61., -38., 37.), p - F(-61., -38., 37.)) * .0095);
    if (page) {
        // Work in drawing coordinates. Pigment has a second lip and a dry edge.
        float2 tooth = p.xy + float2(.27, 1.19) * p.z;
        float coarse = noise(tooth * 3.77), fiber = noise(tooth * float2(2.1, 10.1));
        float fine = noise(tooth * 8.45);
        float grain = coarse * .59 + fine * .48 + fiber * .41;
        if ((m == 31 && grain < .34) || (m == 32 && grain < .58) || (m == 34 && grain < .49))
            discard_fragment();
        F pigment = c;
        if (m == 31 || m == 32 || m == 34) {
            float strength = S(.31, .77, grain) * (m == 32 ? .79 : m == 34 ? .6 : .97);
            pigment = mix(F(1, .916, .74), c, strength);
        }
        if (m == 33 || m == 34) {
            float shad = 1. - shadowAt(sh, p, F(0, 0, 1));
            float2 pt = (p.xy - float2(-88, -30)) / float2(36, 11);
            float contact = exp(-dot(pt, pt)) * S(15.19, 15.79, l.t);
            for (int j = 0; j < 4; j++) {
                float2 foot = float2(j == 0   ? -108
                                     : j == 1 ? -100
                                     : j == 2 ? -61
                                              : -71,
                                     j % 2 == 0 ? -36.2 : -25.8);
                float2 v = (p.xy - foot) / float2(4.1, 3.5);
                contact +=
                    1.68 * exp(-dot(v, v)) * S(j < 2 ? 15.51 : 15.73, j < 2 ? 15.64 : 15.84, l.t);
            }
            float scrib = noise(float2(p.x * .13, (p.y + .19 * p.x) * 1.27));
            pigment = mix(pigment, F(.314, .193, .417),
                          saturate((shad * .64 + contact * .31) * (.68 + .55 * scrib)));
        }
        // Oil pastel pits and lap marks remain stationary on the drawn set.
        float chalk = noise(tooth * float2(.38, 2.67) + .61 * noise(tooth * .04));
        float nap = noise(tooth * .74) * .18 + .31 * chalk + .51 * coarse;
        float luma = dot(pigment, F(.28, .61, .11));
        pigment *= .946 + .144 * (grain - .64) + .16 * (nap - .45);
        pigment = mix(pigment, F(1, .915, .73), .2 * S(.28, .094, nap) * S(.96, .32, luma));
        if (m == 33 || m == 34) {
            float v = p.x * .78 + p.y * .48;
            float sun = .18 + .82 * S(104., 5., abs(v + 98. + 8 * sin(p.y * .053)));
            // A wash of violet slips under the twig as the leaves unfurl.
            float2 drift = (p.xy - float2(-155., 1.)) / float2(48., 52.);
            float glade = exp(-dot(drift, drift)) * S(17.21, 18.57, l.t);
            pigment = mix(pigment, F(.24, .21, .50), glade * .61 * (1.05 - .24 * chalk));
            float nearPaper = S(-58., -54., p.x) * S(83., 78., p.y);
            float cool = S(28., 84., p.y) * .54 + .4 * S(-29., -71., p.y);
            pigment =
                mix(pigment, F(.231, .239, .51), cool * (1. - nearPaper) * (.91 + .18 * chalk));
            pigment = mix(pigment, F(.98, .61, .32), .08 * (1. - nearPaper));
            pigment *= mix(F(.72, .736, .95), F(1.008, .986, .977), sun);
        }
        pigment += F(.205, .11, .014) * meet;
        F stem = (p - F(-140, -32, 9)) / F(7., 5., 4.);
        float seed = exp(-dot(stem, stem)) * exp(-pow(abs(l.t - 18.57) * 4.7, 2.));
        pigment += F(.55, .27, .04) * seed;
        return {float4(pigment, a.d), float4(n, 1)};
    }
    F eye = normalize(
        F(l.target) +
        l.distance * F(sin(l.yaw) * sin(l.angle), -cos(l.yaw) * sin(l.angle), cos(l.angle)) - p);
    if (dot(n, eye) < 0)
        n = -n;
    float2 uv = p.xy + float2(.31, .79) * p.z;
    float grain = noise(uv * 6.3) - .5, fuzz = noise(uv * 1.7) - .5;
    float shine = 0, rough = 28;
    if (m == 12) { // Maple
        float2 k = float2(p.x * .028, p.y * .22 + .72 * noise(p.xy * .026) +
                                          .32 * sin(p.x * .027 + p.y * .042));
        float r = noise(k * float2(.4, 1.8)) + .19 * noise(k * float2(1, 9));
        float seam = abs(fract((p.y + .18 * fuzz + 80) / 68.) - .5);
        float f = fract(r * 4 + k.y * .72);
        c = mix(F(.59, .296, .135), F(.94, .693, .414), r * .86 + .12 * noise(p.xy * .053));
        c *= .97 + .073 * grain + .036 * fuzz - .14 * S(.82, 1., f) - .35 * S(.012, .001, seam);
        float nick = noise(p.xy * float2(.16, 4.32));
        c += .086 * S(.78, .94, nick) - .15 * S(.08, .015, nick);
        shine = .11;
        rough = 12;
    }
    if (m == 13) {
        c *= 1 + .062 * grain + .023 * fuzz + .031 * (noise(uv * float2(3, 14)) - .5);
    }
    if (m == 1 || m == 2) {
        c *= 1 + .041 * grain + .024 * fuzz + .033 * (noise(uv * .37) - .5);
        shine = m == 2 ? .16 : .056;
    }
    if (m == 3) {
        float2 a = uv * 1.26;
        float v = sin(a.x * 6.28 + sin(a.y * 5.));
        c *= .965 + .105 * v + .125 * grain;
    }
    if (m == 4 || m == 5 || m == 9) {
        c *= 1 + .127 * grain + .073 * fuzz;
        shine = .05;
    }
    if (m == 6 || m == 7) {
        c *= 1 + .11 * grain;
        shine = .035;
    }
    if (m == 8) {
        shine = .64;
        rough = 110;
    }
    if (m == 14 || m == 15) { // pressed wax with a broken edge
        float v = noise(uv * 5.8) + .36 * noise(uv * 12.) + .21 * noise(uv * float2(1.5, 6));
        if (v < .29)
            discard_fragment();
        c = mix(F(1, .93, .77), c, S(.21, .72, v));
        c *= 1 + .15 * fuzz;
    }
    float nd = dot(n, L);
    float shadow = shadowAt(sh, p, n);
    // Sun slants through the November maple. Project the same light-space
    // pattern onto forearm, cloth, paper and table. Only the branches sway.
    float2 q = p.xy + float2(.786, -.642) * p.z;
    float wind = 2.7 * sin(.93 * l.t + .022 * q.y) + 1.62 * sin(1.92 * l.t + q.x * .041);
    float2 bq = q + float2(wind, .4 * wind);
    float veil = noise(bq * .024) + .39 * noise(bq * .067) + .11 * noise(bq * .135);
    float w = q.x + .48 * q.y + 9. * sin(l.t * .33);
    float fork = bq.x - .48 * bq.y + 5. * sin(bq.y * .063) + 54;
    float fork2 = bq.x + .8 * bq.y + 81. + 4 * sin(bq.y * .085);
    float network =
        (1. - .8 * S(4., 16., abs(fork)) * (1. - S(7., 21., abs(fork2))) * S(2., -21., q.y));
    network *= 1. - .84 * S(19., 2., abs(fork)) * (.6 + .37 * S(2., 56., q.y));
    float branch = S(.18, .83, veil) * .94 + .06;
    float window = mix(branch, 1., .6 * S(83., 11., abs(w - 4.))) * network;
    window *= .16 + .84 * S(9., 27., abs(w - 96.)) * (.2 + .8 * S(11., 36., abs(w + 96.)));
    window *= .32 + .68 * S(-99., -29., q.y + .13 * q.x);
    window = mix(window, 1., S(8.6, 11.9, l.t) * .77);
    float sunlit = shadow * window;
    float scatter = exp(-max(0.f, p.z) * .018);
    float bounce = .15 + .85 * saturate(.53 - .51 * n.z);
    float cool = .37 + .63 * saturate(n.z * .73 - n.x * .29 + n.y * .24 + .22);
    F sky = F(.124, .201, .395) * cool;
    F wood = F(.255, .112, .043) * bounce * scatter;
    F light = sky + wood + F(1.69, 1.04, .477) * sunlit * max(0.f, nd);
    float rim = powr(1. - saturate(dot(n, eye)), 3.f);
    if (m == 1 || m == 2) {
        // Low frequency red scattering beneath the skin and cool daylight in the nail.
        float wrap = S(-.57, .88, nd);
        light += F(.177, .093, .098) * (.55 + max(0.f, -nd)) + F(.112, .089, .13);
        light += F(.295, .11, .047) * wrap * (1. - sunlit) +
                 F(.54, .102, .024) * rim * (.31 + .69 * window);
        float pin = powr(saturate(dot(n, normalize(eye + L))), 18.);
        light *= .96 + .1 * n.z;
        c *= 1 + .031 * (noise(uv * float2(2, 6)) - .5) + .013 * pin;
    }
    if (deer) {
        float wrap = saturate(dot(n, F(.45, -.71, .49)));
        light +=
            F(.142, .14, .184) + F(.18, .093, .056) * wrap + F(.28, .117, .035) * S(.42, .97, n.z);
        light += F(.74, .46, .188) * powr(saturate(.51 + .49 * n.y), 3.f);
    }
    F shaded = c * c * light;
    shaded += F(1, .88, .69) * shine * powr(saturate(dot(n, normalize(eye + L))), rough) * sunlit;
    if (m == 8) {
        F r = reflect(-eye, n);
        shaded += F(.071, .122, .204) * S(.31, .94, r.z);
        shaded += F(.41, .36, .27) * S(.949, .995, dot(r, normalize(F(-.44, -.2, .81)))) *
                  S(.02, .087, abs(r.x + .49));
    }
    if (m == 1 || m == 2)
        shaded += F(.07, .095, .164) * rim * S(.42, .96, -n.x);
    if (m == 7 || m == 6 || m == 3)
        shaded += F(1., .47, .115) * (.22 + sunlit) * rim * max(.02f, nd + .54) * .77;
    if (m == 16) {
        float2 sky = p.xz;
        float lum = exp(-.000064 * dot(sky - float2(-222, 115), sky - float2(-222, 115)));
        float cloud = noise(sky * float2(.01, .057)) * .19 + noise(sky * .017) * .16;
        F skyColor = mix(F(1, .76, .57), F(.36, .69, .77), S(22, 185, p.z + cloud * 60));
        skyColor += cloud * .32 + F(.38, .21, .055) * lum;
        shaded = skyColor * skyColor;
    }
    if (m == 17 || m == 18 || m == 19)
        shaded = c * c * (.88 + .15 * nd);
    if (m == 20)
        shaded *= 1.43;
    if (m == 21)
        shaded = c * c * 1.35;
    if (m == 12) {
        float2 r = (p.xy - float2(-209, 71)) / float2(14, 10);
        shaded *= 1 - .64 * exp(-dot(r, r));
        float2 q = p.xy - float2(-153, -36);
        shaded *=
            1 - .55 * exp(-pow(abs(q.y - .34 * q.x - 1.) * .35, 2.) - pow(abs(q.x) * .073, 2.));
        float2 local = (p.xy - float2(-88, -30)) / float2(36, 10);
        float contact = exp(-dot(local, local)) * S(15.2, 15.9, l.t);
        shaded *= 1. - .52 * contact;
        for (int j = 0; j < 4; j++) {
            float2 f = float2(j == 0   ? -108
                              : j == 1 ? -100
                              : j == 2 ? -61
                                       : -71,
                              j % 2 == 0 ? -36.2 : -25.8);
            float2 v = (p.xy - f) / float2(4.1, 2.5);
            shaded *=
                1. - .72 * exp(-dot(v, v)) * S(j < 2 ? 15.51 : 15.73, j < 2 ? 15.64 : 15.84, l.t);
        }
        float cool = S(11., 14.5, l.t) * S(85., -70., p.y);
        shaded *= mix(F(1), F(1., .89, 1.09), cool);
    }
    F rgb = sqrt(max(shaded, F(0)));
    if (deer)
        rgb += F(.206, .083, .012) * meet;
    if (deer) {
        float forming = fract(a.m) / .42;
        if (m == 8)
            forming *= .11;
        rgb = mix(
            rgb,
            mix(F(.43, .163, .08), F(.85, .575, .304), S(.58, .82, noise(uv * float2(.46, 4.8)))),
            S(.08, .98, forming) * .86);
    }
    return {float4(rgb, a.d), float4(n, 0)};
}
kernel void finish(texture2d<float, access::sample> col [[texture(0)]],
                   texture2d<float, access::sample> aux [[texture(1)]],
                   texture2d<float, access::write> dst [[texture(2)]],
                   constant Lens &l [[buffer(0)]], uint2 i [[thread_position_in_grid]]) {
    constexpr sampler samp(coord::pixel, address::clamp_to_edge, filter::linear);
    float2 sz = float2(dst.get_width(), dst.get_height()), st = float2(i) + .5, uv = st / sz.x;
    float px = sz.x / 1440.;
    float4 a = aux.read(i);
    float wax = a.w;
    float2 pos = st;
    float4 center = col.sample(samp, pos);
    F rgb = center.rgb;
#ifdef MESH_VIEW
    dst.write(float4(rgb, 1.), i);
    return;
#endif
    float d = center.w, depth = d - l.distance - l.focus;
    float blur = px * clamp((abs(depth) - 5.) * l.distance / d * l.iris, 0., 20.) * (1 - .72 * wax);
    float occl = 0, norm = 1;
    F bloom = F(0);
    float2 rot = float2(.79, .61);
    for (int j = 0; j < 24; j++) {
        rot = float2(-.73737 * rot.x - .67549 * rot.y, .67549 * rot.x - .73737 * rot.y);
        float f = sqrt((j + .5) / 24.);
        float4 sample = col.sample(samp, pos + rot * blur * f);
        float wt = 1 - S(11., 72., abs(sample.w - d));
        rgb += sample.rgb * wt;
        norm += wt;
        float2 offset = rot * f * (j % 3 == 0 ? 4. : 31.) * px;
        float4 b = col.sample(samp, pos + offset);
        float dz = d - b.w;
        bloom += max(b.rgb - F(.83, .79, .73), F(0)) * S(.47, 1., dot(b.rgb, F(.32, .56, .12)));
        occl += S(f * .9, 2. + f * 3, dz) * S(21., 6., dz);
    }
    rgb = rgb / norm * (1. - occl * .024 * (1. - wax));
    float grain = hash(st) - .5;
    float2 xy = (st / sz - .5) * float2(1.45, 1.);
    float2 glow = xy + float2(.43, .31);
    float after = S(11., 15., l.t);
    rgb += bloom * (.016 - .006 * wax);
    rgb += F(1, .67, .294) * (.085 + .039 * after) * exp(-dot(glow, glow) * 7.);
    rgb *= 1.034 - (.31 - .17 * after) * dot(xy, xy);
    // Shoulder rolls off gradually, holding detail in the window light.
    rgb = max(rgb, F(.0));
    rgb = mix(rgb, rgb * rgb * (3. - 2. * min(rgb, F(1))), .115);
    rgb += F(.024, .023, .051) * S(.63, .0, dot(rgb, F(.3, .59, .11)));
    F over = max(rgb - .767, F(0));
    rgb = rgb - over + .256 * (1. - exp(-over * 4.31));
    rgb += .017 * grain;
    dst.write(float4(rgb, 1.), i);
}
