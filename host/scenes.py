# 30 artes ORIGINAIS (59x117), uma composicao diferente por card. Desenhadas em 3x (177x351) e posterizadas em 3 tons.
# Cada cena tem como ref uma capa/tema do projeto (ver docs/REFS_DOS_CARDS.md). Nada e copia: sao motivos redesenhados.
import numpy as np, random, math
from PIL import Image, ImageDraw, ImageFilter
from mock_art import post
W, H = 177, 351

def base(bg): im = Image.new('L', (W, H), bg); return im, ImageDraw.Draw(im)
NFR = 3   # quadros por card (animacao "xerox falhando"): 0 = limpo, 1 e 2 = faixas deslocadas + outro granulado
def fin(im, s, grain=0.16, cuts=(0.35, 0.62)):
    out = []
    for k in range(NFR):
        f = im
        if k:
            r = random.Random(s * 31 + k); f = im.copy(); y = 0
            while y < H:
                h = r.randint(6, 30)
                if r.random() < (0.35 if k == 1 else 0.5):
                    band = im.crop((0, y, W, min(H, y + h))); dx = r.randint(-7, 7)
                    f.paste(band, (dx, y)); f.paste(band.crop((W - abs(dx), 0, W, band.height)) if dx < 0 else band.crop((0, 0, abs(dx), band.height)), (W - abs(dx) if dx < 0 else 0, y))
                y += h
        out.append(post(np.asarray(f.resize((59, 117), Image.LANCZOS)) / 255.0, grain=grain + 0.03 * (k > 0), cuts=cuts, seed=s * 7 + k))
    return out

def blobs(d, r, n, box, rad, cols):
    for _ in range(n):
        x, y, q = r.randint(box[0], box[2]), r.randint(box[1], box[3]), r.randint(*rad)
        d.ellipse((x - q, y - q, x + q, y + q), fill=r.choice(cols))
def wob(r, x0, y0, x1, y1, n=8, a=10):    # linha tremida
    return [(x0 + (x1 - x0) * i / n + r.uniform(-a, a), y0 + (y1 - y0) * i / n + r.uniform(-a, a)) for i in range(n + 1)]

def flower(s):    # FL.MORTAS - rosa murcha (aprovada)
    im, d = base(12); r = random.Random(s)
    d.line([(70, 350), (76, 230), (72, 150), (88, 100), (112, 92), (124, 118)], fill=170, width=7, joint='curve')
    for dx, l in ((-48, 62), (-30, 95), (-9, 112), (14, 100), (34, 80), (46, 50)):
        d.polygon([(124, 112), (124 + dx * 0.7 - 13, 112 + l * 0.45), (124 + dx, 112 + l), (124 + dx * 0.7 + 13, 112 + l * 0.45)], fill=235, outline=0, width=3)
    d.chord((100, 98, 148, 142), 180, 360, fill=110, outline=255, width=3)
    for x, y, dx in ((73, 230, -52), (76, 270, 50)): d.polygon([(x, y), (x + dx * 0.6, y - 6), (x + dx, y + 34), (x + dx * 0.4, y + 22)], fill=150)
    for _ in range(7): x, y = r.randint(20, 160), r.randint(285, 335); d.ellipse((x, y, x + r.randint(10, 24), y + 9), fill=220)
    return fin(im, s)

def luto(s):      # cara de bicho em xerox estourado (ref: capa "Luto")
    im, d = base(0); r = random.Random(s)
    d.ellipse((14, 60, 163, 310), fill=225)
    d.polygon([(20, 110), (6, 40), (62, 78)], fill=225); d.polygon([(157, 110), (171, 40), (115, 78)], fill=225)
    d.ellipse((34, 120, 84, 180), fill=0); d.ellipse((93, 120, 143, 180), fill=0)
    d.ellipse((52, 140, 66, 156), fill=255); d.ellipse((111, 140, 125, 156), fill=255)
    d.ellipse((52, 195, 125, 285), fill=40); d.polygon([(70, 205), (107, 205), (88, 232)], fill=0)
    d.line((88, 232, 88, 262), fill=0, width=5); d.arc((60, 240, 116, 280), 20, 160, fill=0, width=5)
    blobs(d, r, 70, (10, 40, 166, 320), (3, 13), (0, 0, 0, 255, 180))
    for _ in range(9): x, y = r.randint(0, 170), r.randint(0, 350); d.ellipse((x, y, x + r.randint(4, 10), y + r.randint(8, 30)), fill=255)
    return fin(im, s, grain=0.22)

