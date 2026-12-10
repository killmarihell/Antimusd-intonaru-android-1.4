/* Passo 2: nucleo do app no PC. */
#include "app.h"
#include "goetia.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FALHOU: " __VA_ARGS__); printf("\n"); } } while (0)

static double run_rms(App *a, int blocks, int *peak) {
    static int16_t buf[APP_BLOCK * 2];
    double sq = 0; int n = 0, pk = 0;
    for (int b = 0; b < blocks; b++) {
        app_audio(a, buf, APP_BLOCK);
        app_pump(a);
        for (int i = 0; i < APP_BLOCK * 2; i++) { sq += (double)buf[i] * buf[i]; n++; if (abs(buf[i]) > pk) pk = abs(buf[i]); }
    }
    if (peak) *peak = pk;
    return sqrt(sq / n) / 32768.0;
}

int main(int argc, char **argv) {
    char dir[256]; snprintf(dir, sizeof dir, "%s/appdata", argc > 1 ? argv[1] : "build");
    char cmd[300]; snprintf(cmd, sizeof cmd, "rm -rf '%s'", dir); if (system(cmd)) return 1;
    static App a;
    app_init(&a, dir, 1234);
    CHECK(!a.running, "deveria abrir parado");
    CHECK(a.preset == 15 && a.card == 29, "preset inicial");
    CHECK(run_rms(&a, 20, NULL) == 0.0, "parado nao pode soar");
    app_toggle_run(&a);
    CHECK(run_rms(&a, 40, NULL) > 0.01, "start sem som");
    app_toggle_run(&a);
    run_rms(&a, 2, NULL);
    CHECK(run_rms(&a, 10, NULL) == 0.0, "stop nao silenciou");

    /* 30 cards: todos soam, sao estaveis e diferentes entre si */
    static float pv[APP_NCARDS][P_COUNT];
    app_toggle_run(&a);
    double lo = 9, hi = 0; int quiet = 0;
    for (int k = 0; k < APP_NCARDS; k++) {
        app_load_card(&a, k); memcpy(pv[k], a.patch, sizeof pv[k]);
        synth_init(&a.synth, 77);
        run_rms(&a, 10, NULL);
        double r = run_rms(&a, 150, NULL);
        if (r < lo) lo = r;
        if (r > hi) hi = r;
        if (r < 0.03) { char nm[32]; app_card_name(k, nm, sizeof nm); printf("  card baixo: %d %s rms %.4f\n", k, nm, r); quiet++; }
    }
    printf("30 cards: rms %.3f .. %.3f\n", lo, hi);
    CHECK(quiet == 0, "%d cards quase mudos", quiet);
    for (int k = 0; k < APP_NCARDS; k++) {
        app_load_card(&a, k);
        CHECK(!memcmp(pv[k], a.patch, sizeof pv[k]), "card %d nao e estavel", k);
        for (int j = 0; j < k; j++) CHECK(memcmp(pv[k], pv[j], sizeof pv[k]), "cards %d e %d iguais", j, k);
    }
    app_load_card(&a, 29); app_step_card(&a, 1); CHECK(a.card == 0, "volta do ultimo ao primeiro");

    /* GAIN: 0 = mudo; 200% sobe sem estourar */
    app_load_card(&a, 29); a.patch[P_VOL] = 0.5f;
    int pk;
    synth_init(&a.synth, 5); a.gain = 0.5f; run_rms(&a, 10, NULL); double r1 = run_rms(&a, 60, NULL);
    synth_init(&a.synth, 5); a.gain = 1.0f; run_rms(&a, 10, NULL); double r2 = run_rms(&a, 60, &pk);
    a.gain = 0.0f; run_rms(&a, 2, NULL); double r0 = run_rms(&a, 10, NULL);
    a.gain = 0.5f;
    printf("gain 0/100/200%%: %.3f %.3f %.3f (pico %d)\n", r0, r1, r2, pk);
    CHECK(r0 == 0.0 && r2 > r1 * 1.15 && pk <= 32440, "gain");

    /* gravar -> aparece na lista -> renomear -> tocar com o synth parado -> apagar */
    CHECK(app_rec_toggle(&a) == 0, "rec start");
    run_rms(&a, 100, NULL);
    CHECK(app_rec_seconds(&a) > 1.4f, "rec nao conta");
    app_rec_toggle(&a);
    CHECK(a.nfiles == 1 && a.files[0].secs > 1.4f, "lista de arquivos (%d)", a.nfiles);
    CHECK(app_rename(&a, "  meu/ruido. ") == 1 && !strcmp(a.files[0].name, "meu_ruido.wav"), "rename: %s", a.files[0].name);
    app_toggle_run(&a); run_rms(&a, 3, NULL);
    app_play_toggle(&a);
    CHECK(run_rms(&a, 30, NULL) > 0.01, "reproducao muda");
    run_rms(&a, 100, NULL); app_tick(&a, 0);
    CHECK(!a.player.fp, "reproducao nao parou sozinha");
    app_rec_toggle(&a); run_rms(&a, 5, NULL);
    app_background(&a);
    CHECK(!a.rec.fp && !a.running && a.nfiles == 2, "background fecha gravacao (%d)", a.nfiles);
    a.fsel = 0; CHECK(app_delete(&a) && a.nfiles == 1, "apagar");

    /* 1.1: gravar em MP3 pelo app; lista, duracao e renomear (extensao preservada); tocar */
    a.recfmt = FMT_MP3; a.mp3_i = 2;                                   /* 128 kbps */
    app_toggle_run(&a); run_rms(&a, 3, NULL);
    CHECK(app_rec_toggle(&a) == 0 && rec_is_mp3(a.rec.path), "rec mp3 start");
    run_rms(&a, 100, NULL); app_rec_toggle(&a);
    int im = -1; for (int i = 0; i < a.nfiles; i++) if (rec_is_mp3(a.files[i].name)) im = i;
    CHECK(im >= 0 && a.files[im].secs > 1.3f && a.files[im].secs < 1.7f, "lista mp3 (%d, %.2fs)", im, im >= 0 ? a.files[im].secs : -1.f);
    a.fsel = im; CHECK(app_rename(&a, "meu mp3") == 1, "rename mp3");
    for (int i = 0; i < a.nfiles; i++) if (!strcmp(a.files[i].name, "meu mp3.mp3")) im = i;
    CHECK(rec_is_mp3(a.files[a.fsel].name) && !strcmp(a.files[a.fsel].name, "meu mp3.mp3"), "extensao preservada: %s", a.files[a.fsel].name);
    app_play_toggle(&a); CHECK(a.player.fp && a.player.mp3, "toca mp3");
    CHECK(run_rms(&a, 30, NULL) > 0.01, "reproducao mp3 muda");
    app_play_stop(&a);
    a.recfmt = FMT_WAV; a.wav_bits_i = 1; a.wav_rate_i = 2;            /* WAV 24 bits 48 kHz */
    CHECK(app_rec_toggle(&a) == 0, "rec wav24 start"); run_rms(&a, 20, NULL); app_rec_toggle(&a);
    { RecFormat rf; app_rec_format(&a, &rf); char lb[24]; rec_format_label(&rf, lb, sizeof lb); CHECK(!strcmp(lb, "WAV 24B 48K"), "rotulo %s", lb); }
    app_toggle_run(&a);
    for (int i = a.nfiles - 1; i >= 0; i--) { a.fsel = i; app_delete(&a); }

    /* ajustes sobrevivem a reabrir (incluindo os novos da 1.1) */
    a.recfmt = FMT_MP3; a.mp3_i = 6; a.wav_bits_i = 1; a.wav_rate_i = 1; a.skin = 1;
    a.gain = 0.75f; a.lite = 1; a.automut = 2; a.patch[P_VOL] = 0.33f; app_save_settings(&a);
    static App b; app_init(&b, dir, 99);
    CHECK(b.gain == 0.75f && b.lite == 1 && b.automut == 2 && fabsf(b.patch[P_VOL] - 0.33f) < 1e-6f && !b.running, "settings");
    CHECK(b.recfmt == FMT_MP3 && b.mp3_i == 6 && b.wav_bits_i == 1 && b.wav_rate_i == 1 && b.skin == 1 && b.smooth == 0.35f, "settings 1.1");
    { /* arquivo IMS2 da 1.0 ainda abre, com os campos novos no padrao */
      char pth[320]; snprintf(pth, sizeof pth, "%s/settings.dat", dir);
      struct { uint32_t m; float f[7]; int32_t i[7]; } o = { 0x32534D49u, { 0.9f, 0.4f, 0.1f, 0.7f, 0.6f, 0.5f, 0.2f }, { 1, 1, 3, 2, 1, 1, 1 } };
      FILE *fo = fopen(pth, "wb"); fwrite(&o, sizeof o, 1, fo); fclose(fo);
      static App c; app_init(&c, dir, 7);
      CHECK(c.gain == 0.7f && c.damage == 0.4f && c.automut == 3 && c.recfmt == FMT_WAV && c.mp3_i == 4 && c.skin == 0 && c.smooth == 0.35f, "settings 1.0 (IMS2)"); }

    /* AUTO-MUT */
    app_toggle_run(&b); app_tick(&b, 0); app_tick(&b, 25000);
    CHECK(b.modified, "automut");
    printf(bad ? "APP: %d FALHAS\n" : "APP: TUDO OK\n", bad);
    return bad != 0;
}
