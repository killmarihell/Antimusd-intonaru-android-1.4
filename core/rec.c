#include "rec.h"
#include "resamp.h"
#include "shine.h"
#include "minimp3.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>

#define ENGINE_RATE 32728

static void w32(uint8_t *p, uint32_t v) { p[0]=v; p[1]=v>>8; p[2]=v>>16; p[3]=v>>24; }
static void w16(uint8_t *p, uint32_t v) { p[0]=v; p[1]=v>>8; }
static uint32_t r32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t r16(const uint8_t *p) { return p[0] | p[1] << 8; }

/* cabecalho WAV de 44 bytes, PCM estereo */
static void header(uint8_t *h, uint32_t rate, uint32_t bits, uint32_t frames) {
    uint32_t ba = 2 * bits / 8, ds = frames * ba;
    memcpy(h, "RIFF", 4); w32(h + 4, 36 + ds); memcpy(h + 8, "WAVEfmt ", 8); w32(h + 16, 16);
    w16(h + 20, 1); w16(h + 22, 2); w32(h + 24, rate); w32(h + 28, rate * ba); w16(h + 32, ba); w16(h + 34, bits);
    memcpy(h + 36, "data", 4); w32(h + 40, ds);
}

int rec_is_mp3(const char *name) {
    size_t n = strlen(name);
    return n > 4 && strcasecmp(name + n - 4, ".mp3") == 0;
}

/* ===================================================================== gravacao */
typedef struct {
    Resamp *rs;
    shine_t sh;
    int spp, acc_n, info_len;
    long fed;                          /* quadros dados ao encoder (sem o preenchimento final) */
    int16_t acc[SHINE_MAX_SAMPLES * 2];
    float fbuf[RS_MAXOUT(2048) * 2];
} RecEnc;

static int fwr(Rec *r, const void *p, size_t n) {
    if (n && fwrite(p, 1, n, (FILE *)r->fp) != n) { r->error = 1; r->active = 0; return -1; }
    return 0;
}

static int16_t clip16(float v) {
    long x = lrintf(v);
    return (int16_t)(x > 32767 ? 32767 : (x < -32768 ? -32768 : x));
}

static int mp3_encode_acc(Rec *r, RecEnc *e) {
    int w = 0;
    unsigned char *d = shine_encode_buffer_interleaved(e->sh, e->acc, &w);
    if (w < 0 || !d) { r->error = 1; r->active = 0; return -1; }
    e->acc_n = 0;
    return fwr(r, d, (size_t)w);
}

/* f = quadros estereo intercalados em float (escala int16), ja na taxa do arquivo */
static int enc_out(Rec *r, RecEnc *e, const float *f, int n) {
    if (r->fmt.fmt == FMT_MP3) {
        for (int i = 0; i < n; i++) {
            e->acc[e->acc_n * 2] = clip16(f[i * 2]); e->acc[e->acc_n * 2 + 1] = clip16(f[i * 2 + 1]);
            e->fed++;
            if (++e->acc_n == e->spp && mp3_encode_acc(r, e) != 0) return -1;
        }
        r->outframes = (uint32_t)e->fed;
        return 0;
    }
    uint8_t buf[3072];                                  /* ate 512 quadros por vez */
    for (int i = 0; i < n; ) {
        int k = n - i > 512 ? 512 : n - i; size_t o = 0;
        for (int j = 0; j < k * 2; j++) {
            float v = f[i * 2 + j];
            if (r->fmt.bits == 24) {
                long x = lrintf(v * 256.0f); x = x > 8388607 ? 8388607 : (x < -8388608 ? -8388608 : x);
                buf[o++] = (uint8_t)x; buf[o++] = (uint8_t)(x >> 8); buf[o++] = (uint8_t)(x >> 16);
            } else { int16_t s = clip16(v); buf[o++] = (uint8_t)s; buf[o++] = (uint8_t)((uint16_t)s >> 8); }
        }
        if (fwr(r, buf, o) != 0) return -1;
        i += k; r->outframes += (uint32_t)k;
    }
    return 0;
}

