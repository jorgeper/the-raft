// All coordinates and lighting are evaluated on the CPU. Win32 only blits pixels.
#include <math.h>
#include <stdint.h>
#include <string.h>
#define W 640
#define H 360
#define PI_F 3.14159265f
#define TAU_F (2 * PI_F)
typedef struct {
    float x, y, z;
} Vec;
static uint32_t pixels[H][W];
static float waves[8192];
static float sn(float a) { return waves[(unsigned)(int)(a * (8192 / TAU_F)) & 8191]; }
static float cs(float a) { return sn(a + PI_F * .5f); }
static float sat(float a) { return fminf(1, fmaxf(0, a)); }
static float mixf(float a, float b, float k) { return a + (b - a) * k; }
static float ease(float a) {
    a = sat(a);
    return a * a * (3 - 2 * a);
}
static Vec vec(float x, float y, float z) { return (Vec){x, y, z}; }
static Vec add(Vec a, Vec b) { return vec(a.x + b.x, a.y + b.y, a.z + b.z); }
static Vec sub(Vec a, Vec b) { return vec(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vec mul(Vec a, float k) { return vec(a.x * k, a.y * k, a.z * k); }
static Vec blend(Vec a, Vec b, float k) { return add(a, mul(sub(b, a), k)); }
static float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec cross(Vec a, Vec b) {
    return vec(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static Vec norm(Vec a) { return mul(a, 1 / __builtin_sqrtf(fmaxf(dot(a, a), .000001f))); }
static uint32_t rgb(Vec c) {
    return ((int)(255 * sat(c.x)) << 16) | ((int)(255 * sat(c.y)) << 8) | (int)(255 * sat(c.z));
}
static Vec unpack(uint32_t c) {
    return vec((c >> 16) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f);
}
static unsigned hash(unsigned k) {
    k ^= k >> 16;
    k *= 0x7feb352du;
    k ^= k >> 15;
    k *= 0x846ca68bu;
    return k ^ (k >> 16);
}
static float random01(unsigned k) { return (hash(k) >> 8) * (1.f / 16777216.f); }
static float lattice(int x, int y) { return random01((unsigned)x * 31337u + (unsigned)y * 7793u); }
static float noise(float x, float y) {
    int i = (int)floorf(x), j = (int)floorf(y);
    float u = ease(x - i), v = ease(y - j);
    return mixf(mixf(lattice(i, j), lattice(i + 1, j), u),
                mixf(lattice(i, j + 1), lattice(i + 1, j + 1), u), v);
}
static float clouds(float x, float y) {
    return .52f * noise(x, y) + .27f * noise(2 * x + 13, 2 * y) + .14f * noise(4 * x, 4 * y - 9) +
           .07f * noise(8 * x, 8 * y);
}
static void glow(int x, int y, Vec color, float k) {
    if ((unsigned)x < W && (unsigned)y < H)
        pixels[y][x] = rgb(add(unpack(pixels[y][x]), mul(color, k)));
}
// A single glyph set supplies both the chapter captions and the particle targets.
static const unsigned char letters[26][5] = {
    {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54}, {62, 65, 65, 65, 34},  {127, 65, 65, 34, 28},
    {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1},     {62, 65, 73, 73, 122}, {127, 8, 8, 8, 127},
    {0, 65, 127, 65, 0},   {32, 64, 65, 63, 1},   {127, 8, 20, 34, 65},  {127, 64, 64, 64, 64},
    {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},  {62, 65, 65, 65, 62},  {127, 9, 9, 9, 6},
    {62, 65, 81, 33, 94},  {127, 9, 25, 41, 70},  {38, 73, 73, 73, 50},  {1, 1, 127, 1, 1},
    {63, 64, 64, 64, 63},  {31, 32, 64, 32, 31},  {63, 64, 48, 64, 63},  {99, 20, 8, 20, 99},
    {3, 4, 120, 4, 3},     {97, 81, 73, 69, 67}};
static void caption(const char *name, float opacity) {
    for (int x = 26; *name; name++, x += 8) {
        if (*name == ' ')
            continue;
        for (int i = 0; i < 5; i++)
            for (int j = 0; j < 7; j++)
                if (letters[*name - 'A'][i] & (1 << j))
                    glow(x + i, H - 26 + j, vec(.8f, .91f, 1), opacity);
    }
}
#include "ink.c"
#include "shore.c"
#include "swarm.c"
#include "vault.c"
static void init_render(void) {
    for (int i = 0; i < 8192; i++)
        waves[i] = (float)sin(i * TAU_F / 8192);
    init_shore();
    init_swarm();
}
static void render(double seconds) {
    float t = (float)seconds;
    int act = (int)(t / 16);
    if (act > 3)
        act = 3;
    float local = t - act * 16;
    switch (act) {
    case 0:
        shore(local);
        break;
    case 1:
        ink(local);
        break;
    case 2:
        vault(local);
        break;
    default:
        swarm(local);
        break;
    }
    static const char *names[] = {"PELAGIC", "CONFLUENCE", "RELIQUARY", "AFTERIMAGE"};
    caption(names[act], ease(local) * ease((5 - local) * .65f) * .9f);
    float fade = ease(local * 2 + .01f) * ease((16 - local) * (act == 3 ? .50f : 2.5f));
    if (fade < 1)
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
                pixels[y][x] = rgb(mul(unpack(pixels[y][x]), fade));
}