def impotencia(s):   # mao murcha caindo, em rabisco branco (ref: tracos de Flores Mortas / rabisco do Envergon)
    im, d = base(0); r = random.Random(s)
    d.line(wob(r, 70, 0, 78, 120, 6, 3), fill=255, width=6); d.line(wob(r, 112, 0, 104, 120, 6, 3), fill=255, width=6)
    d.polygon([(76, 120), (106, 120), (122, 168), (60, 168)], outline=255, fill=40, width=5)
    for i, (x, l) in enumerate(((64, 90), (82, 120), (100, 110), (116, 80))):   # dedos pendurados, moles
        pts = [(x, 166), (x + r.randint(-3, 3), 166 + l * 0.5), (x + r.randint(-9, 9), 166 + l)]
        d.line(pts, fill=255, width=11, joint='curve'); d.line(pts, fill=0, width=4, joint='curve')
    d.line((40, 168, 58, 205), fill=255, width=5); d.line((60, 168, 38, 200), fill=255, width=3)
    for _ in range(40): x = r.randint(10, 165); y = r.randint(260, 345); d.line((x, y, x + r.randint(-14, 14), y + r.randint(3, 12)), fill=255, width=2)
    for x in (30, 60, 150): d.ellipse((x, 250 + x % 17, x + 6, 262 + x % 17), fill=255)
    return fin(im, s)

def window(s):    # AVERSAO - banheiro de azulejo + janela basculante (ref: capa "Flores Mortas")
    im, d = base(35)
    for y in range(0, H, 50): d.line((0, y, W, y), fill=70, width=3)
    for x in range(10, W, 45): d.line((x, 0, x, H), fill=55, width=2)
    d.rectangle((25, 80, 152, 260), fill=0)
    for x in range(35, 143, 12): d.rectangle((x, 92, x + 6, 248), fill=240); d.rectangle((x + 6, 92, x + 11, 248), fill=130)
    d.rectangle((25, 165, 152, 177), fill=15); d.line((8, 300, 8, 345), fill=200, width=4); d.arc((4, 330, 30, 352), 0, 180, fill=200, width=3)
    return fin(im, s)

def malignant(s):  # bebe chorando no cueiro + cruz ortodoxa (ref: capa "Malignant and Repulsive Religion")
    im, d = base(10); r = random.Random(s)
    d.polygon([(30, 351), (40, 180), (88, 150), (137, 180), (147, 351)], fill=215)
    d.ellipse((48, 40, 130, 150), fill=235, outline=0, width=4); d.pieslice((40, 28, 138, 120), 180, 360, fill=215, outline=0, width=4)
    d.ellipse((60, 78, 118, 138), fill=170); d.line((66, 93, 82, 98), fill=0, width=4); d.line((110, 93, 94, 98), fill=0, width=4)
    d.ellipse((76, 112, 102, 134), fill=0)
    for dx in (-1, 1): d.line((88 + dx * 22, 100, 88 + dx * 26, 150), fill=255, width=3)   # lagrimas
    d.rectangle((80, 150, 96, 340), fill=0, outline=255, width=3); d.rectangle((56, 188, 120, 202), fill=0, outline=255, width=3)
    d.rectangle((38, 226, 138, 242), fill=0, outline=255, width=3); d.polygon([(52, 290), (124, 262), (124, 276), (52, 306)], fill=0, outline=255)
    for x in (14, 163):
        d.ellipse((x - 9, 8, x + 9, 28), fill=255); d.rectangle((x - 5, 26, x + 5, 34), fill=255); d.ellipse((x - 5, 14, x - 1, 20), fill=0); d.ellipse((x + 1, 14, x + 5, 20), fill=0)
    return fin(im, s)

def nihil(s):      # moldura de simbolos: A circulado, notas, flocos (ref: capa "Follow your leader") + nucleo sombrio
    im, d = base(0)
    pos = [(x, y) for y in (14, 58, 102, 146, 190, 234, 278, 322) for x in (6, 158)] + [(x, y) for x in (46, 84, 122) for y in (10, 326)]
    for i, (x, y) in enumerate(pos):
        k = i % 3
        if k == 0:
            d.ellipse((x, y, x + 15, y + 15), outline=255, width=2); d.line((x + 4, y + 12, x + 8, y + 3, x + 12, y + 12), fill=255, width=2); d.line((x + 5, y + 9, x + 11, y + 9), fill=255, width=1)
        elif k == 1: d.ellipse((x, y + 8, x + 9, y + 15), fill=255); d.line((x + 8, y + 12, x + 8, y - 2, x + 15, y + 3), fill=255, width=2)
        else:
            for a in range(3): t = a * math.pi / 3; d.line((x + 8 - 9 * math.cos(t), y + 8 - 9 * math.sin(t), x + 8 + 9 * math.cos(t), y + 8 + 9 * math.sin(t)), fill=255, width=2)
    d.rectangle((34, 56, 142, 296), fill=70, outline=255, width=3)
    d.polygon([(88, 80), (125, 130), (118, 296), (58, 296), (51, 130)], fill=10)      # figura encapuzada
    d.ellipse((72, 140, 104, 170), fill=200); d.rectangle((60, 178, 116, 296), fill=0)
    d.line((70, 200, 106, 270), fill=255, width=4); d.line((106, 200, 70, 270), fill=255, width=4)
    return fin(im, s)

