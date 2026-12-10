#include "../core/ui.c"
#include <stdio.h>
#include <stdlib.h>
static App a; static Ui u; static Surf s; static uint16_t *fb, *out; static long long now = 1000;
static void frame(void) { static int16_t b[APP_BLOCK*2]; app_audio(&a,b,APP_BLOCK); app_audio(&a,b,APP_BLOCK); app_pump(&a); now += 33; ui_draw(&u,&a,&s,now); }
static void shot(const char *name) {
    frame(); ui_blit(&s, out, s.w);
    char p[200]; snprintf(p, sizeof p, "mock_%s.ppm", name); FILE *f = fopen(p, "wb"); fprintf(f, "P6\n%d %d\n255\n", s.w, s.h);
    for (int i = 0; i < s.w*s.h; i++) { uint16_t c = out[i]; unsigned char rgb[3] = {(unsigned char)((c>>11)<<3),(unsigned char)(((c>>5)&63)<<2),(unsigned char)((c&31)<<3)}; fwrite(rgb,1,3,f);} fclose(f);
}
int main(void) {
    fb = malloc(UI_W*UI_HMAX*2); out = malloc(UI_W*UI_HMAX*2); s.px = fb;
    ui_init(&u); ui_set_height(&u, 860); s.w = UI_W; s.h = u.h; u.intro = 0;
    system("rm -rf mockdata"); app_init(&a, "mockdata", 42); a.skin = 1;
    FILE *j = fopen("geom.txt", "w");
    for (int i = 0; i < 30; i++) { R r = r_card(&u, i); fprintf(j, "card %d %d %d %d\n", r.x, r.y, r.w, r.h - 18); }
    fprintf(j, "panel 8 %d 132 132\nH %d\n", 26 + TOP_Y - 24, s.h); fclose(j);
    u.page = PG_HSH; a.running = 1; for (int i = 0; i < 25; i++) frame(); shot("playing");
    u.page = PG_CDXH; a.card = 15; shot("cards");
    for (int n = 0; n < 3; n++) { app_rec_toggle(&a); for (int i = 0; i < 6; i++) frame(); app_rec_toggle(&a); }
    u.page = PG_WAV; shot("wav");
    u.page = PG_SET; shot("set");
    u.page = PG_HSH; u.sub = 1; u.module = 1; shot("edit");
    return 0;
}