int rec_open(Rec *r, const char *dir, uint32_t rate, int16_t *ring_mem, const RecFormat *fmt) {
    memset(r, 0, sizeof *r);
    r->ring = ring_mem; r->rate = rate;
    RecFormat f = { FMT_WAV, 192, 16, ENGINE_RATE };
    if (fmt) f = *fmt;
    if (f.fmt != FMT_MP3) f.fmt = FMT_WAV;
    if (f.bits != 24) f.bits = 16;
    if (f.rate != 44100 && f.rate != 48000) f.rate = rate;
    if (f.fmt == FMT_MP3) f.rate = MP3_RATE;
    if (f.fmt == FMT_MP3 && shine_check_config(MP3_RATE, f.kbps) < 0) f.kbps = 192;
    r->fmt = f;
    const char *ext = f.fmt == FMT_MP3 ? "mp3" : "wav";
    for (int i = 1; i < 10000; i++) {
        char a[96], b[96];
        snprintf(a, sizeof a, "%s/REC_%04d.wav", dir, i); snprintf(b, sizeof b, "%s/REC_%04d.mp3", dir, i);
        FILE *t = fopen(a, "rb"); if (t) { fclose(t); continue; }
        t = fopen(b, "rb"); if (t) { fclose(t); continue; }
        snprintf(r->path, sizeof r->path, "%s/REC_%04d.%s", dir, i, ext);
        break;
    }
    FILE *fp = fopen(r->path, "wb");
    if (!fp) { r->error = 1; return -1; }
    r->fp = fp;

    int direct = f.fmt == FMT_WAV && f.bits == 16 && f.rate == rate;
    if (!direct) {
        RecEnc *e = calloc(1, sizeof *e);
        if (!e) goto fail;
        r->enc = e;
        if (f.rate != rate) { e->rs = rs_new(rate, f.rate); if (!e->rs) goto fail; }
        if (f.fmt == FMT_MP3) {
            shine_config_t c; memset(&c, 0, sizeof c);
            shine_set_config_mpeg_defaults(&c.mpeg);
            c.wave.channels = 2; c.wave.samplerate = MP3_RATE;
            c.mpeg.mode = SHINE_JOINT_STEREO; c.mpeg.bitrate = f.kbps; c.mpeg.quality = SHINE_QUALITY_MAX;
            e->sh = shine_initialise(&c);
            if (!e->sh) goto fail;
            e->spp = shine_samples_per_pass(e->sh);
            if (e->spp <= 0 || e->spp > SHINE_MAX_SAMPLES) goto fail;
            int w = 0; unsigned char *info = shine_info_frame(e->sh, NULL, 0, &w);
            if (!info || w <= 0 || fwr(r, info, (size_t)w) != 0) goto fail;
            e->info_len = w;
        }
    }
    if (f.fmt == FMT_WAV) {
        uint8_t h[44]; header(h, f.rate, (uint32_t)f.bits, 0);
        if (fwr(r, h, 44) != 0) goto fail;
    }
    r->active = 1;
    return 0;
fail:
    r->error = 1; r->active = 0;
    if (r->enc) {
        RecEnc *e = r->enc;
        if (e->sh) shine_close(e->sh);
        rs_free(e->rs); free(e); r->enc = NULL;
    }
    fclose(fp); r->fp = NULL; remove(r->path);
    return -1;
}

void rec_push(Rec *r, const int16_t *st, int frames) {
    if (!r->active) return;
    uint32_t w = r->wr, used = w - r->rd;
    if (used + (uint32_t)frames > REC_RING_FRAMES) { r->dropped += (uint32_t)frames; return; }
    for (int i = 0; i < frames; i++) {
        uint32_t k = (w + (uint32_t)i) & (REC_RING_FRAMES - 1);
        r->ring[k * 2] = st[i * 2]; r->ring[k * 2 + 1] = st[i * 2 + 1];
    }
    __sync_synchronize();
    r->wr = w + (uint32_t)frames;
}

int rec_pump(Rec *r) {
    if (!r->fp) return 0;
    int total = 0;
    RecEnc *e = r->enc;
    while (total < 8192) {                                   /* limite por chamada: deixa a reproducao respirar */
        __sync_synchronize();
        uint32_t avail = r->wr - r->rd;
        if (!avail) break;
        uint32_t k = r->rd & (REC_RING_FRAMES - 1), n = avail;
        if (n > REC_RING_FRAMES - k) n = REC_RING_FRAMES - k;      /* trecho contiguo */
        if (n > 2048) n = 2048;
        if (!e) {
            if (fwrite(r->ring + k * 2, 4, n, (FILE *)r->fp) != n) { r->error = 1; r->active = 0; return total; }
            r->outframes += n;
        } else {
            int m;
            if (e->rs) m = rs_process(e->rs, r->ring + k * 2, (int)n, e->fbuf, RS_MAXOUT(2048));
            else { for (uint32_t i = 0; i < n * 2; i++) e->fbuf[i] = r->ring[k * 2 + i]; m = (int)n; }
            if (enc_out(r, e, e->fbuf, m) != 0) { r->rd += n; r->frames += n; return total; }
        }
        r->rd += n; r->frames += n; total += (int)n;
    }
    return total;
}

