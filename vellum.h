// Local damped bending of a sheet. The 2 mm grid stores the residual dent
// and a travelling normal displacement. Tangential forces are clamped to
// the tip load and point along the sliding contact. State is deterministic
// for a seek backwards as well as a full run from the beginning.
struct Vellum {
    static constexpr int W = 93, H = 80, N = W * H;
    float u[N]{}, v[N]{}, rest[N]{}, lap[N]{};
    int frame = -1;
    void advance(float t) {
        int f = int(t * 96 + .5);
        if (f < frame)
            *this = Vellum();
        while (frame < f) {
            auto c = grip[++frame], last = grip[std::max(0, frame - 1)];
            V shear(c.x - last.x, c.y - last.y, 0);
            shear /= std::max(1.f, len(shear));
            auto delta = [](float *z, int i) {
                return z[i - 1] + z[i + 1] + z[i - W] + z[i + W] - 4 * z[i];
            };
            for (int i = W + 1; i < N - W - 1; i++)
                lap[i] = delta(u, i);
            for (int j = 2; j < H - 2; j++)
                for (int k = 2; k < W - 2; k++) {
                    int i = j * W + k;
                    float x = 2 * k - 58, y = 2 * j - 72;
                    float dx = x - c.x, dy = y - c.y, rr = dx * dx + dy * dy;
                    float pin = bell((x + 47) * .13f) * bell((y + 38) * .1f);
                    float force = 0;
                    if (rr < 560 && c.p > .01f) {
                        float base = expf(-rr * .039f);
                        force = c.p * (.019f * (dx * shear.x + dy * shear.y) * expf(-rr * .011f) -
                                       .108f * base);
                        rest[i] = std::max(-.18f, rest[i] - .014f * c.p * base);
                    }
                    float bend = -.021f * delta(lap, i);
                    float accel = bend + .058f * lap[i] + .067f * (rest[i] - u[i]) + force;
                    v[i] = .8f * v[i] + accel;
                    float next = (u[i] + v[i]) * (1 - .9f * pin);
                    if (next < -.44f || next > 1.18f)
                        v[i] = 0;
                    u[i] = std::clamp(next, -.44f, 1.18f);
                }
        }
    }
    float at(float x, float y) const {
        float a = std::clamp((x + 58) * .5f, 0.f, W - 1.01f),
              b = std::clamp((y + 72) * .5f, 0.f, H - 1.01f);
        int i = int(a) + int(b) * W;
        a -= int(a);
        b -= int(b);
        return (u[i] * (1 - a) + u[i + 1] * a) * (1 - b) +
               (u[i + W] * (1 - a) + u[i + 1 + W] * a) * b;
    }
} paper;
