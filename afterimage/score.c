// Thirty-two bars at 120 BPM. Instrument phases continue across notes;
// delay receives instrument sends independently from the dry drum bus.
#include <math.h>
#define RATE 32000
#define N (RATE * 64)
static short pcm[N * 2];
static double pitch(int midi) { return 440 * pow(2., (midi - 69) / 12.); }
static double wrap(double t) { return t - floor(t); }
static double tri(double phase) { return 1 - 4 * fabs(wrap(phase) - .5); }
static void compose(void) {
    const int roots[] = {38, 34, 41, 36, 38, 34, 36, 33};
    const int arp[] = {0, 7, 12, 15, 10, 7, 19, 14};
    const int melody[] = {19, 0, 17, 0, 14, 12, 15, 0, 10, 0, 12, 14, 7, 0, 10, 0};
    double hz[100];
    for (int n = 0; n < 100; n++)
        hz[n] = pitch(n);
    double bass = 0, lead = 0, seq = 0, pad[4] = {0}, lo = 0, band = 0, prev = 0;
    static double echo[2][12000];
    unsigned rng = 413;
    for (int i = 0; i < N; i++) {
        double t = i / (double)RATE, b = t * 2, step = b * 4, f = wrap(b), six = wrap(step);
        int bar = (int)b / 4, act = bar / 8, slot = (int)step % 16, root = roots[(bar / 2) % 8];
        rng = rng * 1664525u + 1013904223u;
        double noise = (rng >> 8) / 8388608. - 1;
        int drumOn = t >= 4 && t < 59;
        double kick = .77 * exp(-f * 7.8) * sin(6.283185 * (24 * f + 5.6 * (1 - exp(-18 * f))));
        double beat = floor(b);
        int back = ((int)beat % 4 == 1 || (int)beat % 4 == 3);
        double snare = back ? (.34 * noise + .19 * sin(f * 582)) * exp(-f * 13) : 0;
        if (act == 2 && (slot == 2 || slot == 11 || slot == 14))
            snare += .21 * noise * exp(-six * 5);
        double hat = .065 * (noise - prev) * exp(-six * (slot % 4 == 2 ? 3 : 11));
        prev = noise;
        double drums = (kick + snare + hat) * drumOn;
        if (act == 0 && bar < 3)
            drums *= .40;
        bass = wrap(bass + hz[root - 12 + (act == 2 && slot >= 14 ? 12 : 0)] / RATE);
        double cutoff = .05 + .20 * exp(-six * 4) + .03 * sin(t * 1.2);
        lo += cutoff * band;
        band += cutoff * ((2 * bass - 1) - lo - 1.07 * band);
        double sub = .24 * sin(6.283185 * bass) + .18 * lo;
        int idx = (int)step % 8, third = (root == 34 || root == 41) ? 4 : 3;
        int chord[] = {0, third, 7, 14};
        double wash = 0, stereo = 0;
        for (int j = 0; j < 4; j++) {
            pad[j] = wrap(pad[j] + hz[root + 12 + chord[j]] * (1 + .0011 * (j - 1)) / RATE);
            wash += .048 * tri(pad[j]);
            stereo += .015 * tri(pad[j] + .13 * j);
        }
        seq = wrap(seq + hz[root + 12 + arp[idx]] / RATE);
        double pluck = (.13 * tri(seq) + .052 * sin(12.56637 * seq)) * exp(-six * 4.2);
        int m = melody[((int)b / 2) % 16];
        lead = wrap(lead + hz[root + 12 + m] * (1 + .002 * sin(32 * t)) / RATE);
        double bell =
            m ? .16 * sin(6.283185 * lead + 2 * exp(-wrap(b * .5) * 5) * sin(12.56637 * lead)) *
                    exp(-wrap(b * .5) * 2.8)
              : 0;
        double buildup = (bar % 8 == 7 && act != 3) ? wrap(b * .25) : 0;
        drums += noise * buildup * buildup * .115;
        double release = fmin(1, (64 - t) * .42), intro = fmin(1, t * .7);
        double side = drumOn ? .67 + .33 * (1 - exp(-6 * f)) : 1;
        for (int ch = 0; ch < 2; ch++) {
            double motif = pluck * (act == 0   ? .34
                                    : act == 3 ? .42
                                               : 1) +
                           bell * (act == 1 ? .40 : 1);
            int len = ch ? 12000 : 9000, pos = i % len;
            double wet = echo[ch][pos];
            echo[ch][pos] = motif + .43 * wet;
            double signal = drums +
                            side * (wash * (act == 3 ? 1.65 : 1.2) + (ch ? stereo : -stereo) +
                                    sub * (t < 2 ? .12 : .95) + motif) +
                            wet * .38;
            pcm[2 * i + ch] = (short)(31000 * signal / (1 + .6 * fabs(signal)) * intro * release);
        }
    }
}