int rec_close(Rec *r) {
    r->active = 0;
    if (!r->fp) return -1;
    while (rec_pump(r) > 0 && !r->error) {}
    RecEnc *e = r->enc; FILE *f = (FILE *)r->fp; int ok = !r->error;
    if (e && ok && e->rs) { int m = rs_flush(e->rs, e->fbuf, RS_MAXOUT(2048)); if (enc_out(r, e, e->fbuf, m) != 0) ok = 0; }
    if (r->fmt.fmt == FMT_MP3) {
        if (e && ok) {
            if (e->acc_n > 0) {                                  /* completa o ultimo bloco com silencio */
                memset(e->acc + e->acc_n * 2, 0, (size_t)(e->spp - e->acc_n) * 4);
                if (mp3_encode_acc(r, e) != 0) ok = 0;
            }
            int w = 0; unsigned char *d = shine_flush(e->sh, &w);
            if (ok && (w < 0 || fwr(r, d, (size_t)w) != 0)) ok = 0;
            if (ok) {
                int w2 = 0; unsigned char *info = shine_info_frame(e->sh, NULL, e->fed, &w2);
                if (!info || w2 != e->info_len || fseek(f, 0, SEEK_SET) != 0 || fwr(r, info, (size_t)w2) != 0) ok = 0;
            }
        }
    } else if (ok) {
        uint8_t h[44]; header(h, r->fmt.rate, (uint32_t)r->fmt.bits, r->outframes);
        if (fseek(f, 0, SEEK_SET) != 0 || fwr(r, h, 44) != 0) ok = 0;
    }
    if (fclose(f) != 0) ok = 0;
    r->fp = NULL;
    if (e) { if (e->sh) shine_close(e->sh); rs_free(e->rs); free(e); r->enc = NULL; }
    return (ok && !r->error) ? 0 : -1;
}

float rec_seconds(const Rec *r) { return r->rate ? (float)(r->frames + (r->wr - r->rd)) / (float)r->rate : 0.0f; }

void rec_format_label(const RecFormat *f, char *buf, int n) {
    if (f->fmt == FMT_MP3) snprintf(buf, (size_t)n, "MP3 %dK", f->kbps);
    else snprintf(buf, (size_t)n, "WAV %dB %dK", f->bits, (int)((f->rate + 500) / 1000));
}

/* ===================================================================== leitura de arquivos */
typedef struct {
    int mp3, ch, bits;
    uint32_t rate;
    long data_off; uint32_t data_size;     /* WAV: area de dados. MP3: data_off = inicio dos quadros */
    int skip_first;                        /* MP3: bytes do quadro Info/Xing a pular */
    int kbps;
    double secs;                           /* duracao no arquivo */
} FInfo;

#define MP3_BUF 20000

static int probe_wav(FILE *f, long fsz, FInfo *fi) {
    uint8_t h[12], c[8];
    if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) return -1;
    int have_fmt = 0;
    for (int guard = 0; guard < 64; guard++) {
        if (fread(c, 1, 8, f) != 8) return -1;
        uint32_t sz = r32(c + 4);
        if (!memcmp(c, "fmt ", 4)) {
            uint8_t b[40]; uint32_t n = sz < sizeof b ? sz : (uint32_t)sizeof b;
            if (n < 16 || fread(b, 1, n, f) != n) return -1;
            uint32_t tag = r16(b);
            if (tag == 0xFFFE && n >= 26) tag = r16(b + 24);        /* extensivel: subformato */
            fi->ch = (int)r16(b + 2); fi->rate = r32(b + 4); fi->bits = (int)r16(b + 14);
            if (tag != 1) return -1;
            have_fmt = 1;
            long skip = (long)(sz - n) + (long)(sz & 1);
            if (skip && fseek(f, skip, SEEK_CUR) != 0) return -1;
        } else if (!memcmp(c, "data", 4)) {
            if (!have_fmt) return -1;
            long off = ftell(f); if (off < 0) return -1;
            long room = fsz - off; if (room < 0) room = 0;
            if (sz > (uint32_t)room) sz = (uint32_t)room;          /* gravacao interrompida / tamanho invalido */
            fi->data_off = off; fi->data_size = sz;
            break;
        } else {
            long skip = (long)sz + (long)(sz & 1);
            if (fseek(f, skip, SEEK_CUR) != 0) return -1;
        }
    }
    if (!have_fmt || !fi->data_off) return -1;
    if ((fi->bits != 16 && fi->bits != 24) || (fi->ch != 1 && fi->ch != 2) || fi->rate < 8000 || fi->rate > 192000) return -1;
    fi->secs = (double)(fi->data_size / (uint32_t)(fi->ch * fi->bits / 8)) / (double)fi->rate;
    return 0;
}

