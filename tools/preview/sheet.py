import sys, glob, os
from PIL import Image, ImageDraw
d = sys.argv[1]; scale = 3
files = sorted(glob.glob(os.path.join(d, '*.ppm')))
for f in files:
    Image.open(f).resize((240*scale, 135*scale), Image.NEAREST).save(f[:-4] + '.png')
cols = 3; pad = 24
rows = (len(files) + cols - 1) // cols
sw, sh = 240*2, 135*2
sheet = Image.new('RGB', (cols*(sw+pad)+pad, rows*(sh+pad)+pad), (30, 32, 38))
for i, f in enumerate(files):
    im = Image.open(f).resize((sw, sh), Image.NEAREST)
    x = pad + (i % cols)*(sw+pad); y = pad + (i//cols)*(sh+pad)
    sheet.paste(im, (x, y))
sheet.save(os.path.join(d, 'contact_sheet.png'))
for f in files: os.remove(f)
