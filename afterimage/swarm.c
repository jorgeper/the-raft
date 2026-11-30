// Sample a spiral nebula and the title strokes once. Both forms keep the
// same particle identities, so a moving wave can pull one into the other.
#define STARS 23000
typedef struct {
    float r, a, z, speed, noise;
    Vec target, color;
} Star;
static Star stars[STARS];
static void init_swarm(void) {
    Vec cells[420];
    int count = 0;
    const char *word = "AFTERIMAGE";
    for (int k = 0; word[k]; k++)
        for (int x = 0; x < 5; x++)
            for (int y = 0; y < 7; y++)
                if (letters[word[k] - 'A'][x] & (1 << y))
                    cells[count++] = vec((k * 6 + x - 29.5f) * 8.6f, (y - 3) * 8.6f, 0);
    for (unsigned i = 0; i < STARS; i++) {
        Star *s = &stars[i];
        float u = random01(6 * i), w = random01(6 * i + 1);
        s->r = 24 + 270 * __builtin_sqrtf(u);
        s->a = (i % 5) * TAU_F / 5 + 3.2f * u + .8f * (w - .5f) * (w + .08f);
        s->z = (random01(6 * i + 2) - .5f) * (18 + 58 * w * w);
        s->noise = random01(6 * i + 3);
        s->speed = .35f + 30 / (s->r + 22);
        s->target = add(cells[hash(i) % count], vec((u - .5f) * 7.7f, (w - .5f) * 7.7f, 0));
        s->color = blend(vec(.29f, .67f, 1), vec(1, .48f, .12f), ease((u + .35f * w - .4f) * 2));
    }
}
static void swarm(float t) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float u = (x - W * .5f) / W, v = (y - H * .5f) / H;
            float light = sat(1 - 2.6f * __builtin_sqrtf(u * u + v * v));
            pixels[y][x] =
                rgb(vec(.006f + .043f * light, .009f + .025f * light, .028f + .058f * light));
        }
    float tilt = .92f + .32f * sn(t * .56f), ct = cs(tilt), st = sn(tilt);
    float camera = 1.10f + .19f * sn(t * .53f), flare = sat(1 - fabsf(t - 8.15f) * 1.75f);
    for (int i = 0; i < STARS; i++) {
        Star *s = &stars[i];
        float a = s->a + t * s->speed, orbit = s->r + 5 * sn(a * 5 + t);
        float sweep = ease((t - 7.9f) * .34f - s->noise * .35f - s->target.x * .0009f);
        float warp = 1 + 1.2f * flare * s->noise;
        float x = cs(a) * orbit * warp, y = sn(a) * orbit * warp;
        float z = y * st + s->z * ct;
        y = y * ct - s->z * st;
        float perspective = 480 / (545 - z) * camera;
        float twist = 1 - sweep;
        x = mixf(x * perspective, s->target.x, sweep) + 20 * sn(t * 3 + s->a) * sweep * twist;
        y = mixf(y * perspective, s->target.y, sweep);
        float scatter = ease((t - 13.1f) / 2.7f);
        x = x * (1 + 2 * scatter) + scatter * 155 * cs(s->a);
        y = y * (1 + scatter) + scatter * 112 * sn(s->a);
        int px = (int)(W * .5f + x), py = (int)(H * .5f + y);
        float alpha = (.24f + .52f * s->noise) * (.76f + .3f * cs(a + t));
        if (i % 11 == 0) {
            alpha *= 1.7f;
            glow(px + 1, py, s->color, .13f);
            glow(px, py - 1, s->color, .09f);
        }
        glow(px, py, s->color, alpha + flare * .2f);
    }
    float core = (1 - ease((t - 7) / 3)) * (.75f + .25f * cs(t * 4 * PI_F));
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float dx = x - W * .5f, dy = y - H * .5f;
            float k = core * (1.5f / (1 + .012f * dx * dx + .021f * dy * dy) +
                              .44f / (1 + .0004f * dx * dx + 1.1f * dy * dy));
            if (k > .001f)
                glow(x, y, vec(1, .78f, .55f), k);
        }
}