static int probe_mp3(FILE *f, long fsz, FInfo *fi) {
    uint8_t *buf = malloc(MP3_BUF); mp3d_sample_t *pcm = malloc(sizeof(mp3d_sample_t) * MINIMP3_MAX_SAMPLES_PER_FRAME);
    mp3dec_t *dec = malloc(sizeof *dec);
    int rc = -1;
    if (!buf || !pcm || !dec) goto out;
    long off = 0;
    if (fseek(f, 0, SEEK_SET) != 0) goto out;
    size_t got = fread(buf, 1, MP3_BUF, f);
    if (got >= 10 && !memcmp(buf, "ID3", 3)) {                     /* pula a etiqueta ID3v2 */
        off = 10 + ((buf[6] & 0x7f) << 21 | (buf[7] & 0x7f) << 14 | (buf[8] & 0x7f) << 7 | (buf[9] & 0x7f));
        if (buf[5] & 0x10) off += 10;
        if (off >= fsz || fseek(f, off, SEEK_SET) != 0) goto out;
        got = fread(buf, 1, MP3_BUF, f);
    }
    mp3dec_init(dec);
    size_t pos = 0;
    for (int guard = 0; guard < 4000 && pos < got; guard++) {
        mp3dec_frame_info_t info;
        int s = mp3dec_decode_frame(dec, buf + pos, (int)(got - pos), pcm, &info);
        if (info.frame_bytes == 0) goto out;
        if (s > 0) {
            if (info.hz < 8000 || info.channels < 1 || info.channels > 2) goto out;
            fi->mp3 = 1; fi->ch = info.channels; fi->rate = (uint32_t)info.hz; fi->kbps = info.bitrate_kbps;
            fi->data_off = off + (long)pos;
            int spf = info.hz >= 32000 ? 1152 : 576;
            const uint8_t *fr = buf + pos; int fb = info.frame_bytes < 64 ? info.frame_bytes : 64;
            int tag = -1;
            for (int k = 4; k + 12 <= fb && k < 44; k++)
                if (!memcmp(fr + k, "Xing", 4) || !memcmp(fr + k, "Info", 4)) { tag = k; break; }
            if (tag >= 0) {
                fi->skip_first = info.frame_bytes;
                uint32_t flags = ((uint32_t)fr[tag + 4] << 24) | ((uint32_t)fr[tag + 5] << 16) | ((uint32_t)fr[tag + 6] << 8) | fr[tag + 7];
                if (flags & 1) {
                    uint32_t nf = ((uint32_t)fr[tag + 8] << 24) | ((uint32_t)fr[tag + 9] << 16) | ((uint32_t)fr[tag + 10] << 8) | fr[tag + 11];
                    fi->secs = (double)nf * spf / (double)fi->rate;
                }
            }
            if (fi->secs <= 0 && fi->kbps > 0) fi->secs = (double)(fsz - fi->data_off) * 8.0 / (fi->kbps * 1000.0);
            if (fi->secs <= 0) goto out;
            rc = 0; break;
        }
        pos += (size_t)info.frame_bytes;
    }
out:
    free(buf); free(pcm); free(dec);
    return rc;
}

static int probe(const char *path, FInfo *fi, FILE **keep) {
    memset(fi, 0, sizeof *fi);
    FILE *f = fopen(path, "rb"); if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long fsz = ftell(f); if (fsz < 12) { fclose(f); return -1; }
    rewind(f);
    int rc = rec_is_mp3(path) ? probe_mp3(f, fsz, fi) : probe_wav(f, fsz, fi);
    if (rc != 0 || !keep) { fclose(f); return rc; }
    *keep = f;
    return 0;
}

int rec_file_info(const char *path, float *secs) {
    FInfo fi; if (probe(path, &fi, NULL) != 0) return -1;
    *secs = (float)fi.secs; return 0;
}