def cadaver(s):    # CAD.ANAO - colagem rasgada + escada + caveira (ref: "ao vivo no Espaco Verde / filosofia USP")
    im, d = base(125); r = random.Random(s)
    for i in range(9): x = 10 + i * 18; y = 90 + i * 22; d.polygon([(x, y), (x + 70, y), (x + 70, y + 26), (x, y + 26)], fill=(40 if i % 2 else 200), outline=0, width=2)
    for i, (x, y) in enumerate(((30, 90), (64, 134), (102, 178), (140, 222))):       # pessoas sentadas na escada
        d.ellipse((x, y - 30, x + 20, y - 10), fill=235, outline=0, width=2); d.polygon([(x - 4, y - 8), (x + 24, y - 8), (x + 28, y + 24), (x - 6, y + 24)], fill=(0 if i % 2 else 255), outline=0)
    d.ellipse((100, 10, 170, 80), fill=235, outline=0, width=3); d.rectangle((118, 70, 152, 96), fill=235, outline=0, width=3)
    d.ellipse((112, 34, 134, 56), fill=0); d.ellipse((136, 34, 158, 56), fill=0); d.polygon([(142, 58), (136, 70), (148, 70)], fill=0)
    d.ellipse((6, 250, 70, 314), outline=255, width=5); d.line((22, 304, 38, 258, 54, 304), fill=255, width=5); d.line((26, 288, 50, 288), fill=255, width=4)
    for _ in range(8): x, y, w, h = r.randint(0, 150), r.randint(240, 330), r.randint(24, 60), r.randint(10, 24); d.polygon([(x, y), (x + w, y + r.randint(-5, 5)), (x + w, y + h), (x, y + h)], fill=r.choice((0, 255, 60)))
    return fin(im, s)

def vulture(s):   # ABUTRE
    im, d = base(230); d.ellipse((30, 40, 146, 156), fill=150)
    d.polygon([(88, 170), (5, 100), (20, 165), (8, 175), (40, 195), (30, 215), (76, 215), (88, 265), (100, 215), (147, 215), (137, 195), (170, 175), (157, 165), (172, 100)], fill=0)
    d.line((88, 180, 88, 140, 104, 148), fill=0, width=11); d.rectangle((0, 300, W, 310), fill=0); return fin(im, s)

