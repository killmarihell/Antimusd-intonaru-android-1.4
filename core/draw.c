/* Primitivas extraidas do ui.c do 3DS (ver draw.h). */
#include "draw.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

uint16_t mulc(uint16_t c, int f) {        /* escurece uma cor RGB565 (f = 0..255) */
    int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    return (uint16_t)(((r * f / 255) << 11) | ((g * f / 255) << 5) | (b * f / 255));
}
uint16_t dimc(uint16_t c, int f) {
    if (!g_skin->light) return mulc(c, f);
    uint16_t b = g_skin->bg;                 /* skin clara: apagado = tom claro do fundo */
    int cr = (c >> 11) & 31, cg = (c >> 5) & 63, cb = c & 31, br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    int e = f * 2 > 255 ? 255 : f * 2;       /* o dobro de "presenca", senao some no fundo claro */
    return (uint16_t)(((br + (cr - br) * e / 255) << 11) | ((bg + (cg - bg) * e / 255) << 5) | (bb + (cb - bb) * e / 255));
}
uint16_t rgb3(const uint8_t c[3]) { return RGB(c[0], c[1], c[2]); }

/* ---------------- primitivas ---------------- */
/* VFD / matriz de LED: grade de pontos sobre os paineis graficos. Cada pixel em x%3==2 ou y%3==2 escurece (1.1: ~31% de brilho),
 * o resto fica aceso: o desenho vira uma matriz de lampadas. Opera no RGB565 do framebuffer, sem multiplicacoes. */
void vfd_mask(Surf *s, int x, int y, int w, int h) {
    if (!g_skin->mask) return;               /* skins claras nao usam a matriz de pontos */
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > s->w) w = s->w - x;
    if (y + h > s->h) h = s->h - y;
    if (w <= 0 || h <= 0) return;
    for (int i = 0; i < w; i++) {
        uint16_t *p = s->px + (x + i) * s->h + (s->h - y - h);
        int colgap = ((x + i) % 3) == 2;
        for (int j = 0; j < h; j++) {                       /* j = 0 e a linha mais baixa (y + h - 1) */
            int yy = y + h - 1 - j;
            if (colgap || (yy % 3) == 2) { uint16_t c = p[j]; p[j] = (uint16_t)(((c >> 2) & 0x39E7) + ((c >> 4) & 0x0861)); }   /* 1.1: ~31% (antes ~62%) */
        }
    }
}
int inr(R r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

void fillrect(Surf *s, int x, int y, int w, int h, uint16_t c) {
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > s->w) w = s->w - x;
    if (y + h > s->h) h = s->h - y;
    if (w <= 0 || h <= 0) return;
    for (int i = 0; i < w; i++) {              /* colunas sao contiguas no 3DS */
        uint16_t *p = s->px + (x + i) * s->h + (s->h - y - h);
        for (int j = 0; j < h; j++) p[j] = c;
    }
}
void rrect(Surf *s, R r, uint16_t c) {   /* retangulo com cantos cortados */
    if (r.w < 4 || r.h < 4) { fillrect(s, r.x, r.y, r.w, r.h, c); return; }
    fillrect(s, r.x + 1, r.y, r.w - 2, r.h, c);
    fillrect(s, r.x, r.y + 1, r.w, r.h - 2, c);
}
void rframe(Surf *s, R r, uint16_t c) {  /* contorno de 1 px com cantos cortados */
    fillrect(s, r.x + 1, r.y, r.w - 2, 1, c); fillrect(s, r.x + 1, r.y + r.h - 1, r.w - 2, 1, c);
    fillrect(s, r.x, r.y + 1, 1, r.h - 2, c); fillrect(s, r.x + r.w - 1, r.y + 1, 1, r.h - 2, c);
}
void disc(Surf *s, int cx, int cy, int r, uint16_t c) {
    for (int dy = -r; dy <= r; dy++) {
        int w = (int)sqrtf((float)(r * r - dy * dy) + 0.5f);
        fillrect(s, cx - w, cy + dy, 2 * w + 1, 1, c);
    }
}
void tri(Surf *s, int cx, int cy, int r, int dir, uint16_t c) {   /* seta: dir -1 esquerda, +1 direita */
    for (int i = 0; i <= r; i++) {
        int x = dir > 0 ? cx - r / 2 + i : cx + r / 2 - i;
        fillrect(s, x, cy - (r - i), 1, 2 * (r - i) + 1, c);
    }
}

