/* INTONARUMORI - skins (1.1). Uma skin define TUDO que e estetico: cores, fonte, mascara VFD, nomes dos 30 cards e rotulos.
 * A skin 0 e a ORIGINAL da 1.0 e tem que continuar identica pixel a pixel (host/golden_skin0.md5).
 * As skins 1 e 2 sao ORIGINAIS do projeto (um clima de gato preguicoso e de cachorrinho sonhador); nao ha personagem
 * de terceiros, nem nomes registrados. Ver HANDOFF.md secao 12. */
#ifndef SKIN_H
#define SKIN_H
#include <stdint.h>
#include <stddef.h>
#include "goetia.h"

#define RGB(r,g,b) ((uint16_t)((((r)>>3)<<11) | (((g)>>2)<<5) | ((b)>>3)))

enum { FONT_STD, FONT_BOLD, FONT_TYPE, FONT_PUNK };     /* 5x7 normal / "gorda" (celulas aumentadas) / maquina de escrever (minusculas 5x8) / punk (angular e gorda, so 0-9 A-Z) */

/* rotulos que uma skin pode renomear (NULL = texto original) */
enum { LB_TAB0, LB_TAB1, LB_TAB2, LB_TAB3, LB_START, LB_STOP, LB_REC, LB_PLAYING, LB_STOPPED,
       LB_MUTATE, LB_SUMMON, LB_EDIT, LB_BURST, LB_MUTE, LB_VOLUME, LB_GAIN, LB_LEVEL, LB_COUNT };

#define SKIN_NCARDS 30
#define K_ON (skin_index() ? K_BG : K_WHITE)   /* texto sobre botao cheio */
#define ART_FRAMES 3                         /* quadros por card (host/make_art.py); art_tiles guarda tons 0/1/2 */
extern const uint8_t art_tiles[], art_symbol[];  /* core/artdata.c */

typedef struct {
    const char *id;                           /* nome mostrado na tela SET */
    uint16_t bg, panel, panel2, grid, dot, white, grey, green, lime, yell, amber, red, soft, off;
    uint8_t  art_bg[3], art_mesh[3];          /* fundo e malha do vidro nos paineis de arte */
    uint8_t  ink[7][3];                       /* tintas da arte, na ordem: G L W A R W2 W3 (ver art.c: sk()) */
    int font, lower;                          /* FONT_*, 1 = mostra tudo em minusculas */
    int mask;                                 /* 1 = mascara de matriz de pontos VFD (so faz sentido em fundo escuro) */
    int light;                                /* 1 = fundo claro (tintas escuras, sem "brilho" branco, escurecer = misturar com o fundo) */
    const char *lab[LB_COUNT];
    const char *card[SKIN_NCARDS];            /* nomes dos 30 cards (= os 30 demonios, na mesma ordem); NULL = nomes originais */
    const char *rank[7];                      /* legenda sob o sigilo, do mais calmo ao mais caotico (7 = GOETIA_RANK_COUNT); NULL = original */
    const goetia_demon_t *emblems;            /* 30 emblemas proprios no lugar dos sigilos (mesmo formato); NULL = sigilos originais */
} Skin;

extern const Skin *g_skin;                    /* skin ativa (so a thread da tela usa) */
#define K_BG     (g_skin->bg)
#define K_PANEL  (g_skin->panel)
#define K_PANEL2 (g_skin->panel2)
#define K_GRID   (g_skin->grid)
#define K_DOT    (g_skin->dot)
#define K_WHITE  (g_skin->white)              /* cor do texto forte (em fundo claro e escura) */
#define K_GREY   (g_skin->grey)
#define K_GREEN  (g_skin->green)
#define K_LIME   (g_skin->lime)
#define K_YELL   (g_skin->yell)
#define K_AMBER  (g_skin->amber)
#define K_RED    (g_skin->red)

int         skin_count(void);
void        skin_set(int i);                  /* fora da faixa = 0 */
int         skin_index(void);
const char *skin_name(int i);
const char *skin_lab(int lb);                 /* rotulo da skin ativa (ou o original) */
void        skin_demon_name(int d, char *out, size_t n);   /* nome do demonio/card d (0..29) na skin ativa */
void        skin_short_name(int d, char *out, size_t n);   /* versao curta, para os cards */
const char *skin_rank_name(int rank);                      /* legenda sob o sigilo */
const goetia_demon_t *skin_sigil(int d);                   /* o desenho do card/demonio d (0..29): sigilo original ou emblema da skin */
#endif
