/* INTONARUMORI - reamostrador estereo (sinc janelada Kaiser, beta 9, 2x24 pontos, 256 fases com interpolacao linear).
 * Usado na gravacao (32728 Hz -> 44100/48000) e na reproducao (qualquer taxa -> 32728 Hz).
 * Normalizado por saida: o ganho em DC e exatamente 1. Sem atraso: a saida 0 corresponde a entrada 0.
 * Ao REDUZIR a taxa o filtro e esticado (corte em 97% da nova Nyquist) para nao haver aliasing. */
#ifndef RESAMP_H
#define RESAMP_H
#include <stdint.h>

typedef struct Resamp Resamp;

#define RS_MAX_IN 4096
#define RS_MAXOUT(n) ((n) * 5 + 16)      /* maximo de quadros de saida para n de entrada (taxa de entrada >= 8000 e saida <= 48000 e 32728) */

Resamp *rs_new(uint32_t in_rate, uint32_t out_rate);                 /* NULL se falta memoria / taxa invalida */
/* st = quadros estereo intercalados (int16), nin <= RS_MAX_IN. out = quadros estereo intercalados em float (escala int16).
 * Devolve quadros escritos (<= maxout; nunca passa de RS_MAXOUT(nin)). */
int     rs_process(Resamp *r, const int16_t *st, int nin, float *out, int maxout);
int     rs_flush(Resamp *r, float *out, int maxout);                 /* chame uma vez, no fim; devolve o resto */
void    rs_free(Resamp *r);
#endif