int rec_wav_info(const char *path, uint32_t *rate, float *secs) {
    FInfo fi; if (rec_is_mp3(path) || probe(path, &fi, NULL) != 0) return -1;
    *rate = fi.rate; *secs = (float)fi.secs; return 0;
}

/* ===================================================================== reproducao */
#define PEND_FRAMES 8192
#define SRC_CHUNK   1024

typedef struct {
    FInfo fi;
    Resamp *rs;
    int16_t *pend; int pend_n, pend_pos;
    int src_done, rs_flushed, done;
    uint32_t src_left;                 /* WAV: quadros de origem restantes */
    mp3dec_t dec;
    uint8_t *buf; int blen, bpos, feof;
    mp3d_sample_t *pcm;
    float fbuf[RS_MAXOUT(MINIMP3_MAX_SAMPLES_PER_FRAME / 2 > SRC_CHUNK ? MINIMP3_MAX_SAMPLES_PER_FRAME / 2 : SRC_CHUNK) * 2];
} PlayDec;

int play_open(Player *p, const char *path, int16_t *ring_mem) {
    memset(p, 0, sizeof *p);
    FILE *f = NULL; FInfo fi;
    if (probe(path, &fi, &f) != 0) return -1;
    PlayDec *d = calloc(1, sizeof *d);
    if (!d) { fclose(f); return -1; }
    d->fi = fi;
    d->pend = malloc((size_t)PEND_FRAMES * 4);
    if (!d->pend) goto bad;
    if (fi.rate != ENGINE_RATE) { d->rs = rs_new(fi.rate, ENGINE_RATE); if (!d->rs) goto bad; }
    if (fi.mp3) {
        d->buf = malloc(MP3_BUF); d->pcm = malloc(sizeof(mp3d_sample_t) * MINIMP3_MAX_SAMPLES_PER_FRAME);
        if (!d->buf || !d->pcm || fseek(f, fi.data_off, SEEK_SET) != 0) goto bad;
        mp3dec_init(&d->dec);
        size_t got = fread(d->buf, 1, MP3_BUF, f);
        d->blen = (int)got; d->bpos = fi.skip_first < d->blen ? fi.skip_first : d->blen; d->feof = got < MP3_BUF;
    } else {
        if (fseek(f, fi.data_off, SEEK_SET) != 0) goto bad;
        d->src_left = fi.data_size / (uint32_t)(fi.ch * fi.bits / 8);
    }
    p->ring = ring_mem; p->rate = fi.rate; p->ch = fi.ch; p->mp3 = fi.mp3; p->dec = d;
    p->total = (uint32_t)(fi.secs * ENGINE_RATE + 0.5);
    snprintf(p->path, sizeof p->path, "%s", path);
    p->fp = f; p->active = 1;
    return 0;
bad:
    fclose(f); free(d->pend); free(d->buf); free(d->pcm); rs_free(d->rs); free(d);
    return -1;
}

/* le um bloco de origem (int16 estereo). Devolve quadros (0 = acabou). */
static int read_src(Player *p, PlayDec *d, int16_t *out) {
    FILE *f = (FILE *)p->fp;
    if (!d->fi.mp3) {
        uint32_t want = d->src_left < SRC_CHUNK ? d->src_left : SRC_CHUNK;
        if (!want) return 0;
        int bps = d->fi.bits / 8, ch = d->fi.ch;
        uint8_t raw[SRC_CHUNK * 6];
        size_t got = fread(raw, (size_t)(bps * ch), want, f);
        d->src_left = got < want ? 0 : d->src_left - want;
        for (size_t i = 0; i < got; i++) {
            int16_t v[2] = { 0, 0 };
            for (int c = 0; c < ch; c++) {
                const uint8_t *q = raw + (i * (size_t)ch + (size_t)c) * (size_t)bps + (size_t)(bps - 2);
                v[c] = (int16_t)(q[0] | q[1] << 8);                 /* 24 bits: usa os 16 de cima */
            }
            out[i * 2] = v[0]; out[i * 2 + 1] = ch == 2 ? v[1] : v[0];
        }
        p->read += (uint32_t)got;
        return (int)got;
    }
    for (int guard = 0; guard < 64; guard++) {
        if (d->blen - d->bpos < 4096 && !d->feof) {
            memmove(d->buf, d->buf + d->bpos, (size_t)(d->blen - d->bpos));
            d->blen -= d->bpos; d->bpos = 0;
            size_t got = fread(d->buf + d->blen, 1, (size_t)(MP3_BUF - d->blen), f);
            if (got == 0) d->feof = 1;
            d->blen += (int)got;
        }
        if (d->blen - d->bpos <= 0) return 0;
        mp3dec_frame_info_t info;
        int s = mp3dec_decode_frame(&d->dec, d->buf + d->bpos, d->blen - d->bpos, d->pcm, &info);
        if (info.frame_bytes <= 0) return 0;
        d->bpos += info.frame_bytes;
        if (s > 0) {
            if (s > SRC_CHUNK + 128) s = SRC_CHUNK + 128;
            for (int i = 0; i < s; i++) {
                if (info.channels == 2) { out[i * 2] = d->pcm[i * 2]; out[i * 2 + 1] = d->pcm[i * 2 + 1]; }
                else { out[i * 2] = d->pcm[i]; out[i * 2 + 1] = d->pcm[i]; }
            }
            p->read += (uint32_t)s;
            return s;
        }
    }
    return 0;
}

