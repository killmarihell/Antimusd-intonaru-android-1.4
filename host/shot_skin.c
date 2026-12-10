/* Capturas do tema ANTIMUSICA (skin 1) para olhar: ./shot_skin <pasta>  -> pasta/skin_*.ppm (converter com PIL) */
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
static App a; static Ui u; static uint16_t *fb, *out; static Surf s; static long long now = 1000;
static void frame(void) { static int16_t b[APP_BLOCK * 2]; app_audio(&a, b, APP_BLOCK); app_audio(&a, b, APP_BLOCK); app_pump(&a); now += 33; ui_draw(&u, &a, &s, now); }
static void shot(const char *dir, const char *n) {
    frame(); ui_blit(&s, out, s.w); char p[300]; snprintf(p, sizeof p, "%s/skin_%s.ppm", dir, n);
    FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", s.w, s.h);
    for (int i = 0; i < s.w * s.h; i++) { uint16_t c = out[i]; unsigned char rgb[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3) }; fwrite(rgb, 1, 3, f); }
    fclose(f);
}
static void tap(int x, int y) { ui_touch(&u, &a, 0, UI_DOWN, x, y, now); frame(); ui_touch(&u, &a, 0, UI_UP, x, y, now); }
int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "."; char d2[300]; snprintf(d2, sizeof d2, "%s/skindata", dir);
    ui_init(&u); ui_set_height(&u, 860); s.w = UI_W; s.h = u.h; u.intro = 0;
    fb = malloc(sizeof(uint16_t) * UI_W * 1000); out = malloc(sizeof(uint16_t) * UI_W * 1000); s.px = fb;
    app_init(&a, d2, 42); a.skin = 1;
    shot(dir, "1_stopped"); tap(130, 800); for (int i = 0; i < 20; i++) frame(); shot(dir, "2_playing");
    tap(150, 43); shot(dir, "3_cards_a"); for (int i = 0; i < 7; i++) frame(); shot(dir, "3_cards_b"); for (int i = 0; i < 3; i++) frame(); shot(dir, "3_cards_c");
    tap(50, 43); a.card = -1; app_load_card(&a, 9); for (int i = 0; i < 20; i++) frame(); shot(dir, "2_long");
    tap(250, 43); shot(dir, "4_tapes"); tap(350, 43); shot(dir, "5_set");
    return 0;
}
