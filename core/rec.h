/* INTONARUMORI - gravador (WAV ou MP3) em fluxo e reprodutor (WAV ou MP3).
 * Gravar: anel de memoria (thread de audio) -> thread de disco: [reamostra] -> converte/codifica -> arquivo.
 * Tocar : arquivo -> decodifica -> [reamostra para 32728 Hz] -> anel -> thread de audio. */
#ifndef REC_H
#define REC_H
#include <stdint.h>

#define REC_RING_FRAMES 32768     /* ~1 s de audio (128 KB) */

enum { FMT_WAV = 0, FMT_MP3 = 1 };

typedef struct {
    int fmt;                       /* FMT_WAV / FMT_MP3 */
    int kbps;                      /* MP3: 64 96 128 160 192 256 320 */
    int bits;                      /* WAV: 16 ou 24 */
    uint32_t rate;                 /* WAV: 32728 (nativa) / 44100 / 48000. MP3 ignora (sempre 44100) */
} RecFormat;

#define MP3_RATE 44100

typedef struct {
    void *fp;                      /* FILE* */
    int16_t *ring;                 /* quadros estereo intercalados */
    volatile uint32_t wr, rd;      /* indices crescentes (em quadros) */
    volatile int active;           /* 1 = audio thread pode empurrar */
    volatile uint32_t dropped;     /* quadros perdidos por anel cheio */
    uint32_t frames;               /* quadros de ENTRADA (taxa do motor) ja consumidos do anel */
    uint32_t rate;                 /* taxa do motor (32728) */
    int error;                     /* != 0 se escrita falhou */
    RecFormat fmt;
    void *enc;                     /* estado interno (reamostrador, Shine) ou NULL no caminho direto */
    uint32_t outframes;            /* quadros escritos na taxa do arquivo (WAV) / alimentados ao encoder (MP3) */
    char path[96];
} Rec;

/* Cria REC_nnnn.wav ou .mp3 (primeiro numero livre, olhando os dois). fmt NULL = WAV 16 bits 32728 Hz. 0 = ok. */
int  rec_open(Rec *r, const char *dir, uint32_t rate, int16_t *ring_mem, const RecFormat *fmt);
void rec_push(Rec *r, const int16_t *st, int frames);  /* thread de audio */
int  rec_pump(Rec *r);                                  /* thread de disco; devolve quadros de entrada consumidos */
int  rec_close(Rec *r);                                 /* esvazia, finaliza o arquivo, fecha. 0 = ok */
float rec_seconds(const Rec *r);

int  rec_is_mp3(const char *name);                      /* termina em .mp3 (sem diferenciar maiusculas) */
int  rec_file_info(const char *path, float *secs);      /* .wav ou .mp3: duracao em segundos; 0 = ok */
int  rec_wav_info(const char *path, uint32_t *rate, float *secs);   /* so wav (taxa do arquivo) */
void rec_format_label(const RecFormat *f, char *buf, int n);        /* "MP3 192K", "WAV 16B 44K" */

/* Reproducao. WAV PCM 16/24 bits, mono/estereo, 8000..192000 Hz; MP3 de qualquer taxa MPEG.
 * Tudo sai do anel a 32728 Hz estereo (reamostrado se preciso). */
#define PLAY_RING_FRAMES 16384    /* ~0,5 s */
typedef struct {
    void *fp;
    int16_t *ring;                 /* quadros estereo intercalados */
    volatile uint32_t wr, rd;      /* indices crescentes (em quadros) */
    volatile int active;           /* 1 = tocando */
    volatile int eof;              /* tudo ja foi para o anel */
    uint32_t total, read, rate;    /* total (a 32728 Hz), lidos do arquivo (quadros de origem), taxa do ARQUIVO */
    int ch;
    int mp3;
    void *dec;                     /* estado interno */
    char path[96];
} Player;
int   play_open(Player *p, const char *path, int16_t *ring_mem);   /* 0 = ok; -1 = arquivo invalido */
int   play_pump(Player *p);                                        /* thread de disco: enche o anel */
int   play_pull(Player *p, int16_t *out, int frames);              /* thread de audio: devolve quadros (o resto = 0); fim = active 0 */
void  play_close(Player *p);
float play_seconds(const Player *p);                               /* posicao */
float play_length(const Player *p);
#endif
