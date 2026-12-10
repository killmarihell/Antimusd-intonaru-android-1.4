import numpy as np, math, random
from PIL import Image, ImageDraw, ImageFilter
rng=np.random.default_rng(7)

def post(f, grain=0.10, lv=(0,110,255), cuts=(0.34,0.66), seed=0):
    r=np.random.default_rng(seed); f=np.clip(f+r.normal(0,grain,f.shape),0,1)
    o=np.where(f<cuts[0],lv[0],np.where(f<cuts[1],lv[1],lv[2])).astype(np.uint8)
    return Image.fromarray(o,'L').convert('RGB')

def grid(w,h): y,x=np.mgrid[0:h,0:w].astype(float); return x,y

def t_rings(w,h,s):     # cone de alto-falante
    x,y=grid(w,h); r=np.hypot(x-w*(0.3+0.4*((s*7)%3)/2),y-h*(0.35+0.3*((s*5)%3)/2)); return 0.5+0.5*np.sin(r*(0.55+0.05*(s%4)))*np.exp(-r/(w*1.3))
def t_static(w,h,s): r=np.random.default_rng(s); return r.random((h,w))
def t_wave(w,h,s):      # parede de forma de onda
    r=np.random.default_rng(s); x,y=grid(w,h); amp=np.repeat(r.random(w//2+1)**0.5,2)[:w]*0.5; return (np.abs(y-h/2)/(h/2)<amp[None,:]).astype(float)*0.9+0.05
def t_spec(w,h,s):      # espectrograma
    r=np.random.default_rng(s); x,y=grid(w,h); b=r.random((h//3+1,1)); b=np.repeat(b,3,0)[:h]; return np.clip(b**1.5*(0.6+0.4*np.sin(x/(4+s%5))),0,1)
def t_cracks(w,h,s):    # rachaduras (voronoi)
    r=np.random.default_rng(s); pts=r.random((9,2))*[w,h]; x,y=grid(w,h)
    d=np.stack([np.hypot(x-p[0],y-p[1]) for p in pts]); d.sort(0); return np.clip((d[1]-d[0])/6.0,0,1)
def t_halftone(w,h,s):
    x,y=grid(w,h); g=(y/h if s%2 else x/w); dots=0.5+0.5*np.cos(x*0.9)*np.cos(y*0.9); return (g*1.1>dots*0.9+0.05*(s%3)).astype(float)*0.85+0.08
def t_bars(w,h,s):
    r=np.random.default_rng(s); x,y=grid(w,h); cols=np.repeat(r.random(w//3+1)>0.5,3)[:w]; return np.where(cols[None,:],0.9,0.08)+0*y
def t_glitch(w,h,s):
    r=np.random.default_rng(s); base=np.tile((np.arange(h)[:,None]//4%2)*0.8+0.1,(1,w)).astype(float)
    for i in range(0,h,7): base[i:i+3]=np.roll(base[i:i+3],int(r.integers(-w//2,w//2)),1)
    return base
def t_hatch(w,h,s):
    x,y=grid(w,h); k=3+s%4; return (((x+y*(1+0.3*(s%3)))//k)%2)*0.75+0.12
def t_squares(w,h,s):
    x,y=grid(w,h); d=np.maximum(abs(x-w/2),abs(y-h/2)); return (d//(3+s%3)%2)*0.8+0.1
def t_blobs(w,h,s):
    r=np.random.default_rng(s); x,y=grid(w,h); f=np.zeros((h,w))
    for _ in range(7): cx,cy,rr=r.random()*w,r.random()*h,6+r.random()*16; f+=rr*rr/((x-cx)**2+(y-cy)**2+1)
    return np.clip(f/2.0,0,1)
def t_burst(w,h,s):
    x,y=grid(w,h); a=np.arctan2(y-h/2,x-w/2); return (np.sin(a*(7+s%9))*0.5+0.5)*np.clip(1.3-np.hypot(x-w/2,y-h/2)/(w),0,1)+0.1
def t_moire(w,h,s):
    x,y=grid(w,h); return 0.5+0.25*np.sin(x*0.6+s)+0.25*np.sin(np.hypot(x-w*0.8,y-h*0.2)*0.7)
def t_dots(w,h,s):
    x,y=grid(w,h); return ((x%6<2.5)&(y%6<2.5)).astype(float)*0.85+0.1+0.1*np.sin(y/9+s)
def t_tape(w,h,s):      # fita magnetica: faixas e emendas
    r=np.random.default_rng(s); f=np.zeros((h,w))+0.2
    for i in range(6): y0=int(r.integers(0,h)); f[y0:y0+int(r.integers(2,10))]=0.9 if i%2 else 0.05
    x,y=grid(w,h); return f+0.1*np.sin(x/3)
GEN=[t_rings,t_static,t_wave,t_spec,t_cracks,t_halftone,t_bars,t_glitch,t_hatch,t_squares,t_blobs,t_burst,t_moire,t_dots,t_tape]

def tile(i,w=59,h=117):
    g=GEN[i%len(GEN)]; f=g(w,h,i+3)
    if i>=15:  # segunda volta: inverte e mistura com ruido de fotocopia
        f=1-f
    return post(f,grain=0.07+0.02*(i%3),seed=i)

def horn(sz=96):
    S=sz*3; im=Image.new('L',(S,S),235); d=ImageDraw.Draw(im)
    # corpo (caixa) + pernas
    d.rectangle((S*0.10,S*0.58,S*0.52,S*0.86),fill=70,outline=0,width=4)
    for k in range(3): d.line((S*0.14,S*(0.62+k*0.07),S*0.48,S*(0.62+k*0.07)),fill=150,width=3)
    d.line((S*0.14,S*0.86,S*0.10,S*0.97),fill=0,width=6); d.line((S*0.48,S*0.86,S*0.52,S*0.97),fill=0,width=6)
    # corneta cônica (alto-falante do intonarumori)
    cone=[(S*0.50,S*0.60),(S*0.96,S*0.20),(S*0.96,S*0.78)]; d.polygon(cone,fill=120,outline=0)
    for k,t in enumerate((0.55,0.7,0.85)):
        x=S*(0.50+0.46*t); h=S*(0.2+0.5*t*0.9)*0.5; cy=S*0.5+ S*0.01
        d.ellipse((x-S*0.035,cy-h*0.9,x+S*0.035,cy+h*0.9),outline=0,width=4)
    d.ellipse((S*0.86,S*0.26,S*0.98,S*0.74),fill=25,outline=0,width=4)
    # manivela
    d.line((S*0.31,S*0.58,S*0.31,S*0.38),fill=0,width=7); d.line((S*0.31,S*0.38,S*0.20,S*0.30),fill=0,width=7); d.ellipse((S*0.15,S*0.24,S*0.25,S*0.34),fill=0)
    # alavanca de altura
    d.line((S*0.52,S*0.70,S*0.70,S*0.90),fill=0,width=5)
    im=im.filter(ImageFilter.GaussianBlur(2)).resize((sz,sz),Image.LANCZOS)
    f=np.asarray(im)/255.0; x,y=grid(sz,sz); f=f*0.9+0.1*np.random.default_rng(3).random((sz,sz))
    return post(f,grain=0.06,cuts=(0.28,0.62),seed=9)

def symbol(sz=96):
    """Simbolo PROPRIO da skin: circulo pingando, nota musical e um X por cima (anti-musica). Inspirado no estilo, nao e copia."""
    S=sz*4; im=Image.new('L',(S,S),0); d=ImageDraw.Draw(im); c=S/2; R=S*0.34
    d.ellipse((c-R,c-R,c+R,c+R),outline=255,width=int(S*0.045))
    # notas ligadas (duas colcheias) dentro do circulo
    for nx in (c-S*0.10,c+S*0.08):
        d.ellipse((nx-S*0.05,c+S*0.07,nx+S*0.05,c+S*0.14),fill=255); d.rectangle((nx+S*0.035,c-S*0.16,nx+S*0.055,c+S*0.11),fill=255)
    d.polygon([(c-S*0.065,c-S*0.17),(c+S*0.115,c-S*0.23),(c+S*0.115,c-S*0.15),(c-S*0.065,c-S*0.09)],fill=255)
    # X por cima, passando do circulo
    w=int(S*0.06); e=S*0.46
    d.line((c-e,c-e,c+e,c+e),fill=255,width=w); d.line((c+e,c-e,c-e,c+e),fill=255,width=w)
    # pingos
    r=np.random.default_rng(11)
    for x,y0,L in [(c-R*0.7,c+R*0.7,0.16),(c-R*0.2,c+R,0.22),(c+R*0.35,c+R*0.98,0.12),(c+R*0.8,c+R*0.6,0.18),(c-R*0.95,c+R*0.1,0.10),(c+e*0.92,c+e*0.92,0.10),(c-e*0.92,c+e*0.92,0.14),(c-e*0.9,c-e*0.9,0.11)]:
        d.line((x,y0,x,y0+S*L),fill=255,width=int(S*0.022)); d.ellipse((x-S*0.016,y0+S*L-S*0.012,x+S*0.016,y0+S*L+S*0.026),fill=255)
    for _ in range(26):
        x,y=r.random()*S*0.9+S*0.05,r.random()*S*0.9+S*0.05; q=r.random()*S*0.012+S*0.004
        if abs(np.hypot(x-c,y-c)-R)<S*0.2: d.ellipse((x-q,y-q,x+q,y+q),fill=255)
    im=im.filter(ImageFilter.GaussianBlur(S*0.006)).resize((sz,sz),Image.LANCZOS)
    f=np.asarray(im)/255.0
    return post(f,grain=0.03,cuts=(0.35,0.55),lv=(0,0,255),seed=5)
