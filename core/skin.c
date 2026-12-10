#include "skin.h"
#include "goetia.h"
#include <stdio.h>
#include <string.h>


/* rotulos originais (quando a skin deixa NULL) */
static const char *const lab_def[LB_COUNT] = {
    "HSH", "CDX-H", "WAV", "SET", "START", "STOP", "REC", "PLAYING", "STOPPED",
    "MUTATE", "SUMMON", "EDIT >", "BURST", "MUTE", "VOLUME", "GAIN", "LEVEL",
};

static const Skin skins[] = {
    /* 0 - ORIGINAL (1.0): preto avermelhado, vermelho VFD, branco rosado. NAO MEXER: tem que ficar identica. */
    {
        "ORIGINAL",
        RGB(6,3,3), RGB(15,6,6), RGB(28,10,10), RGB(120,34,36), RGB(22,8,8), RGB(244,238,236), RGB(190,168,166),
        RGB(255,48,48), RGB(255,226,222), RGB(244,238,236), RGB(255,110,96), RGB(255,40,44), RGB(255,176,170), RGB(11,4,4),
        {6,3,3}, {24,8,8},
        { {255,48,48}, {255,176,170}, {244,238,236}, {255,110,96}, {255,40,44}, {246,240,238}, {255,240,234} },
        FONT_STD, 0, 1, 0,
        { 0 }, { 0 }, { 0 }, 0,
    },
    /* 1 - ANTIMUSICA: preto e branco */
    {
        "ANTIMUSICA",
        RGB(6,6,6), RGB(16,16,16), RGB(38,38,38), RGB(190,190,190), RGB(26,26,26), RGB(246,246,246), RGB(150,150,150),
        RGB(255,255,255), RGB(255,255,255), RGB(214,214,214), RGB(190,190,190), RGB(255,255,255), RGB(170,170,170), RGB(12,12,12),
        {6,6,6}, {26,26,26},
        { {255,255,255}, {200,200,200}, {246,246,246}, {190,190,190}, {255,255,255}, {250,250,250}, {255,255,255} },
        FONT_PUNK, 0, 1, 0,
        { "WALL", "CARDS", "TAPES", "SET", "START", "STOP", "REC", "NOISE", "SILENCE",
          "CORRODE", "CHAOS", "EDIT >", "BURST", "MUTE", "VOLUME", "GAIN", "LEVEL" },
        { "Flores Mortas", "Luto", "Impotência", "Aversão aos Meus Semelhantes", "Malignant and Repulsive Religion", "Nihil Scum Shit", "Cadaver de Anão", "Abutre", "Foi Mal", "Na Intenção de Karburar um Kunk", "Playboy Otário", "Jaraguá Against Imperialismo", "Masher", "Mundo Moderno", "Envergonhado", "Sem Anistia!!", "Disobey", "Test", "Carne Humana", "M' Boi Mirim", "Espécies", "Eureka", "DST Noise", "Me Desculpe", "Rot", "Cruel Face of Life", "Nowhere", "D.O.M.", "Covarde e Cruel", "Ritus of Obduco" },
        { "HUM", "DRONE", "STATIC", "HARSH", "WALL", "NOISECORE", "GRIND" },
        0,
    },
};

#define NSKIN ((int)(sizeof skins / sizeof skins[0]))
const Skin *g_skin = &skins[0];

int skin_count(void) { return NSKIN; }
void skin_set(int i) { g_skin = &skins[(i >= 0 && i < NSKIN) ? i : 0]; }
int skin_index(void) { return (int)(g_skin - skins); }
const char *skin_name(int i) { return skins[(i >= 0 && i < NSKIN) ? i : 0].id; }

const char *skin_lab(int lb) {
    if (lb < 0 || lb >= LB_COUNT) return "";
    return g_skin->lab[lb] ? g_skin->lab[lb] : lab_def[lb];
}

/* nomes curtos da ANTIMUSICA para os cards (ate 10 letras) */
static const char *const anti_short[SKIN_NCARDS] = { "FL.MORTAS", "LUTO", "IMPOTÊNCIA", "AVERSÃO", "MALIGNANT", "NIHIL", "CADAVER", "ABUTRE", "FOI MAL", "KARBURAR", "PLAYBOY", "JARAGUÁ", "MASHER", "MUNDO", "ENVERGON.", "ANISTIA", "DISOBEY", "TEST", "CARNE", "M' BOI", "ESPÉCIES", "EUREKA", "DST NOISE", "DESCULPE", "ROT", "CRUEL", "NOWHERE", "D.O.M.", "COVARDE", "RITUS" };

void skin_demon_name(int d, char *out, size_t n);
void skin_short_name(int d, char *out, size_t n) {
    d = ((d % goetia_count) + goetia_count) % goetia_count;
    if (skin_index() == 1 && d < SKIN_NCARDS) snprintf(out, n, "%s", anti_short[d]);
    else skin_demon_name(d, out, n);
}

void skin_demon_name(int d, char *out, size_t n) {
    d = ((d % goetia_count) + goetia_count) % goetia_count;
    const char *s = (d < SKIN_NCARDS && g_skin->card[d]) ? g_skin->card[d] : goetia_registry[d].name;
    snprintf(out, n, "%s", s);
}

const char *skin_rank_name(int rank) {
    rank = ((rank % GOETIA_RANK_COUNT) + GOETIA_RANK_COUNT) % GOETIA_RANK_COUNT;
    return g_skin->rank[rank] ? g_skin->rank[rank] : goetia_rank_name[rank];
}

const goetia_demon_t *skin_sigil(int d) {
    d = ((d % goetia_count) + goetia_count) % goetia_count;
    return g_skin->emblems ? &g_skin->emblems[d] : &goetia_registry[d];
}