/* fonte 5x7 (colunas, bit0 = topo), ASCII 32..90 */
static const uint8_t font[59][5] = {
 {0,0,0,0,0},{0,0,0x5F,0,0},{0,7,0,7,0},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},
 {0x23,0x13,8,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0,5,3,0,0},{0,0x1C,0x22,0x41,0},{0,0x41,0x22,0x1C,0},
 {0x14,8,0x3E,8,0x14},{8,8,0x3E,8,8},{0,0x50,0x30,0,0},{8,8,8,8,8},{0,0x60,0x60,0,0},{0x20,0x10,8,4,2},
 {0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
 {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},
 {0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E},{0,0x36,0x36,0,0},{0,0x56,0x36,0,0},
 {8,0x14,0x22,0x41,0},{0x14,0x14,0x14,0x14,0x14},{0,0x41,0x22,0x14,8},{2,1,0x51,9,6},{0x32,0x49,0x79,0x41,0x3E},
 {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},
 {0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},
 {0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x0C,2,0x7F},
 {0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},
 {0x7F,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},{0x3F,0x40,0x40,0x40,0x3F},
 {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}
};
/* minusculas 5x8 (bit0 = topo; a linha 7 e a "perna" de g j p q y). Usadas so quando a skin tem lower = 1. */
static const uint8_t font_lc[26][5] = {
 {0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},
 {0x08,0x7E,0x09,0x01,0x02},{0x18,0xA4,0xA4,0xA4,0x7C},{0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x40,0x80,0x84,0x7D,0x00},
 {0x7F,0x10,0x28,0x44,0x00},{0x00,0x41,0x7F,0x40,0x00},{0x7C,0x04,0x18,0x04,0x78},{0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},
 {0xFC,0x24,0x24,0x24,0x18},{0x18,0x24,0x24,0x18,0xFC},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},{0x04,0x3F,0x44,0x40,0x20},
 {0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},{0x44,0x28,0x10,0x28,0x44},{0x1C,0xA0,0xA0,0xA0,0x7C},
 {0x44,0x64,0x54,0x4C,0x44}
};
/*FONT_PUNK*/
static const uint8_t font_punk[36][5] = {   /* 0-9 A-Z, gerada por host/make_font.py */
 {0x7F,0x51,0x49,0x45,0x7F},{0x44,0x42,0x7F,0x40,0x40},{0x71,0x49,0x49,0x49,0x46},{0x41,0x49,0x49,0x49,0x36},{0x0F,0x08,0x08,0x7E,0x08},{0x4F,0x49,0x49,0x49,0x31},
 {0x3E,0x49,0x49,0x49,0x31},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},{0x46,0x49,0x49,0x49,0x3E},{0x7C,0x12,0x11,0x12,0x7C},{0x7F,0x49,0x49,0x49,0x36},
 {0x3E,0x41,0x41,0x41,0x41},{0x7F,0x41,0x63,0x14,0x08},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x39},{0x7F,0x08,0x08,0x08,0x7F},
 {0x41,0x41,0x7F,0x41,0x41},{0x20,0x40,0x40,0x40,0x3F},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x06,0x08,0x30,0x7F},
 {0x3E,0x41,0x41,0x41,0x3E},{0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
 {0x3F,0x40,0x40,0x40,0x3F},{0x0F,0x30,0x40,0x30,0x0F},{0x7F,0x20,0x18,0x20,0x7F},{0x41,0x36,0x08,0x36,0x41},{0x01,0x06,0x78,0x06,0x01},{0x61,0x51,0x49,0x45,0x43}
};
/*END_FONT_PUNK*/
static int g_tall = 1;                       /* 2 = letras com o dobro da altura (nomes dos cards) */
void glyph(Surf *s, int x, int y, int sc, uint16_t c, char ch) {
    const Skin *k = g_skin;
    if (k->lower) { if (ch >= 'A' && ch <= 'Z') ch += 32; }
    else if (ch >= 'a' && ch <= 'z') ch -= 32;
    if (ch == '_') { fillrect(s, x, y + 7 * sc, 5 * sc, sc, c); return; }
    const uint8_t *g; int rows = 7;
    if (ch >= 'a' && ch <= 'z') { g = font_lc[ch - 'a']; rows = 8; }
    else { if (ch < 32 || ch > 90) ch = '?'; g = font[ch - 32]; }
    if (k->font == FONT_PUNK) { if (ch >= '0' && ch <= '9') g = font_punk[ch - '0']; else if (ch >= 'A' && ch <= 'Z') g = font_punk[10 + ch - 'A']; }
    int bw = sc, bh = sc;
    if (k->font == FONT_BOLD || k->font == FONT_PUNK) { bw = sc + (sc >= 2); bh = sc + 1; }      /* "gorda": cada ponto aumenta 1 px para a direita (sc>=2) e para baixo */
    for (int col = 0; col < 5; col++)
        for (int row = 0; row < rows; row++)
            if (g[col] & (1 << row)) fillrect(s, x + col * sc, y + row * sc * g_tall, bw, bh + (g_tall - 1) * sc, c);
}

