/* Primitivas de desenho extraidas SEM mudanca do ui.c do 3DS. A paleta K_* agora vem da skin ativa (skin.h); skin 0 = a original. */
#ifndef DRAW_H
#define DRAW_H
#include <stdint.h>
#include <stddef.h>
#include "surf.h"
#include "skin.h"        /* RGB, K_* (cores da skin ativa), FONT_* */

typedef struct { int x, y, w, h; } R;

uint16_t mulc(uint16_t c, int f);
uint16_t dimc(uint16_t c, int f);          /* "apagado": escurece (fundo escuro) ou mistura com o fundo (skin clara) */
uint16_t rgb3(const uint8_t c[3]);
void vfd_mask(Surf *s, int x, int y, int w, int h);
int inr(R r, int x, int y);
void fillrect(Surf *s, int x, int y, int w, int h, uint16_t c);
void rrect(Surf *s, R r, uint16_t c);
void rframe(Surf *s, R r, uint16_t c);
void disc(Surf *s, int cx, int cy, int r, uint16_t c);
void tri(Surf *s, int cx, int cy, int r, int dir, uint16_t c);
void glyph(Surf *s, int x, int y, int sc, uint16_t c, char ch);
int textfit(Surf *s, int x, int y, int sc, uint16_t c, const char *t, int maxw);
void textmarq(Surf *s, int cx, int y, int sc, uint16_t c, const char *t, int maxw, unsigned frame);
void texttall(Surf *s, int cx, int y, uint16_t c, const char *t, int maxw);
int fitw(int sc, const char *t, int maxw);
void textc(Surf *s, int cx, int y, int sc, uint16_t c, const char *t, int maxw);
void textr(Surf *s, int rx, int y, int sc, uint16_t c, const char *t, int maxw);
void textbox(Surf *s, R r, int sc, uint16_t c, const char *t);
void button(Surf *s, R r, const char *t, uint16_t bg, uint16_t fg, uint16_t border);
void vumeter(Surf *s, int x, int y, int nseg, int pitch, int segw, int h, float v);
void segbar(Surf *s, int x, int y, int w, int h, float v, uint16_t on);
void mmss(char *b, size_t n, float secs);
float clamp01(float x);
#endif
