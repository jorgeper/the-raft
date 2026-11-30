// Fixed-step incompressible flow: advect velocity, confine curl, project
// pressure, then transport two pigments through the divergence-free field.
#define FW 176
#define FH 100
typedef struct {
    float u, v, cyan, amber;
} InkCell;
static InkCell fluid[2][FH][FW];
static float pressure[2][FH][FW], divergence[FH][FW], curl[FH][FW];
static int fluid_tick;
static InkCell sample_ink(InkCell grid[FH][FW], float x, float y) {
    x = fmaxf(0, fminf(FW - 1.001f, x));
    y = fmaxf(0, fminf(FH - 1.001f, y));
    int i = (int)x, j = (int)y;
    float a = x - i, b = y - j;
    InkCell p = grid[j][i], q = grid[j][i + 1], r = grid[j + 1][i], s = grid[j + 1][i + 1];
#define INTERP(k) mixf(mixf(p.k, q.k, a), mixf(r.k, s.k, a), b)
    return (InkCell){INTERP(u), INTERP(v), INTERP(cyan), INTERP(amber)};
#undef INTERP
}
static void inject(float x, float y, float u, float v, int pigment, float strength) {
    for (int j = (int)y - 8; j <= y + 8; j++)
        for (int i = (int)x - 8; i <= x + 8; i++) {
            float dx = i - x, dy = j - y, w = sat(1 - (dx * dx + dy * dy) / 60);
            w *= w;
            InkCell *p = &fluid[0][j][i];
            p->u += w * (u - dy * .12f) * strength;
            p->v += w * (v + dx * .12f) * strength;
            if (pigment)
                p->amber += w * .53f * strength;
            else
                p->cyan += w * .55f * strength;
        }
}
static void ink_step(float t) {
    float phase = t * 2 - floorf(t * 2), pulse = 1 - phase;
    for (int k = 0; k < 4; k++) {
        float a = t * .61f + k * PI_F * .5f, r = 27 + 12 * sn(t * .83f);
        float x = FW * .5f + r * cs(a) * 1.65f, y = FH * .5f + r * sn(a) * .82f;
        inject(x, y, -1.35f * cs(a) - .85f * sn(a), -1.35f * sn(a) + .85f * cs(a), k & 1,
               .85f + .7f * pulse * pulse);
    }
    for (int y = 1; y < FH - 1; y++)
        for (int x = 1; x < FW - 1; x++) {
            InkCell p = fluid[0][y][x], a = sample_ink(fluid[0], x - p.u, y - p.v);
            fluid[1][y][x].u = .992f * a.u;
            fluid[1][y][x].v = .992f * a.v;
        }
    for (int y = 1; y < FH - 1; y++)
        for (int x = 1; x < FW - 1; x++)
            curl[y][x] = .5f * (fluid[1][y][x + 1].v - fluid[1][y][x - 1].v - fluid[1][y + 1][x].u +
                                fluid[1][y - 1][x].u);
    for (int y = 2; y < FH - 2; y++)
        for (int x = 2; x < FW - 2; x++) {
            float dx = fabsf(curl[y][x + 1]) - fabsf(curl[y][x - 1]),
                  dy = fabsf(curl[y + 1][x]) - fabsf(curl[y - 1][x]);
            float k = .32f * curl[y][x] / __builtin_sqrtf(.0001f + dx * dx + dy * dy);
            fluid[1][y][x].u += dy * k;
            fluid[1][y][x].v -= dx * k;
        }
    for (int y = 1; y < FH - 1; y++)
        for (int x = 1; x < FW - 1; x++)
            divergence[y][x] = .5f * (fluid[1][y][x + 1].u - fluid[1][y][x - 1].u +
                                      fluid[1][y + 1][x].v - fluid[1][y - 1][x].v);
    for (int pass = 0; pass < 10; pass++) {
        float (*p)[FW] = pressure[pass & 1], (*q)[FW] = pressure[1 - (pass & 1)];
        for (int y = 1; y < FH - 1; y++)
            for (int x = 1; x < FW - 1; x++)
                q[y][x] = .25f * (p[y][x + 1] + p[y][x - 1] + p[y + 1][x] + p[y - 1][x] -
                                  divergence[y][x]);
    }
    for (int y = 1; y < FH - 1; y++)
        for (int x = 1; x < FW - 1; x++) {
            InkCell *p = &fluid[1][y][x];
            p->u -= .5f * (pressure[0][y][x + 1] - pressure[0][y][x - 1]);
            p->v -= .5f * (pressure[0][y + 1][x] - pressure[0][y - 1][x]);
            InkCell a = sample_ink(fluid[0], x - p->u, y - p->v);
            p->cyan = .985f * a.cyan;
            p->amber = .984f * a.amber;
        }
    memcpy(fluid[0], fluid[1], sizeof(fluid[0]));
}
static void ink(float t) {
    int wanted = (int)(30 * t) + 28;
    if (wanted < fluid_tick) {
        memset(fluid, 0, sizeof(fluid));
        memset(pressure, 0, sizeof(pressure));
        fluid_tick = 0;
    }
    while (fluid_tick < wanted) {
        ink_step(fluid_tick / 30.f);
        fluid_tick++;
    }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float u = x * (FW - 2.f) / W, v = y * (FH - 2.f) / H;
            InkCell p = sample_ink(fluid[0], u, v);
            float density = p.cyan + p.amber, weight = p.amber / (.01f + density);
            InkCell nx = sample_ink(fluid[0], u + .7f, v), ny = sample_ink(fluid[0], u, v + .7f);
            float light = nx.cyan + ny.amber - density;
            Vec dye = blend(vec(.055f, .66f, .85f), vec(1, .29f, .045f), weight);
            float emission = density / (.45f + density),
                  fringe = .5f + .5f * sn(17 * density + 1.6f * p.u);
            Vec color = mul(dye, emission * (.61f + .41f * fringe));
            color = add(color, mul(vec(.70f, .84f, .78f), sat(light * 2.9f) * emission));
            float r =
                __builtin_sqrtf((x - W * .5f) * (x - W * .5f) + (y - H * .5f) * (y - H * .5f));
            float etch = sat(1 - fabsf(r - 128) / 1.1f) * .14f;
            pixels[y][x] = rgb(add(vec(.012f + etch, .022f + etch, .037f + etch), color));
        }
}