static void produce(Player *p, PlayDec *d) {
    int16_t src[(SRC_CHUNK + 128) * 2];
    d->pend_n = d->pend_pos = 0;
    if (!d->src_done) {
        int n = read_src(p, d, src);
        if (n <= 0) d->src_done = 1;
        else if (!d->rs) { memcpy(d->pend, src, (size_t)n * 4); d->pend_n = n; }
        else {
            int m = rs_process(d->rs, src, n, d->fbuf, RS_MAXOUT(n));
            for (int i = 0; i < m * 2; i++) d->pend[i] = clip16(d->fbuf[i]);
            d->pend_n = m;
        }
    }
    if (d->src_done && !d->rs_flushed) {
        d->rs_flushed = 1;
        if (d->rs) {
            int m = rs_flush(d->rs, d->fbuf, RS_MAXOUT(SRC_CHUNK));
            for (int i = 0; i < m * 2; i++) d->pend[d->pend_n * 2 + i] = clip16(d->fbuf[i]);
            d->pend_n += m;
        }
    }
    if (d->src_done && d->rs_flushed && d->pend_n == 0) d->done = 1;
}

int play_pump(Player *p) {
    PlayDec *d = p->dec;
    if (!p->fp || !d) return 0;
    int total = 0;
    for (;;) {
        __sync_synchronize();
        while (d->pend_pos < d->pend_n) {                          /* esvazia o pendente no anel */
            uint32_t used = p->wr - p->rd;
            if (used >= PLAY_RING_FRAMES) return total;
            uint32_t k = p->wr & (PLAY_RING_FRAMES - 1), n = PLAY_RING_FRAMES - used;
            if (n > PLAY_RING_FRAMES - k) n = PLAY_RING_FRAMES - k;
            if (n > (uint32_t)(d->pend_n - d->pend_pos)) n = (uint32_t)(d->pend_n - d->pend_pos);
            memcpy(p->ring + k * 2, d->pend + d->pend_pos * 2, (size_t)n * 4);
            d->pend_pos += (int)n; __sync_synchronize(); p->wr += n; total += (int)n;
        }
        if (d->done) { p->eof = 1; break; }
        if (p->wr - p->rd >= PLAY_RING_FRAMES) break;
        produce(p, d);
    }
    return total;
}

int play_pull(Player *p, int16_t *out, int frames) {
    if (!p->active) { memset(out, 0, (size_t)frames * 4); return 0; }
    __sync_synchronize();
    uint32_t avail = p->wr - p->rd; int n = (int)(avail < (uint32_t)frames ? avail : (uint32_t)frames);
    for (int i = 0; i < n; i++) {
        uint32_t k = (p->rd + (uint32_t)i) & (PLAY_RING_FRAMES - 1);
        out[i * 2] = p->ring[k * 2]; out[i * 2 + 1] = p->ring[k * 2 + 1];
    }
    if (n < frames) memset(out + n * 2, 0, (size_t)(frames - n) * 4);
    __sync_synchronize(); p->rd += (uint32_t)n;
    if (p->eof && p->rd == p->wr) p->active = 0;           /* acabou */
    return n;
}

void play_close(Player *p) {
    p->active = 0;
    if (p->fp) { fclose((FILE *)p->fp); p->fp = NULL; }
    PlayDec *d = p->dec;
    if (d) { free(d->pend); free(d->buf); free(d->pcm); rs_free(d->rs); free(d); p->dec = NULL; }
}

float play_seconds(const Player *p) { return (float)p->rd / (float)ENGINE_RATE; }
float play_length(const Player *p) { return (float)p->total / (float)ENGINE_RATE; }
