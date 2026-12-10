/* Grava um seno de 1 kHz em TODOS os formatos, toca de volta pelo Player e confere frequencia, nivel, duracao e bitrate. */
#include "rec.h"
#include "synth.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("  FALHOU: "); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static int16_t ring[REC_RING_FRAMES * 2], pring[PLAY_RING_FRAMES * 2];

static void record(const RecFormat *f, double secs, char *path, size_t pn) {
    static Rec r;
    CHECK(rec_open(&r, "build", SYN_RATE, ring, f) == 0, "rec_open");
    long n = (long)(secs * SYN_RATE), done = 0;
    int16_t blk[512 * 2];
    while (done < n) {
        int k = n - done < 512 ? (int)(n - done) : 512;
        for (int i = 0; i < k; i++) { int16_t v = (int16_t)(10000.0 * sin(2 * M_PI * 1000.0 * (double)(done + i) / SYN_RATE)); blk[i * 2] = v; blk[i * 2 + 1] = v; }
        rec_push(&r, blk, k); rec_pump(&r); done += k;
    }
    CHECK(r.dropped == 0, "anel perdeu quadros");
    snprintf(path, pn, "%s", r.path);
    CHECK(rec_close(&r) == 0, "rec_close");
}

static int16_t *play_all(const char *path, long *nout, float *len) {
    static Player p;
    *nout = 0; *len = 0;
    if (play_open(&p, path, pring) != 0) return NULL;
    *len = play_length(&p);
    long cap = 40 * SYN_RATE; int16_t *o = malloc((size_t)cap * 4);
    int16_t blk[512 * 2];
    for (int guard = 0; guard < 200000 && p.active; guard++) {
        play_pump(&p);
        int n = play_pull(&p, blk, 512);
        if (*nout + n > cap) break;
        memcpy(o + *nout * 2, blk, (size_t)n * 4); *nout += n;
    }
    play_close(&p);
    return o;
}

static void analyse(const int16_t *o, long n, double *f, double *rms, int *lr_equal) {
    long a = 3000, b = n - 3000; *f = 0; *rms = 0; *lr_equal = 1;
    if (b - a < 1000) return;
    long zc = 0; double s = 0;
    for (long i = a; i < b; i++) {
        if (o[(i - 1) * 2] < 0 && o[i * 2] >= 0) zc++;
        s += (double)o[i * 2] * o[i * 2];
        if (abs(o[i * 2] - o[i * 2 + 1]) > 2) *lr_equal = 0;
    }
    *f = (double)zc / ((double)(b - a) / SYN_RATE); *rms = sqrt(s / (double)(b - a));
}

