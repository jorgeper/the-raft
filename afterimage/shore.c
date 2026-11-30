// Front-to-back heightfield columns with a horizon buffer and reflected sky.
#define MAP 1024
#define SKY 1024
static float land[MAP][MAP];
static uint32_t rock[MAP][MAP], sky[H][SKY];
static float channel(float z) { return 512 + 78 * sn(z * .008f) + 31 * cs(z * .017f); }
static void init_shore(void) {
    for (int z = 0; z < MAP; z++)
        for (int x = 0; x < MAP; x++) {
            float distance = fabsf(x - channel(z));
            float body = clouds(x * .012f, z * .012f);
            float spine = 1 - fabsf(2 * noise(x * .031f, z * .031f) - 1);
            land[z][x] =
                ease((distance - 16) / 108) * (22 + 93 * body + 31 * spine * spine) - 12 + 5 * body;
        }
    for (int z = 0; z < MAP; z++)
        for (int x = 0; x < MAP; x++) {
            float h = land[z][x], slope = land[z][(x + 1) % MAP] - h;
            float sun = sat(.48f + .17f * slope - .13f * (land[(z + 1) % MAP][x] - h));
            float shade = 1;
            for (int d = 2; d < 55; d += 4)
                if (land[(z + d) % MAP][(x + d) % MAP] > h + .62f * d) {
                    shade = .42f;
                    break;
                }
            float strata = .5f + .5f * sn(h * 1.1f + 3 * noise(x * .1f, z * .1f));
            Vec c = blend(vec(.047f, .068f, .14f), vec(.84f, .49f, .28f), sun * sun * shade);
            c = mul(c, .78f + .22f * strata);
            c = blend(c, vec(.94f, .80f, .68f),
                      sat((h - 65) / 16) * sat(.85f - .30f * fabsf(slope)) * .9f);
            rock[z][x] = rgb(c);
        }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < SKY; x++) {
            float v = y / (float)H, n = clouds(x * .009f, y * .014f);
            Vec c = blend(vec(.018f, .031f, .105f), vec(.96f, .49f, .31f), v * v);
            c = add(c, mul(vec(.34f, .18f, .27f), sat((n - .43f) * 3) * (.4f + .6f * v)));
            if (lattice(x, y) > .997f)
                c = add(c, mul(vec(.9f, .88f, .78f), 1 - v));
            float dx = x - 548, dy = y - 254, r = __builtin_sqrtf(dx * dx + dy * dy), rad = 65;
            float ringX = (dx + .32f * dy) * .955f, ringY = (dy - .32f * dx) * .955f;
            float ring = __builtin_sqrtf(ringX * ringX + ringY * ringY * 16);
            float rings = sat((ring - 77) * .4f) * sat((158 - ring) * .35f);
            rings *= .48f + .52f * sn(ring * 2.35f + .6f * sn(ring * .26f));
            Vec gold = vec(1, .78f, .55f);
            if (ringY < 0)
                c = blend(c, gold, .73f * rings);
            if (r < rad) {
                float nz = __builtin_sqrtf(fmaxf(0, 1 - r * r / (rad * rad)));
                float phase = sat((dx * .77f - dy * .35f) / rad - .30f * nz);
                float bands = .72f + .28f * sn(dy * .49f + 3 * n + sn(dx * .07f));
                c = blend(vec(.093f, .079f, .17f), mul(gold, bands), phase);
                c = add(c, mul(gold, .72f * sat(1 - fabsf(r - rad) / 2.5f)));
            }
            if (ringY >= 0)
                c = blend(c, gold, .82f * rings);
            sky[y][x] = rgb(c);
        }
}
static void shore(float t) {
    float z0 = 80 + t * 36, x0 = channel(z0), alt = 30 + 46 * (1 - ease(t / 7)) + 13 * cs(t * .43f);
    float heading = .60f * (channel(z0 + 16) - x0) / 16;
    int pan = (int)(200 + heading * 125), horizon = (int)(H * .47f + 10 * sn(t * .5f));
    for (int x = 0; x < W; x++) {
        int sx = (x + pan) & (SKY - 1), limit = H;
        for (int y = 0; y < horizon; y++)
            pixels[y][x] = sky[y + H - 1 - horizon][sx];
        float ray = (x - W * .5f) / (W * .73f) + heading;
        for (float d = 4; d < 590 && limit > 0; d += .45f + .009f * d) {
            int mx = (int)(x0 + d * ray) & (MAP - 1), mz = (int)(z0 + d) & (MAP - 1);
            float h = land[mz][mx];
            int top = (int)(horizon + (alt - fmaxf(0, h)) * W * .63f / d);
            if (top >= limit)
                continue;
            if (top < 0)
                top = 0;
            if (h <= 0) {
                for (int y = top; y < limit; y++) {
                    int refl = (int)fmaxf(0, H - 2 - (y - horizon) * 1.85f);
                    float ripple = sn(d * 2.2f + t * 6 + .8f * sn(mx * .19f));
                    int rx = (sx + (int)(ripple * 9)) & (SKY - 1);
                    Vec col = blend(vec(.015f, .065f, .102f), unpack(sky[refl][rx]),
                                    .37f + .18f * ripple);
                    pixels[y][x] = rgb(col);
                }
            } else {
                Vec c = blend(unpack(rock[mz][mx]), vec(.76f, .44f, .41f), sat(d / 640) * .84f);
                uint32_t pixel = rgb(c);
                for (int y = top; y < limit; y++)
                    pixels[y][x] = pixel;
            }
            limit = top;
        }
        // Distant haze at the vanishing line can be visible beyond the last slice.
        for (int y = horizon; y < limit; y++)
            pixels[y][x] = sky[H - 1][sx];
    }
}
