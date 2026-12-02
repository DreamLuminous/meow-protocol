from PIL import Image, ImageDraw

S = 2048
img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)

# Same gradient family as the titlebar mark.
for y in range(S):
    t = y / (S - 1)
    r = int(108 + (255 - 108) * t)
    g = int(92 + (154 - 92) * t)
    b = int(231 + (194 - 231) * t)
    d.line([(0, y), (S, y)], fill=(r, g, b, 255))

mask = Image.new("L", (S, S), 0)
ImageDraw.Draw(mask).rounded_rectangle([0, 0, S - 1, S - 1], radius=440, fill=255)
img.putalpha(mask)

# Soft highlight, no extra icon shapes.
glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
gd = ImageDraw.Draw(glow)
gd.ellipse([-300, -380, 1050, 760], fill=(255, 255, 255, 38))
img = Image.alpha_composite(img, glow)
d = ImageDraw.Draw(img)

# Exact titlebar paw geometry scaled from 32x32.
u = S / 32.0
def ellipse(cx, cy, rx, ry):
    d.ellipse([cx * u - rx * u, cy * u - ry * u, cx * u + rx * u, cy * u + ry * u], fill=(255, 255, 255, 255))

ellipse(16, 21, 9, 7)
ellipse(7, 13, 4, 5)
ellipse(13, 7, 3.6, 4.8)
ellipse(20, 7, 3.6, 4.8)
ellipse(26, 13, 4, 5)

img = img.resize((1024, 1024), Image.LANCZOS)
img.save("resources/meow-icon.png")
img.save("resources/meow.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
print("saved titlebar-matching paw mark")
