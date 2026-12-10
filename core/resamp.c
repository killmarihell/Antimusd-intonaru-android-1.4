#include "resamp.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define T      24                /* meia largura do filtro (no dominio da taxa MENOR) */
#define PH     256               /* fases por unidade */
#define BUFCAP (RS_MAX_IN + 1024 + 2 * 512)

static float tab[T * PH + 2];    /* H(u) = sinc(u) * kaiser(u/T), u = 0..T */
static int tab_ok;

static double i0(double x) {
    double s = 1, t = 1, q = x * x / 4;
    for (int k = 1; k < 40; k++) { t *= q / ((double)k * k); s += t; }
    return s;
}
static void tab_init(void) {
    if (tab_ok) return;
    const double beta = 9.0, d = i0(beta);
    for (int i = 0; i < T * PH + 2; i++) {
        double u = (double)i / PH, w = 0;
        if (u < T) { double z = u / T; w = i0(beta * sqrt(1.0 - z * z)) / d; }
        double s = u < 1e-9 ? 1.0 : sin(M_PI * u) / (M_PI * u);
        tab[i] = (float)(s * w);
    }
    __sync_synchronize();
    tab_ok = 1;
}
static float hval(double u) {                    /* interpolacao linear na tabela */
    if (u < 0) u = -u;
    if (u >= T) return 0.0f;
    double p = u * PH; int i = (int)p; float f = (float)(p - i);
    return tab[i] + (tab[i + 1] - tab[i]) * f;
}

struct Resamp {
    double step;                 /* entrada por saida */
    double scale;                /* 1 ou corte relativo */
    int wk;                      /* taps de cada lado (na taxa de entrada) */
    int same;
    double t;                    /* tempo da proxima saida, em indices absolutos de entrada */
    long base;                   /* indice absoluto de buf[0] */
    int len;
    long total_in;
    float *buf[2];
    float *w;                    /* pesos da saida atual */
};

Resamp *rs_new(uint32_t in, uint32_t out) {
    if (in < 4000 || in > 400000 || out < 4000 || out > 400000) return NULL;
    tab_init();
    Resamp *r = calloc(1, sizeof *r);
    if (!r) return NULL;
    r->same = in == out;
    r->step = (double)in / (double)out;
    r->scale = in > out ? 0.97 * (double)out / (double)in : 1.0;
    r->wk = (int)ceil(T / r->scale);
    r->buf[0] = calloc(BUFCAP + 2 * (size_t)r->wk, sizeof(float));
    r->buf[1] = calloc(BUFCAP + 2 * (size_t)r->wk, sizeof(float));
    r->w = calloc((size_t)(2 * r->wk + 2), sizeof(float));
    if (!r->buf[0] || !r->buf[1] || !r->w) { rs_free(r); return NULL; }
    r->base = -r->wk; r->len = r->wk;            /* wk zeros antes da amostra 0 */
    return r;
}

void rs_free(Resamp *r) {
    if (!r) return;
    free(r->buf[0]); free(r->buf[1]); free(r->w); free(r);
}

/* produz saidas enquanto houver taps disponiveis; limit = nao passar de t < limit_t */
static int produce(Resamp *r, float *out, int maxout, double limit_t) {
    int n = 0;
    while (n < maxout) {
        long n0 = (long)floor(r->t);
        if (r->t >= limit_t) break;
        if (n0 + r->wk >= r->base + r->len) break;                 /* faltam amostras */
        long first = n0 - r->wk + 1;
        double sum = 0;
        int cnt = 2 * r->wk;
        for (int k = 0; k < cnt; k++) {
            double u = ((double)(first + k) - r->t) * r->scale;
            float w = hval(u); r->w[k] = w; sum += w;
        }
        float inv = sum != 0 ? (float)(1.0 / sum) : 0.0f;
        float a0 = 0, a1 = 0;
        const float *b0 = r->buf[0] + (first - r->base), *b1 = r->buf[1] + (first - r->base);
        for (int k = 0; k < cnt; k++) { a0 += b0[k] * r->w[k]; a1 += b1[k] * r->w[k]; }
        out[n * 2] = a0 * inv; out[n * 2 + 1] = a1 * inv;
        n++; r->t += r->step;
    }
    /* descarta o que nao serve mais */
    long keep_from = (long)floor(r->t) - r->wk + 1;
    long drop = keep_from - r->base;
    if (drop > 0 && drop <= r->len) {
        int rest = r->len - (int)drop;
        memmove(r->buf[0], r->buf[0] + drop, (size_t)rest * sizeof(float));
        memmove(r->buf[1], r->buf[1] + drop, (size_t)rest * sizeof(float));
        r->base += drop; r->len = rest;
    }
    return n;
}

int rs_process(Resamp *r, const int16_t *st, int nin, float *out, int maxout) {
    if (nin > RS_MAX_IN) nin = RS_MAX_IN;
    if (nin < 0) nin = 0;
    for (int i = 0; i < nin; i++) { r->buf[0][r->len + i] = st[i * 2]; r->buf[1][r->len + i] = st[i * 2 + 1]; }
    r->len += nin; r->total_in += nin;
    return produce(r, out, maxout, 1e300);
}

int rs_flush(Resamp *r, float *out, int maxout) {
    for (int c = 0; c < 2; c++) memset(r->buf[c] + r->len, 0, (size_t)(r->wk + 1) * sizeof(float));
    r->len += r->wk + 1;
    return produce(r, out, maxout, (double)r->total_in);
}
