from PIL import Image, ImageDraw
import math

S = 2048
img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

# Squircle background with a soft diagonal gradient.
for y in range(S):
    t = y / (S - 1)
    r = int(108 + (255 - 108) * t)
    g = int(92 + (154 - 92) * t)
    b = int(231 + (194 - 231) * t)
    d.line([(0, y), (S, y)], fill=(r, g, b, 255))
mask = Image.new("L", (S, S), 0)
md = ImageDraw.Draw(mask)
md.rounded_rectangle([0, 0, S - 1, S - 1], radius=430, fill=255)
img.putalpha(mask)

# Glow and sparkles.
glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
gd = ImageDraw.Draw(glow)
gd.ellipse([-260, -360, 980, 720], fill=(255, 255, 255, 40))
gd.ellipse([1180, 1120, 2300, 2200], fill=(255, 190, 220, 55))
img = Image.alpha_composite(img, glow)
d = ImageDraw.Draw(img)

INK = (59, 42, 66, 255)
CREAM = (255, 249, 243, 255)
CREAM2 = (255, 240, 232, 255)
PINK = (255, 166, 190, 255)
PINK_DARK = (244, 126, 158, 255)
MINT = (139, 227, 195, 255)

# Ears.
d.polygon([(345, 500), (390, 190), (655, 390)], fill=CREAM, outline=INK, width=26)
d.polygon([(1675, 500), (1630, 190), (1365, 390)], fill=CREAM, outline=INK, width=26)
d.polygon([(420, 430), (445, 275), (585, 390)], fill=PINK, outline=None)
d.polygon([(1600, 430), (1575, 275), (1435, 390)], fill=PINK, outline=None)

# Head and cheeks.
d.ellipse([260, 300, 1788, 1690], fill=CREAM, outline=INK, width=28)
d.ellipse([385, 890, 765, 1140], fill=(255, 205, 210, 135))
d.ellipse([1285, 890, 1665, 1140], fill=(255, 205, 210, 135))

# Closed happy eyes.
for cx in (650, 1400):
    d.arc([cx - 120, 745, cx + 120, 885], 200, 340, fill=INK, width=24)
# Nose and mouth.
d.polygon([(955, 930), (1095, 930), (1025, 1015)], fill=PINK_DARK)
d.line([(1025, 1015), (1025, 1060)], fill=INK, width=18)
d.arc([905, 1010, 1025, 1135], 20, 160, fill=INK, width=18)
d.arc([1025, 1010, 1145, 1135], 20, 160, fill=INK, width=18)

# Whiskers.
for y1, y2, x2 in ((900, 870, 500), (970, 970, 470), (1040, 1070, 500)):
    d.line([(620, y1), (x2, y2)], fill=INK, width=16)
for y1, y2, x2 in ((900, 870, 1548), (970, 970, 1578), (1040, 1070, 1548)):
    d.line([(1425, y1), (x2, y2)], fill=INK, width=16)

# Collar and bell.
d.arc([520, 1360, 1530, 1660], 12, 168, fill=MINT, width=72)
d.ellipse([960, 1460, 1090, 1590], fill=(255, 211, 113, 255), outline=INK, width=14)
d.ellipse([995, 1495, 1055, 1535], fill=(255, 244, 200, 255))

# Sparkles.
def star(cx, cy, r, color):
    pts = []
    for i in range(8):
        a = math.pi / 4 * i
        rr = r if i % 2 == 0 else r * 0.28
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
    d.polygon(pts, fill=color)

star(1565, 330, 90, (255, 255, 255, 235))
star(1700, 470, 45, (255, 255, 255, 210))
star(380, 250, 38, (255, 255, 255, 200))

# Soft inner border.
d.rounded_rectangle([14, 14, S - 15, S - 15], radius=420, outline=(255, 255, 255, 45), width=8)

img = img.resize((1024, 1024), Image.LANCZOS)
img.save("resources/meow-icon.png")
img.save("resources/meow.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
print("saved resources/meow-icon.png and resources/meow.ico")