static void one(const RecFormat *f, double secs) {
    char lab[32], path[96]; rec_format_label(f, lab, sizeof lab);
    record(f, secs, path, sizeof path);
    struct stat st; CHECK(stat(path, &st) == 0, "arquivo nao existe");
    long n; float len; int16_t *o = play_all(path, &n, &len);
    CHECK(o != NULL, "%s: nao tocou", lab);
    if (!o) return;
    double exp = secs * SYN_RATE, tol = f->fmt == FMT_MP3 ? 0.09 * SYN_RATE : 3;
    float fsecs = 0; CHECK(rec_file_info(path, &fsecs) == 0, "%s: rec_file_info", lab);
    CHECK(fabs((double)n - exp) <= tol, "%s: quadros tocados %ld esperado %.0f", lab, n, exp);
    CHECK(fabs(fsecs - secs) < (f->fmt == FMT_MP3 ? 0.08 : 0.001), "%s: duracao %.4f esperada %.4f", lab, fsecs, secs);
    if (secs >= 0.5) {
        double fr, rms; int lr; analyse(o, n, &fr, &rms, &lr);
        printf("  %-12s %.2fs  %6.1f Hz  rms %6.1f  tocou %ld quadros  %ld bytes\n", lab, secs, fr, rms, n, (long)st.st_size);
        CHECK(fabs(fr - 1000.0) <= 8.0, "%s: freq %.1f", lab, fr);
        CHECK(fabs(rms - 7071.0) < 120.0, "%s: rms %.1f", lab, rms);
        CHECK(lr, "%s: L != R", lab);
        if (f->fmt == FMT_MP3) {
            double kb = (double)st.st_size * 8.0 / secs / 1000.0;
            CHECK(kb > f->kbps * 0.9 && kb < f->kbps * 1.15, "%s: bitrate real %.1f", lab, kb);
        }
    } else printf("  %-12s %.2fs  tocou %ld quadros (curto)\n", lab, secs, n);
    free(o);
    if (f->fmt == FMT_MP3 && getenv("REC_FFMPEG")) {                 /* opcional: confere com um decodificador de terceiros */
        char cmd[256]; snprintf(cmd, sizeof cmd, "ffmpeg -v error -i %s -f null - 2>&1 | grep -c . | grep -qx 0", path);
        CHECK(system(cmd) == 0, "%s: ffmpeg reclamou", lab);
    }
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    mkdir("build", 0777);
    int quick = getenv("REC_QUICK") != NULL;
    const double L = quick ? 0.6 : 1.0;
    printf("WAV\n");
    static const uint32_t rates[] = { SYN_RATE, 44100, 48000 };
    for (int b = 16; b <= 24; b += 8) for (int i = 0; i < 3; i++) { RecFormat f = { FMT_WAV, 192, b, rates[i] }; one(&f, L); }
    printf("MP3\n");
    static const int kb[] = { 64, 96, 128, 160, 192, 256, 320 };
    for (int i = 0; i < 7; i++) { if (quick && i % 3) continue; RecFormat f = { FMT_MP3, kb[i], 16, 44100 }; one(&f, L); }
    printf("curtos\n");
    { RecFormat f = { FMT_WAV, 192, 16, SYN_RATE }; one(&f, 0.05); one(&f, 0.01); }
    { RecFormat f = { FMT_MP3, 128, 16, 44100 }; one(&f, 0.05); one(&f, 0.01); }
    printf("vazio\n");
    { RecFormat f = { FMT_MP3, 128, 16, 44100 }; Rec r; CHECK(rec_open(&r, "build", SYN_RATE, ring, &f) == 0, "open"); CHECK(rec_close(&r) == 0, "close mp3 vazio"); }
    { RecFormat f = { FMT_WAV, 192, 24, 48000 }; Rec r; CHECK(rec_open(&r, "build", SYN_RATE, ring, &f) == 0, "open"); CHECK(rec_close(&r) == 0, "close wav vazio"); }
    /* nomes: .wav e .mp3 nao colidem */
    { Rec r; RecFormat w = { FMT_WAV, 192, 16, SYN_RATE }, m = { FMT_MP3, 128, 16, 44100 };
      rec_open(&r, "build", SYN_RATE, ring, &w); char a[96]; snprintf(a, sizeof a, "%s", r.path); rec_close(&r);
      rec_open(&r, "build", SYN_RATE, ring, &m); CHECK(strcmp(a, r.path) != 0 && rec_is_mp3(r.path) && !rec_is_mp3(a), "numeracao"); rec_close(&r); }
    /* arquivos lixo nao quebram */
    { FILE *f = fopen("build/lixo.mp3", "wb"); for (int i = 0; i < 5000; i++) fputc(rand(), f); fclose(f);
      f = fopen("build/lixo.wav", "wb"); for (int i = 0; i < 5000; i++) fputc(rand(), f); fclose(f);
      static Player p; CHECK(play_open(&p, "build/lixo.mp3", pring) != 0, "lixo mp3"); CHECK(play_open(&p, "build/lixo.wav", pring) != 0, "lixo wav"); }
    printf(fails ? "test_rec: %d FALHAS\n" : "test_rec: ok\n", fails);
    return fails != 0;
}