/* UTF-8 so para os acentos do portugues (bytes C3 xx): devolve a letra base e o acento (1 agudo, 2 til, 3 circunflexo) */
static char next_ch(const char **t, int *acc) {
    const unsigned char *p = (const unsigned char *)*t; *acc = 0;
    if (p[0] == 0xC3 && p[1]) {
        unsigned c = p[1] | 0x20u; *t += 2;
        switch (c) {
        case 0xA1: *acc = 1; return 'A';  case 0xA2: *acc = 3; return 'A';  case 0xA3: *acc = 2; return 'A';
        case 0xA9: *acc = 1; return 'E';  case 0xAA: *acc = 3; return 'E';  case 0xAD: *acc = 1; return 'I';
        case 0xB3: *acc = 1; return 'O';  case 0xB4: *acc = 3; return 'O';  case 0xB5: *acc = 2; return 'O';
        case 0xBA: *acc = 1; return 'U';  case 0xA7: return 'C';
        default: return '?';
        }
    }
    *t += 1; return (char)p[0];
}
static int nchars(const char *t) { int n = 0, a; while (*t) { next_ch(&t, &a); n++; } return n; }
static void put(Surf *s, int x, int y, int sc, uint16_t c, char ch, int acc) {
    static const signed char mk[4][4][2] = { { {0,0} }, { {3,-2},{2,-1},{3,-2},{2,-1} }, { {1,-1},{2,-2},{3,-1},{4,-2} }, { {1,-1},{2,-2},{3,-1},{2,-2} } };
    glyph(s, x, y, sc, c, ch);
    if (acc) for (int i = 0; i < 4; i++) fillrect(s, x + mk[acc][i][0] * sc, y + mk[acc][i][1] * sc * g_tall, sc, sc * g_tall, c);
}

/* texto cortado pela largura maxima maxw (px). Se cortou, o ultimo caractere vira '.'. Devolve a largura usada. */
int textfit(Surf *s, int x, int y, int sc, uint16_t c, const char *t, int maxw) {
    int cap = maxw / (6 * sc), n = nchars(t);
    if (cap <= 0) return 0;
    int cut = n > cap;
    int m = cut ? cap : n;
    for (int i = 0; i < m; i++) { int acc; char ch = next_ch(&t, &acc); if (cut && i == m - 1) { ch = '.'; acc = 0; } put(s, x + i * 6 * sc, y, sc, c, ch, acc); }
    return m * 6 * sc - sc;
}
int fitw(int sc, const char *t, int maxw) {         /* largura que textfit usaria */
    int cap = maxw / (6 * sc), n = nchars(t);
    if (cap <= 0) return 0;
    return (n > cap ? cap : n) * 6 * sc - sc;
}
void texttall(Surf *s, int cx, int y, uint16_t c, const char *t, int maxw) { g_tall = 2; textc(s, cx, y, 1, c, t, maxw); g_tall = 1; }
/* centralizado; se nao couber, vira letreiro (anda uma letra a cada 6 quadros) */
void textc(Surf *s, int cx, int y, int sc, uint16_t c, const char *t, int maxw);
void textmarq(Surf *s, int cx, int y, int sc, uint16_t c, const char *t, int maxw, unsigned frame) {
    int cap = maxw / (6 * sc), n = nchars(t);
    if (cap <= 0) return;
    if (n <= cap) { textc(s, cx, y, sc, c, t, maxw); return; }
    int loop = n + 3, off = (int)((frame / 6u) % (unsigned)loop), x = cx - (cap * 6 * sc - sc) / 2;
    for (int i = 0; i < cap; i++) {
        int k = (off + i) % loop, acc = 0; char ch = ' ';
        if (k < n) { const char *p = t; for (int j = 0; j <= k; j++) ch = next_ch(&p, &acc); }
        put(s, x + i * 6 * sc, y, sc, c, ch, acc);
    }
}
void textc(Surf *s, int cx, int y, int sc, uint16_t c, const char *t, int maxw) {   /* centralizado em cx */
    int w = fitw(sc, t, maxw);
    textfit(s, cx - w / 2, y, sc, c, t, maxw);
}
void textr(Surf *s, int rx, int y, int sc, uint16_t c, const char *t, int maxw) {   /* alinhado a direita em rx */
    int w = fitw(sc, t, maxw);
    textfit(s, rx - w, y, sc, c, t, maxw);
}
void textbox(Surf *s, R r, int sc, uint16_t c, const char *t) {   /* centro do retangulo */
    textc(s, r.x + r.w / 2, r.y + (r.h - 7 * sc) / 2, sc, c, t, r.w - 4);
}

void button(Surf *s, R r, const char *t, uint16_t bg, uint16_t fg, uint16_t border) {
    rrect(s, r, bg); rframe(s, r, border); textbox(s, r, 1, fg, t);
}

void vumeter(Surf *s, int x, int y, int nseg, int pitch, int segw, int h, float v) {
    int lit = (int)(v * (float)nseg + 0.5f);
    for (int i = 0; i < nseg; i++) {
        uint16_t on = i < nseg * 2 / 3 ? K_GREEN : (i < nseg * 6 / 7 ? K_YELL : K_RED);
        fillrect(s, x + i * pitch, y, segw, h, i < lit ? on : dimc(on, 34));
    }
}
void segbar(Surf *s, int x, int y, int w, int h, float v, uint16_t on) {
    int n = w / 4, lit = (int)(v * (float)n + 0.5f);
    for (int i = 0; i < n; i++) fillrect(s, x + i * 4, y, 3, h, i < lit ? on : dimc(on, 34));
}
void mmss(char *b, size_t n, float secs) {
    int t = (int)secs; snprintf(b, n, "%02d:%02d", t / 60 % 100, t % 60);
}
float clamp01(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }
