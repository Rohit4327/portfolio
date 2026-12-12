import sys
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as ndi
src, out = sys.argv[1], sys.argv[2]
im = Image.open(src).convert("RGB")
S=1.36
boxes = {k: tuple(int(v*S) for v in b) for k,b in {"red": (80, 480, 610, 1352), "navy": (575, 480, 1004, 1345)}.items()}
for name, box in boxes.items():
    c = np.asarray(im.crop(box)).astype(int)
    r, g, b = c[..., 0], c[..., 1], c[..., 2]
    yellow = (r > 175) & (g > 140) & (b < 150) & (r - b > 60) & (r - g < 75)
    fg = ~yellow
    if name == "red":
        navyblk = (b - r > 18) & (r < 70) & (b < 120)
        fg &= ~navyblk
    fg = ndi.binary_opening(fg, structure=np.ones((int(17*S), int(17*S))))
    lab, n = ndi.label(fg)
    sizes = ndi.sum(fg, lab, range(1, n + 1))
    keep = lab == (1 + int(np.argmax(sizes)))
    keep = ndi.binary_dilation(keep, structure=np.ones((5, 5))) & ~yellow
    keep = ndi.binary_fill_holes(ndi.binary_closing(keep, structure=np.ones((7, 7))))
    alpha = Image.fromarray((keep * 255).astype("uint8")).filter(ImageFilter.GaussianBlur(1.0))
    rgba = im.crop(box).convert("RGBA"); rgba.putalpha(alpha)
    ys, xs = np.where(keep)
    rgba = rgba.crop((max(xs.min() - 4, 0), max(ys.min() - 4, 0), xs.max() + 5, ys.max() + 5))
    rgba.save(f"{out}/nozzle_{name}.png"); print(name, rgba.size, f"{keep.mean():.2f}")
    bg = Image.new("RGBA", rgba.size, (40, 160, 90, 255)); bg.alpha_composite(rgba); bg.convert("RGB").save(f"{out}/check_{name}.png")
SC=lambda i: i.resize((i.width*600//i.height,600))
a = SC(Image.open(f"{out}/check_red.png")); b2 = SC(Image.open(f"{out}/check_navy.png"))

m = Image.new("RGB", (a.width + b2.width + 10, max(a.height, b2.height)), "white"); m.paste(a, (0, 0)); m.paste(b2, (a.width + 10, 0)); m.save(f"{out}/check.png")
