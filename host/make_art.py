# gera core/artdata.c (artes originais posterizadas). Rodar da raiz do projeto: python3 host/make_art.py
# art_tiles[30*NFR*59*117] guarda o TOM de cada pixel (0 preto, 1 cinza, 2 branco); ordem: card, quadro, y, x.
import sys; sys.path.insert(0,'host')
import numpy as np
from PIL import Image
from mock_art import symbol
from scenes import SCENES, NFR
def tones(im): return (np.asarray(im.convert('L')) // 100).clip(0, 2).astype(np.uint8)   # 0->0, 110->1, 255->2
def arr(n, a): return f"const unsigned char {n}={{" + ','.join(map(str, a.flatten().tolist())) + "};\n"
t = np.stack([np.stack([tones(f) for f in SCENES[i](i)]) for i in range(30)])
sym = np.asarray(symbol().convert('L'))
open('core/artdata.c', 'w').write(f"/* GERADO por host/make_art.py - nao edite */\n" + arr(f'art_tiles[30*{NFR}*59*117]', t) + arr('art_symbol[96*96]', sym))
if len(sys.argv) > 1:   # folha de conferencia: python3 host/make_art.py sheet.png
    names = "FL.MORTAS LUTO IMPOTENC. AVERSAO MALIGNANT NIHIL CAD.ANAO ABUTRE FOI-MAL KARBURAR PLAYBOY JARAGUA MASHER MUNDO-M. ENVERGON. SEM-ANIST DISOBEY TEST CARNE-H. M'BOI-M. ESPECIES EUREKA DST-NOISE DESCULPE ROT CRUELFACE NOWHERE D.O.M. COVARDE RITUS".split()
    from PIL import ImageDraw
    sc = 3; sh = Image.new('L', (6 * (59 * sc + 6), 5 * (117 * sc + 22)), 40); d = ImageDraw.Draw(sh)
    lv = np.array([0, 110, 255], dtype=np.uint8)
    for i in range(30):
        x, y = (i % 6) * (59 * sc + 6), (i // 6) * (117 * sc + 22)
        sh.paste(Image.fromarray(lv[t[i, int(sys.argv[2]) if len(sys.argv) > 2 else 0]]).resize((59 * sc, 117 * sc), Image.NEAREST), (x, y)); d.text((x + 2, y + 117 * sc + 4), f"{i} {names[i]}", fill=255)
    sh.save(sys.argv[1])
