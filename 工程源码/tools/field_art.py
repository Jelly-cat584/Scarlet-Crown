"""Generate the original tileable battlefield materials and evergreen sprites."""
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import map_coordinates
from scipy.spatial import cKDTree

out = Path(__file__).resolve().parents[2] / '王棋远征/assets/art/field'
out.mkdir(exist_ok=True)
rng = np.random.default_rng(7134)
size = 384
y, x = np.mgrid[0:size, 0:size].astype(float)
def noise(cols, rows=None):
    rows = rows or cols
    return map_coordinates(rng.normal(size=(rows,cols)), [y*rows/size, x*cols/size], mode='grid-wrap')

def tint(value, color):
    return np.asarray(value)[...,None] * np.array(color)

def save(name, rgb, alpha=None):
    if alpha is not None:
        rgb = np.dstack((rgb,alpha))
    image = Image.fromarray(np.clip(rgb,0,255).astype('uint8'))
    image.save(out/(name+'.png'),optimize=True)

# Irregular joints with a worn upper lip, deep bedding and a shared light direction.
large = noise(5)*.58 + noise(12)*.29 + noise(32)*.13
grain = noise(69)*.55+noise(154)*.35+noise(320)*.26
def stones(cols, rows, jitter, bend):
    sy,sx = np.mgrid[:rows,:cols].astype(float)
    sx += .5*(sy%2)
    points = np.column_stack((sx.ravel(),sy.ravel()))
    points += rng.uniform(-jitter,jitter,points.shape)
    period = np.array([cols,rows])
    tree = cKDTree(points%period,boxsize=period)
    pixels = np.stack((x + bend*large, y + bend*noise(9)),axis=2)
    d,ids = tree.query(pixels*period/size,k=2)
    gap = (d[:,:,1]-d[:,:,0])*size/rows*.5
    shade = rng.uniform(-1,1,len(points))[ids[:,:,0]]
    return gap,shade

def relief(z):
    return np.roll(z,1,0)*-1 + np.roll(z,-1,0) + .6*(np.roll(z,-1,1)-np.roll(z,1,1))

joint,tone = stones(11,18,.16,2.2)
joint += grain*.67
rise = np.clip((joint-.35)/3,0,1)**.66
shade = .51+.49*rise+relief(rise)*.32+tone*.14+large*.12+grain*.12
save('paving',tint(shade,[159,135,99])+tint(np.maximum(-large,0),[-12,0,-7]))
joint,tone = stones(10,11,.44,3)
rise = np.clip((joint+grain*.42)/4,0,1)**.5
save('obsidian',tint(.44+.55*rise+relief(rise)*.63+tone*.24+large*.18+grain*.06,[75,79,124])
     +tint(np.exp(-joint*1.7),[24,12,63]))
save('ice',tint(.88+tone*.068+large*.16+grain*.025,[85,188,222])
     +tint(np.exp(-joint*1.7)+.16*np.maximum(0,relief(rise)),[189,116,81])
     +tint(np.clip(np.sin((x+y)*np.pi/48+large*.5)-.66,0,1),[92,80,61]))
joint,tone = stones(16,15,.49,4)
molten = np.clip(1-joint*.20+.17*large+.13*grain,0,1)
save('magma',tint(.68+tone*.18+grain*.1+large*.2,[89,29,29])
     +tint(np.sqrt(molten),[213,51,0])+tint(molten**2,[55,113,9])+tint(molten**6,[12,67,83]))
# Intersecting wave fronts scroll independently of the river bed.
wave = noise(11,25)+.43*noise(18,48)+.14*noise(48,96)
save('current',tint(.86+large*.16+wave*.13,[14,116,144])+tint(np.maximum(wave,0)**2,[3,10,10]))
joint,_ = stones(9,19,.46,6)
foam = np.exp(-joint*1.12)*(.62+.26*large)+np.clip(wave-1.5,0,1)*.5
save('caustics',tint(np.ones_like(x),[121,247,255]),foam*228)
# Sparse warm flowers and hand-drawn groups of grass blades.
grass = Image.fromarray(np.clip(tint(.88+.14*large+.088*grain,[66,105,63])+tint(large,[9,3,-9]),0,255).astype('uint8'))
draw = ImageDraw.Draw(grass,'RGBA')
for _ in range(820):
    px,py = rng.integers(6,size-6,2)
    draw.ellipse((px-3,py-1,px+4,py+1),fill=(11,38,28,92))
    for _ in range(4):
        lean = rng.integers(-4,5)
        draw.line((px,py,px+lean,py-rng.integers(1,6)),fill=(156,177,77,int(rng.integers(30,112))))
    if rng.random()<.07:
        draw.ellipse((px,py-4,px+2,py-2),fill=(255,220,131,174))
grass.save(out/'meadow.png')

# Conifer silhouettes assembled from drooping boughs and fine sprays of needles.
for variant in range(4):
    im = Image.new('RGBA',(192,256))
    draw = ImageDraw.Draw(im)
    draw.polygon([(87,248),(94,40),(105,248)],fill=(65,39,22))
    draw.line((91,244,95,82),fill=(174,116,54),width=5)
    palette = np.array([(54,132,79),(113,155,64),(48,120,105),(104,149,83)][variant])
    for layer in range(9):
        radius=81-layer*8
        base=206-21*layer
        for branch in range(26):
            a = branch*2.4+layer
            dx = np.cos(a)*radius*rng.uniform(.72,1.08)
            by = base+np.sin(a)*radius*.24+rng.uniform(-7,7)
            start = base-34-radius*.26
            lit = (.74-.35*np.cos(a)+layer*.066)*rng.uniform(.76,1.12)
            def green(k):
                return tuple(np.clip(palette*lit*k+[1,9,13],0,255).astype(int))
            draw.polygon([(96,start),(96+dx,by),(96+dx*.48,by-6),(95,by-14)],fill=green(.45))
            for spray in range(18):
                u = spray/18
                bx = 96+dx*u
                cy = start+(by-start)*u**.78
                length = (1.35-u)*rng.uniform(6,17)
                for side in (-1,1):
                    tx = bx + side*length*.63+dx*.1
                    ty = cy + length
                    draw.line((bx,cy,tx,ty),fill=green(rng.uniform(.52,1.08)),width=4)
                    draw.line((bx,cy,tx-1,ty-2),fill=green(rng.uniform(.86,1.42)),width=2)
    im.resize((64,84),Image.Resampling.LANCZOS).save(out/f'pine{variant}.png')

