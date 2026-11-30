// Hierarchical empty-cell traversal of an infinitely tiled Menger lattice.
// A ray skips directly to the far face of the largest known empty cell.
typedef struct {
    float distance;
    int face;
    Vec position;
    int hit;
} Hit;
static Hit trace(Vec origin, Vec dir, float max_distance, int budget) {
    Vec inv = vec(1 / (fabsf(dir.x) + .000001f), 1 / (fabsf(dir.y) + .000001f),
                  1 / (fabsf(dir.z) + .000001f));
    float t = .003f;
    int face = 2;
    for (int i = 0; i < budget && t < max_distance; i++) {
        Vec p = add(origin, mul(dir, t));
        int x = (int)floorf(p.x) + 2187, y = (int)floorf(p.y) + 2187, z = (int)floorf(p.z) + 2187;
        int size = 0;
        // Air gaps separate 81-unit carved blocks. The mask repeats every 162 units.
        if (((x / 81) & 1) || ((y / 81) & 1) || ((z / 81) & 1))
            size = 81;
        else
            for (int s = 27; s >= 1; s /= 3)
                if ((x / s % 3 == 1) + (y / s % 3 == 1) + (z / s % 3 == 1) >= 2) {
                    size = s;
                    break;
                }
        if (!size)
            return (Hit){t, face, p, 1};
        float dx =
            (dir.x < 0 ? x % size + p.x - floorf(p.x) : size - x % size - p.x + floorf(p.x)) *
            inv.x;
        float dy =
            (dir.y < 0 ? y % size + p.y - floorf(p.y) : size - y % size - p.y + floorf(p.y)) *
            inv.y;
        float dz =
            (dir.z < 0 ? z % size + p.z - floorf(p.z) : size - z % size - p.z + floorf(p.z)) *
            inv.z;
        face = dx < dy && dx < dz ? 0 : dy < dz ? 1 : 2;
        t += fminf(dx, fminf(dy, dz)) + .002f;
    }
    return (Hit){max_distance, face, origin, 0};
}
#define VW (W / 2)
#define VH (H / 2)
static Vec vault_light[VH + 1][VW + 1];
static Vec shade_stone(Hit h, Vec dir, Vec light, float t) {
    float halo = sat(1 - dot(sub(dir, light), sub(dir, light)) * .65f);
    Vec air = blend(vec(.056f, .105f, .17f), vec(.98f, .64f, .35f), halo * halo);
    Vec c = air;
    if (h.hit) {
        float d = h.face == 0 ? dir.x : h.face == 1 ? dir.y : dir.z;
        Vec n = vec(0, 0, 0);
        float side = d > 0 ? -1 : 1;
        if (h.face == 0)
            n.x = side;
        else if (h.face == 1)
            n.y = side;
        else
            n.z = side;
        float sun = fmaxf(0, dot(n, light));
        if (sun > .001f) {
            Hit blocker = trace(add(h.position, mul(n, .06f)), light, 85, 26);
            if (blocker.hit)
                sun *= .13f;
        }
        float a = h.face == 0 ? h.position.z : h.position.x,
              b = h.face == 1 ? h.position.z : h.position.y;
        float seam = fminf(fabsf(a - 3 * floorf(a / 3 + .5f)), fabsf(b - 3 * floorf(b / 3 + .5f)));
        float gild = sat(1 - 6 * seam) * .80f;
        float flow = .5f + .5f * sn(h.position.z * .10f - t * 3 + h.position.y * .08f);
        Vec stone = blend(vec(.15f, .29f, .32f), vec(.88f, .62f, .38f), sun);
        c = mul(stone, .48f + .6f * sun + .12f * sn(a * .75f + b * .41f));
        c = add(c, mul(vec(1, .55f, .17f), gild * (.22f + .78f * flow)));
        c = blend(c, air, h.distance / (h.distance + 160));
    }
    return c;
}
static void vault(float t) {
    // 2187 shifts the parity of 81-unit tiles; the first solid spans [-81,0].
    float fly = ease((t - 3) / 11), orbit = .63f * (1 - ease(t / 7));
    Vec center = vec(-40.5f, -40.5f, -40.5f);
    Vec eye = add(center, vec(88 * sn(orbit) + 2.4f * sn(t * .7f) * fly,
                              44 * sn(orbit) + 1.9f * cs(t * .64f) * fly, -115 + 226 * fly));
    Vec forward = norm(vec(-sn(orbit) * .7f, -sn(orbit) * .38f, 1));
    float roll = .24f * sn(t * .43f) + fly * .45f;
    Vec right = norm(cross(vec(sn(roll), cs(roll), 0), forward)), up = cross(forward, right);
    Vec light = norm(vec(-.55f, .82f, -.67f));
    Vec lens = add(eye, add(mul(forward, 17),
                            add(mul(right, 4.7f * sn(t * .60f)), mul(up, 2.6f * cs(t * .78f)))));
    float radius = 2.3f + .22f * cs(4 * PI_F * t);
    for (int y = 0; y <= VH; y++)
        for (int x = 0; x <= VW; x++) {
            Vec dir = norm(add(forward, add(mul(right, (x - VW * .5f) / (VH * .93f)),
                                            mul(up, (VH * .5f - y) / (VH * .93f)))));
            Hit h = trace(eye, dir, 240, 75);
            Vec c = shade_stone(h, dir, light, t);
            // Trace a glass lens through the lattice. Follow both the reflected ray
            // and the refracted ray through the sphere's exit surface.
            Vec offset = sub(eye, lens);
            float along = -dot(offset, dir);
            float disc = along * along - dot(offset, offset) + radius * radius;
            if (disc > 0 && along > 0) {
                float near_lens = along - __builtin_sqrtf(disc);
                if (near_lens < h.distance) {
                    Vec entry = add(eye, mul(dir, near_lens)), normal = norm(sub(entry, lens));
                    float cosine = fmaxf(0, -dot(dir, normal)), eta = .74f;
                    Vec inside = add(
                        mul(dir, eta),
                        mul(normal,
                            eta * cosine - __builtin_sqrtf(1 - eta * eta * (1 - cosine * cosine))));
                    Vec exit = add(entry, mul(inside, -2 * dot(sub(entry, lens), inside)));
                    Vec exit_normal = norm(sub(exit, lens));
                    float out_cos = dot(inside, exit_normal);
                    Vec transmitted = norm(add(
                        mul(inside, 1 / eta),
                        mul(exit_normal,
                            __builtin_sqrtf(fmaxf(0, 1 - (1 - out_cos * out_cos) / (eta * eta))) -
                                out_cos / eta)));
                    Vec reflected = add(dir, mul(normal, 2 * cosine));
                    Hit behind = trace(add(exit, mul(transmitted, .045f)), transmitted, 160, 48);
                    Hit mirror = trace(add(entry, mul(normal, .045f)), reflected, 120, 40);
                    Vec through = shade_stone(behind, transmitted, light, t);
                    through = vec(through.x * .63f, through.y * 1.20f, through.z * 1.37f);
                    float edge = 1 - cosine;
                    c = blend(through, shade_stone(mirror, reflected, light, t),
                              .13f + .86f * edge * edge * edge);
                    c = add(c, mul(vec(.64f, .95f, 1), edge * edge * .83f));
                    float glint = sat(dot(reflected, light));
                    glint *= glint;
                    glint *= glint;
                    glint *= glint;
                    c = add(c, mul(vec(1, .91f, .68f), glint * glint * glint));
                }
            }
            vault_light[y][x] = c;
        }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            Vec *p = &vault_light[y / 2][x / 2];
            Vec a = blend(p[0], p[1], (x & 1) * .5f);
            Vec b = blend(vault_light[y / 2 + 1][x / 2], vault_light[y / 2 + 1][x / 2 + 1],
                          (x & 1) * .5f);
            pixels[y][x] = rgb(blend(a, b, (y & 1) * .5f));
        }
}