def foimal(s):     # FOI MAL - massa de logo pingando + bonequinho dando de ombros (ref: logo pingando do Cadaver de Anao)
    im, d = base(0); r = random.Random(s)
    for i in range(14): x = 10 + i * 12; y = r.randint(20, 70); d.ellipse((x - 18, y, x + 18, y + r.randint(50, 80)), fill=240)
    d.rectangle((8, 40, 170, 100), fill=240)
    for x in range(14, 170, 17):
        L = r.randint(30, 150); w = r.choice((5, 7, 9)); d.rectangle((x - w // 2, 100, x + w // 2, 100 + L), fill=240); d.ellipse((x - w // 2 - 2, 98 + L, x + w // 2 + 2, 104 + L + w), fill=240)
    d.ellipse((74, 270, 102, 298), outline=255, width=4); d.line((70, 280, 76, 284), fill=255, width=2); d.line((100, 280, 106, 284), fill=255, width=2)
    d.line((88, 298, 88, 330), fill=255, width=4); d.line((88, 306, 60, 292), fill=255, width=4); d.line((88, 306, 116, 292), fill=255, width=4)
    d.line((88, 330, 74, 349), fill=255, width=4); d.line((88, 330, 102, 349), fill=255, width=4); d.arc((80, 286, 96, 296), 200, 340, fill=255, width=2)
    return fin(im, s)

def karburar(s):   # KARBURAR - cigarro aceso + fumaca em espiral
    im, d = base(25)
    d.polygon([(10, 330), (100, 270), (106, 282), (16, 342)], fill=235, outline=0, width=2); d.polygon([(10, 330), (24, 322), (30, 334), (16, 342)], fill=120)
    d.ellipse((96, 266, 114, 288), fill=255); d.ellipse((101, 271, 109, 283), fill=0)
    cx = 105
    for i in range(18):
        t = i / 17.0; q = 14 + 30 * t; x = cx + math.sin(t * 7) * (22 + 40 * t); y = 262 - t * 245
        d.ellipse((x - q, y - q * 0.8, x + q, y + q * 0.8), fill=(225 if i % 2 else 120), outline=0, width=3)
    for i in range(4): d.arc((20 + i * 6, 40 + i * 12, 150 - i * 6, 130 - i * 4), 190 + i * 20, 340, fill=255, width=2)
    return fin(im, s)

def playboy(s):    # PLAYBOY - rosto de otario: oculos escuros, topete, corrente, charuto, meio-tom
    im, d = base(190)
    for y in range(0, H, 9):
        for x in range(0 if (y // 9) % 2 else 4, W, 9): d.ellipse((x, y, x + 4, y + 4), fill=120)
    d.ellipse((42, 62, 135, 236), fill=235, outline=0, width=5)
    d.polygon([(38, 120), (40, 62), (88, 30), (140, 62), (136, 120), (126, 84), (60, 84)], fill=0)
    d.rounded_rectangle((46, 120, 88, 158), 10, fill=0); d.rounded_rectangle((92, 120, 132, 158), 10, fill=0); d.line((88, 130, 92, 130), fill=0, width=6)
    d.line((54, 128, 70, 128), fill=255, width=3); d.line((100, 128, 116, 128), fill=255, width=3)
    d.line((70, 205, 100, 200, 110, 190), fill=0, width=5)
    d.rectangle((100, 205, 160, 215), fill=120, outline=0, width=2); d.ellipse((155, 202, 168, 218), fill=255)
    d.polygon([(10, 351), (30, 260), (88, 250), (148, 260), (167, 351)], fill=10); d.polygon([(60, 252), (88, 300), (116, 252)], fill=235)
    for i in range(7): x = 40 + i * 16; d.ellipse((x, 296 + int(18 * math.sin(i / 6 * math.pi)), x + 12, 308 + int(18 * math.sin(i / 6 * math.pi))), fill=255, outline=0)
    return fin(im, s)

def jaragua(s):    # JARAGUA - cocar de penas, pico do Jaragua com antena, torre de energia e respingo (ref: capa "Jaragua Against Imperialismo")
    im, d = base(225); r = random.Random(s)
    cx, cy = 88, 130
    for i in range(15):
        a = math.radians(-172 + i * 12.5); L = 105 + 18 * math.sin(i * 1.3)
        d.polygon([(cx + 22 * math.cos(a - .09), cy + 22 * math.sin(a - .09)), (cx + L * math.cos(a), cy + L * math.sin(a)), (cx + 22 * math.cos(a + .09), cy + 22 * math.sin(a + .09))], fill=(0 if i % 2 else 70), outline=0)
    d.polygon([(0, 351), (0, 250), (60, 215), (100, 175), (104, 175), (150, 230), (W, 250), (W, 351)], fill=30)
    d.line((102, 176, 102, 120), fill=0, width=4); d.line((94, 140, 110, 140), fill=0, width=3)
    d.line((30, 340, 52, 200, 74, 340), fill=255, width=4)
    for y in range(230, 330, 26): d.line((38, y, 66, y + 14, 66, y, 38, y + 14), fill=255, width=2)
    d.line((0, 214, 62, 206, 177, 216), fill=255, width=2)
    for _ in range(40):
        a = r.uniform(0, 6.28); L = r.uniform(25, 85); x, y = 112, 285
        d.line((x, y, x + L * math.cos(a), y + L * math.sin(a)), fill=255, width=r.choice((2, 3, 5))); q = r.randint(2, 6); d.ellipse((x + L * math.cos(a) - q, y + L * math.sin(a) - q, x + L * math.cos(a) + q, y + L * math.sin(a) + q), fill=255)
    d.ellipse((92, 265, 132, 305), fill=255)
    return fin(im, s)

def train(s):      # MASHER - vagao pegando fogo + fumaca (ref: capa do split Masher x Cadaver de Anao)
    im, d = base(210); r = random.Random(s)
    for _ in range(45): x, y, q = r.randint(30, 170), r.randint(0, 170), r.randint(10, 34); d.ellipse((x - q, y - q, x + q, y + q), fill=r.choice((0, 30, 90)))
    d.polygon([(0, 175), (120, 195), (120, 265), (0, 285)], fill=25)
    for x in range(8, 110, 22): d.rectangle((x, 202, x + 12, 228), fill=230)
    for x in range(10, 118, 16): d.polygon([(x, 196), (x + 8, 160 - r.randint(0, 26)), (x + 16, 196)], fill=255)
    d.rectangle((0, 285, W, H), fill=130)
    for x in (-20, 50, 120, 190): d.line((100, 230, x, H), fill=0, width=5)
    return fin(im, s)

def mundo(s):      # MUNDO M. - fabrica, chamines, fumaca grossa e engrenagem (ref: "Mundo Moderno")
    im, d = base(185); r = random.Random(s)
    d.rectangle((0, 285, W, H), fill=15)
    d.polygon([(0, 285), (0, 200), (30, 170), (30, 200), (60, 170), (60, 200), (90, 170), (90, 285)], fill=25)
    for x in (98, 128, 152):
        d.rectangle((x, 90 + (x % 7) * 6, x + 16, 285), fill=20)
        for y in range(110, 285, 22): d.rectangle((x, y, x + 16, y + 8), fill=235)
    for k, x in enumerate((106, 136, 160)):
        for i in range(8): q = 10 + i * 6; d.ellipse((x - q + i * 4, 80 - i * 9 - q, x + q + i * 4, 80 - i * 9 + q), fill=(0 if (i + k) % 2 else 70))
    cx, cy, R = 50, 320, 40
    for i in range(10): a = i * math.pi / 5; d.polygon([(cx + (R - 4) * math.cos(a - .12), cy + (R - 4) * math.sin(a - .12)), (cx + (R + 12) * math.cos(a - .08), cy + (R + 12) * math.sin(a - .08)), (cx + (R + 12) * math.cos(a + .08), cy + (R + 12) * math.sin(a + .08)), (cx + (R - 4) * math.cos(a + .12), cy + (R - 4) * math.sin(a + .12))], fill=240)
    d.ellipse((cx - R, cy - R, cx + R, cy + R), fill=240); d.ellipse((cx - 14, cy - 14, cx + 14, cy + 14), fill=15)
    return fin(im, s)

def spikes(s):     # ENVERGON. - rabisco (aprovado)
    im, d = base(0); r = random.Random(s)
    for k in range(55):
        x, y = r.randint(10, 165), r.randint(130, 220); d.line((x, y, x + r.randint(-45, 45), y + r.choice((-1, 1)) * r.randint(30, 110)), fill=255, width=r.choice((2, 3, 5)))
    return fin(im, s)

def fist(s):       # SEM ANIST - punho cerrado com corrente partida
    im, d = base(30); r = random.Random(s)
    for a in range(0, 360, 12): d.line((88, 190, 88 + 220 * math.cos(math.radians(a)), 190 + 220 * math.sin(math.radians(a))), fill=70, width=3)
    for i in range(4): d.rounded_rectangle((40 + i * 24, 74 + abs(i - 1.5) * 8, 62 + i * 24, 150), 8, fill=235, outline=0, width=3)
    d.rounded_rectangle((36, 140, 140, 216), 14, fill=235, outline=0, width=3); d.polygon([(36, 160), (14, 170), (14, 196), (44, 208)], fill=235, outline=0)
    d.polygon([(52, 216), (126, 216), (132, 351), (46, 351)], fill=200, outline=0, width=3)
    for k in range(3): d.line((52, 232 + k * 5, 126, 232 + k * 5), fill=0, width=2)
    for i, (x, y) in enumerate(((10, 250), (140, 280), (6, 310))): d.ellipse((x, y, x + 34, y + 20), outline=255, width=5)
    d.line((44, 262, 54, 270), fill=0, width=1)
    return fin(im, s)

def disobey(s):    # DISOBEY - arame farpado cortando o quadro
    im, d = base(55); r = random.Random(s)
    for y in range(0, H, 14): d.line((0, y, W, y + 30), fill=90, width=3)
    for k, (y0, y1) in enumerate(((60, 120), (150, 90), (250, 300))):
        pts = [(x, y0 + (y1 - y0) * x / W + 9 * math.sin(x / 6.0 + k)) for x in range(0, W + 1, 4)]
        d.line(pts, fill=255, width=4)
        for x in range(10, W, 26):
            y = y0 + (y1 - y0) * x / W + 9 * math.sin(x / 6.0 + k); d.line((x - 8, y - 9, x + 8, y + 9), fill=255, width=3); d.line((x + 8, y - 9, x - 8, y + 9), fill=255, width=3)
    d.line((0, 351, 177, 190), fill=0, width=8); d.polygon([(0, 351), (60, 351), (0, 300)], fill=0)
    return fin(im, s)

def test(s):       # TEST - carta de ajuste de TV (barras + alvo) cortada por uma onda de audio
    im, d = base(110)
    for i in range(7): d.rectangle((6 + i * 23, 14, 29 + i * 23, 84), fill=(255, 220, 160, 110, 70, 30, 0)[i])
    d.ellipse((18, 100, 160, 242), fill=235, outline=0, width=5); d.ellipse((38, 120, 140, 222), outline=0, width=4); d.ellipse((60, 142, 118, 200), fill=0)
    d.line((8, 171, 169, 171), fill=0, width=3); d.line((89, 96, 89, 246), fill=0, width=3)
    for i in range(6): d.line((8, 100 + i * 4, 30, 100 + i * 4), fill=0, width=2)
    d.rectangle((6, 258, 171, 340), fill=0); r = random.Random(s)
    for x in range(8, 170, 5): h = int(r.random() ** 0.6 * 36) + 3; d.rectangle((x, 299 - h, x + 2, 299 + h), fill=255)
    d.line((6, 299, 171, 299), fill=255, width=1)
    return fin(im, s)

def carne(s):      # CARNE H. - ganchos de acougue com costelas penduradas
    im, d = base(35); r = random.Random(s)
    d.rectangle((0, 14, W, 26), fill=235); d.line((0, 30, W, 30), fill=90, width=3)
    for x, L, ribs in ((38, 190, 7), (100, 130, 5), (150, 220, 8)):
        d.line((x, 26, x, 60), fill=235, width=4); d.arc((x - 10, 52, x + 10, 76), 0, 270, fill=235, width=4)
        y1 = 60 + L; d.polygon([(x - 28, 76), (x + 28, 76), (x + 34, y1 - 20), (x, y1), (x - 34, y1 - 20)], fill=170, outline=235, width=3)
        for k in range(ribs): y = 92 + k * (L - 60) / ribs; d.arc((x - 30, y - 12, x + 30, y + 14), 10, 170, fill=0, width=4)
        d.line((x, 78, x, y1 - 4), fill=0, width=3)
    for x in range(8, W, 22): d.ellipse((x, 330 + r.randint(-4, 8), x + 14, 346), fill=235)
    return fin(im, s)

def mboi(s):       # M'BOI M. - morro de casinhas empilhadas, caixa d'agua e fios (periferia de SP)
    im, d = base(215); r = random.Random(s)
    d.polygon([(0, 150), (177, 90), (177, 351), (0, 351)], fill=45)
    for row in range(8):
        y = 120 + row * 28 - (row % 2) * 6
        x = -10 + (row * 17) % 30
        while x < W:
            w = r.randint(22, 36); h = r.randint(22, 34); d.rectangle((x, y, x + w, y + h), fill=r.choice((235, 160, 235, 100)), outline=0, width=2)
            d.rectangle((x + 4, y + 6, x + 10, y + 14), fill=0)
            if r.random() < .3: d.ellipse((x + 6, y - 14, x + 20, y), fill=255, outline=0, width=2)
            if r.random() < .25: d.line((x + w - 6, y, x + w - 6, y - 16), fill=0, width=2)
            x += w + 3
    for y in (30, 52, 74): d.line((0, y, W, y + r.randint(-24, 24)), fill=0, width=2)
    d.line((20, 0, 20, 110), fill=0, width=4); d.line((6, 26, 36, 26), fill=0, width=4)
    return fin(im, s)

def especies(s):   # ESPECIES - besouro espetado em prancha de colecionador
    im, d = base(225)
    d.rectangle((8, 8, 169, 343), outline=0, width=3)
    d.ellipse((60, 70, 116, 118), fill=20); d.ellipse((46, 108, 130, 290), fill=15, outline=0)
    d.line((88, 114, 88, 285), fill=235, width=3); d.arc((56, 125, 98, 200), 200, 330, fill=235, width=3); d.arc((78, 125, 120, 200), 210, 340, fill=235, width=3)
    for k, y in enumerate((140, 185, 235)):
        for sgn in (-1, 1):
            d.line((88 + sgn * 38, y, 88 + sgn * 72, y - 18 + k * 4, 88 + sgn * 84, y + 22 + k * 8), fill=20, width=6, joint='curve')
    d.line((78, 74, 54, 36, 44, 52), fill=20, width=4, joint='curve'); d.line((98, 74, 122, 36, 132, 52), fill=20, width=4, joint='curve')
    d.line((88, 96, 88, 20), fill=0, width=3); d.ellipse((82, 12, 94, 24), fill=0)
    d.rectangle((30, 305, 147, 335), fill=255, outline=0, width=2)
    for y in (312, 320, 328): d.line((38, y, 100 + (y % 4) * 8, y), fill=0, width=2)
    return fin(im, s)

def eureka(s):     # EUREKA - lampada estourando com raios e cacos
    im, d = base(10); r = random.Random(s)
    for a in range(0, 360, 15): L = r.randint(90, 160); d.line((88 + 66 * math.cos(math.radians(a)), 130 + 66 * math.sin(math.radians(a)), 88 + L * math.cos(math.radians(a)), 130 + L * math.sin(math.radians(a))), fill=255, width=r.choice((2, 4)))
    d.ellipse((24, 66, 152, 194), fill=240, outline=0, width=4); d.polygon([(56, 180), (120, 180), (110, 215), (66, 215)], fill=240, outline=0, width=3)
    d.rectangle((64, 215, 112, 270), fill=120, outline=255, width=3)
    for y in range(222, 268, 12): d.line((64, y, 112, y + 5), fill=0, width=3)
    d.rectangle((76, 270, 100, 292), fill=70, outline=255, width=3)
    d.line((88, 70, 70, 110, 100, 130, 76, 176), fill=0, width=5); d.line((100, 130, 140, 140), fill=0, width=4); d.line((70, 110, 34, 120), fill=0, width=4)
    d.polygon([(110, 82), (150, 70), (132, 100)], fill=0); d.polygon([(40, 150), (28, 190), (60, 168)], fill=0)
    for _ in range(22): x, y = r.randint(0, 170), r.randint(300, 345); d.polygon([(x, y), (x + r.randint(6, 16), y + 3), (x + 5, y + r.randint(6, 14))], fill=255)
    return fin(im, s)

def dst(s):        # DST NOISE - pedal de noise com botoes, cabos embolados e raio
    im, d = base(20); r = random.Random(s)
    d.rectangle((24, 60, 152, 310), fill=190, outline=255, width=4)
    for (x, y) in ((60, 106), (116, 106), (60, 178), (116, 178)):
        d.ellipse((x - 24, y - 24, x + 24, y + 24), fill=25, outline=0, width=3); a = r.uniform(0, 6.28); d.line((x, y, x + 20 * math.cos(a), y + 20 * math.sin(a)), fill=255, width=5)
    d.ellipse((78, 226, 98, 246), fill=255, outline=0, width=3); d.ellipse((60, 262, 116, 300), fill=60, outline=0, width=3)
    for pts in ([(24, 120), (6, 130), (14, 200), (2, 250)], [(152, 100), (172, 112), (160, 190), (176, 240)]):
        d.line(pts, fill=235, width=7, joint='curve')
    d.line((0, 20, 40, 8, 20, 30, 70, 14), fill=255, width=3); d.line((177, 340, 130, 326, 150, 348, 100, 335), fill=255, width=3)
    d.polygon([(130, 8), (156, 8), (140, 30), (152, 30), (126, 56), (134, 34), (122, 34)], fill=255)
    return fin(im, s)

def desculpe(s):   # DESCULPE - olho enorme chorando
    im, d = base(235); r = random.Random(s)
    d.polygon([(6, 170), (50, 120), (88, 108), (128, 120), (171, 170), (128, 214), (88, 226), (50, 214)], fill=255, outline=0, width=6)
    d.ellipse((50, 116, 126, 220), fill=0); d.ellipse((66, 132, 90, 156), fill=255); d.ellipse((96, 190, 106, 200), fill=255)
    for i in range(9): a = math.radians(200 + i * 17); d.line((88 + 82 * math.cos(a), 168 + 58 * math.sin(a), 88 + 108 * math.cos(a), 168 + 90 * math.sin(a)), fill=0, width=5)
    d.line((14, 84, 88, 52, 160, 70), fill=0, width=9, joint='curve')
    for x, L in ((48, 120), (80, 90), (118, 135), (146, 80)):
        d.line((x, 220, x + r.randint(-4, 4), 220 + L), fill=0, width=7); d.ellipse((x - 8, 216 + L, x + 8, 240 + L), fill=0)
    d.rectangle((0, 336, W, H), fill=0)
    return fin(im, s)

def rot(s):        # ROT - caveira apodrecendo com moscas
    im, d = base(10); r = random.Random(s)
    d.ellipse((30, 30, 147, 190), fill=235); d.polygon([(54, 170), (123, 170), (112, 250), (66, 250)], fill=235)
    d.polygon([(88, 30), (147, 30), (147, 190), (122, 190), (112, 250), (88, 250)], fill=125)
    d.ellipse((44, 90, 82, 140), fill=0); d.ellipse((96, 90, 134, 140), fill=0); d.polygon([(88, 148), (76, 176), (100, 176)], fill=0)
    for x in range(70, 112, 9): d.rectangle((x, 208, x + 5, 240), fill=0)
    d.line((98, 36, 88, 70, 106, 84, 96, 120), fill=0, width=4); d.line((52, 60, 66, 84, 60, 104), fill=0, width=3)
    for _ in range(8): x, y = r.randint(110, 140), r.randint(40, 180); d.ellipse((x, y, x + 8, y + 10), fill=0)
    for _ in range(18): x, y = r.randint(4, 170), r.randint(10, 300); d.ellipse((x, y, x + 5, y + 4), fill=255); d.line((x - 4, y - 3, x + 2, y + 1), fill=255, width=1)
    for x in range(0, W, 8): d.line((x, 290, x + r.randint(-9, 9), 351), fill=235, width=3)
    for x in range(10, 170, 30): d.line(wob(r, x, 300, x + 10, 330, 4, 4), fill=255, width=4)
    return fin(im, s)

def cruel(s):      # CRUELFACE - rosto rachado, olhos e boca costurados
    im, d = base(20); r = random.Random(s)
    d.ellipse((24, 26, 153, 330), fill=225, outline=255, width=4)
    for k in range(7):
        a = r.uniform(0, 6.28); pts = [(88, 170)]
        for i in range(5): pts.append((pts[-1][0] + 24 * math.cos(a) + r.randint(-9, 9), pts[-1][1] + 24 * math.sin(a) + r.randint(-9, 9)))
        d.line(pts, fill=0, width=4)
    for x0 in (50, 98): d.line((x0, 130, x0 + 30, 130), fill=0, width=5); [d.line((x0 + i, 120, x0 + i + 3, 142), fill=0, width=3) for i in range(2, 30, 7)]
    d.line((52, 250, 126, 250), fill=0, width=5)
    for x in range(54, 126, 8): d.line((x, 238, x + 3, 264), fill=0, width=3)
    d.ellipse((70, 168, 106, 196), fill=0)
    for _ in range(30): x, y = r.randint(10, 160), r.randint(0, 350); d.line((x, y, x + r.randint(-10, 10), y + r.randint(4, 14)), fill=255, width=2)
    return fin(im, s)

def nowhere(s):    # NOWHERE - estrada vazia ate o horizonte, placa em branco
    im, d = base(205)
    for i in range(7): d.rectangle((0, i * 14, W, i * 14 + 6), fill=235 - i * 8)
    d.rectangle((0, 190, W, H), fill=20); d.polygon([(84, 190), (92, 190), (160, 351), (16, 351)], fill=95)
    for i in range(9): t = i / 9.0; y = 195 + t * t * 150; w = 2 + t * 5; d.polygon([(88 - w, y), (88 + w, y), (88 + w * 1.6, y + 10 + 10 * t), (88 - w * 1.6, y + 10 + 10 * t)], fill=235)
    d.rectangle((136, 126, 140, 236), fill=0); d.rectangle((112, 104, 164, 140), fill=235, outline=0, width=4)
    d.line((92, 190, 92, 176), fill=0, width=3); d.ellipse((89, 168, 95, 176), fill=0)
    d.ellipse((130, 20, 170, 60), fill=255)
    return fin(im, s)

def dom(s):        # D.O.M. - cabeca de reptiliano de olhos grandes + raios (ref: capa "Protocolo Antirreptiliano")
    im, d = base(0); r = random.Random(s)
    for pts in ([(0, 300), (40, 270), (28, 250), (80, 214)], [(177, 330), (140, 290), (154, 276), (118, 236)], [(10, 40), (50, 70), (40, 80), (74, 104)]):
        d.line(pts, fill=255, width=7)
    d.polygon([(60, 70), (88, 20), (116, 70)], fill=170)
    d.ellipse((44, 56, 133, 272), fill=215, outline=255, width=3)
    for i in range(6): y = 94 + i * 26; d.arc((50, y - 20, 127, y + 20), 20, 160, fill=140, width=2)
    d.polygon([(46, 130), (84, 150), (80, 184), (44, 160)], fill=0); d.polygon([(131, 130), (93, 150), (97, 184), (133, 160)], fill=0)
    d.ellipse((60, 140, 70, 176), fill=255); d.ellipse((107, 140, 117, 176), fill=255); d.rectangle((63, 144, 66, 172), fill=0); d.rectangle((110, 144, 113, 172), fill=0)
    d.ellipse((78, 206, 84, 214), fill=0); d.ellipse((94, 206, 100, 214), fill=0); d.line((66, 240, 88, 246, 110, 240), fill=0, width=4)
    d.polygon([(30, 351), (50, 280), (127, 280), (147, 351)], fill=90)
    return fin(im, s)

def covarde(s):    # COVARDE - touca ninja amassada sobre fundo de marcas repetidas (ref: capa "Odio Puro")
    im, d = base(15); r = random.Random(s)
    for y in range(8, H, 30):
        for x in range(-6 + (y // 30 % 2) * 22, W, 44): d.line((x, y, x + 8, y + 16), fill=105, width=3); d.line((x + 8, y + 16, x + 16, y), fill=105, width=3)
    d.polygon([(0, 351), (14, 292), (88, 270), (163, 292), (177, 351)], fill=10, outline=0)
    d.rounded_rectangle((38, 38, 140, 312), 48, fill=185)
    for _ in range(230): x, y = r.randint(44, 134), r.randint(46, 300); d.line((x, y, x + r.randint(-9, 9), y + r.randint(-7, 7)), fill=r.choice((120, 235, 235, 90)), width=2)
    d.rounded_rectangle((52, 128, 82, 150), 8, fill=0); d.rounded_rectangle((96, 128, 126, 150), 8, fill=0); d.ellipse((60, 134, 72, 146), fill=235); d.ellipse((104, 134, 116, 146), fill=235)
    d.rounded_rectangle((70, 220, 108, 246), 10, fill=0); d.rectangle((76, 224, 102, 232), fill=170)
    d.polygon([(70, 76), (88, 66), (106, 76), (98, 92), (88, 84), (78, 92)], fill=0)
    return fin(im, s)

def ritus(s):      # RITUS - gorila com guitarra na diagonal (ref: capa "Monkey vs Monkey")
    im, d = base(0); r = random.Random(s)
    d.polygon([(0, 351), (10, 240), (60, 205), (118, 205), (167, 240), (177, 351)], fill=60)
    d.ellipse((28, 40, 148, 230), fill=35, outline=255, width=3)
    d.polygon([(40, 100), (88, 82), (138, 100), (138, 126), (40, 126)], fill=0)
    d.ellipse((50, 116, 126, 220), fill=150); d.ellipse((60, 124, 78, 140), fill=0); d.ellipse((100, 124, 118, 140), fill=0)
    d.ellipse((66, 128, 72, 136), fill=255); d.ellipse((106, 128, 112, 136), fill=255)
    d.ellipse((74, 154, 82, 164), fill=0); d.ellipse((96, 154, 104, 164), fill=0); d.polygon([(74, 188), (88, 178), (104, 188), (88, 210)], fill=0)
    for x in range(78, 102, 5): d.rectangle((x, 190, x + 2, 197), fill=255)
    for _ in range(60): x, y = r.randint(30, 146), r.randint(40, 115); d.line((x, y, x + r.randint(-4, 4), y - r.randint(5, 14)), fill=255, width=1)
    d.line((0, 351, 150, 160), fill=235, width=16); d.polygon([(140, 144), (160, 132), (172, 152), (152, 166)], fill=235, outline=0)
    for k in range(7): x = 20 + k * 18; d.line((x - 8, 351 - (x * 190 / 150) + 14 - k * 0, x + 4, 351 - (x * 190 / 150) - 14), fill=0, width=2)
    d.ellipse((6, 290, 42, 326), fill=0, outline=255, width=3)
    return fin(im, s)

# ordem = ordem dos 30 cards em core/skin.c (uma cena para cada um)
SCENES = {0: flower, 1: luto, 2: impotencia, 3: window, 4: malignant, 5: nihil, 6: cadaver, 7: vulture, 8: foimal, 9: karburar,
          10: playboy, 11: jaragua, 12: train, 13: mundo, 14: spikes, 15: fist, 16: disobey, 17: test, 18: carne, 19: mboi,
          20: especies, 21: eureka, 22: dst, 23: desculpe, 24: rot, 25: cruel, 26: nowhere, 27: dom, 28: covarde, 29: ritus}
