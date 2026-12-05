# regenerate the original texture assets; pillow and numpy are only needed for this script
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

out = Path(__file__).resolve().parents[1] / 'resources' / 'textures'
out.mkdir(parents=True, exist_ok=True)
n = 256
y, x = np.mgrid[:n, :n]
u, v = x / n, y / n
rng = np.random.default_rng(6)

def save(name, a):
    Image.fromarray(np.uint8(np.clip(a, 0, 255))).save(out / (name + '.png'))

def normal(name, height, strength):
    # periodic differences keep the tile boundaries continuous
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * strength
    # rows point downward in the png; the upload flips the image vertically
    normals = np.stack([-dx, dy, np.ones_like(dx)], axis=-1)
    normals /= np.linalg.norm(normals, axis=-1, keepdims=True)
    save(name, np.rint(128 + 127 * normals))

row = np.floor(v * 4)
bx = (u * 4 + (row % 2) * 0.5) % 1
by = (v * 4) % 1
edge = np.minimum(np.minimum(bx, 1 - bx), np.minimum(by, 1 - by))
bevel = np.clip((edge - 0.025) / 0.065, 0, 1)
bevel = bevel * bevel * (3 - 2 * bevel)
height = bevel + 0.025 * np.sin(2*np.pi*u*32) * np.sin(2*np.pi*v*24)
noise = rng.normal(0, 2, (n,n))
brick = np.stack([75+60*bevel+noise, 38+27*bevel+noise, 53+30*bevel+noise], axis=-1)
save('brick_color', brick)
normal('brick_normal', height, 4)
height = 0.2*np.cos(2*np.pi*u*16)*np.cos(2*np.pi*v*16)
height += 0.035*np.sin(2*np.pi*u*47)*np.sin(2*np.pi*v*39)
base = 130 + 15*height + rng.normal(0,4,(n,n))
save('pavement_color', np.stack([base,base+2,base+10],axis=-1))
normal('pavement_normal', height, 3)
save('flat_normal', np.broadcast_to([128,128,255], (n,n,3)))

# a repeatable advertisement strip made from text and simple shapes
im = Image.new('RGB', (1024,256), (5,9,22))
d = ImageDraw.Draw(im)
font_path = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
try:
    font = ImageFont.truetype(font_path,68)
except OSError:
    font = ImageFont.load_default()
for start, text, color in [(20,'NEON',(255,35,150)),(350,'CITY',(30,230,255)),(660,'24/7',(255,205,40))]:
    d.text((start,85),text,font=font,fill=color)
for yy in (24,228):
    d.line((0,yy,1023,yy),fill=(35,170,220),width=5)
im.save(out / 'sign_color.png')
print('wrote six texture assets to',out)
