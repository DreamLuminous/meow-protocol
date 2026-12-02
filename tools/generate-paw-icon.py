from PIL import Image, ImageDraw
import math

S = 2048
img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
for y in range(S):
    t = y / (S - 1)
    r = int(108 + (255 - 108) * t)
    g = int(92 + (154 - 92) * t)
    b = int(231 + (194 - 231) * t)
    ImageDraw.Draw(img).line([(0, y), (S, y)], fill=(r, g, b, 255))

mask = Image.new("L", (S, S), 0)
ImageDraw.Draw(mask).rounded_rectangle([0, 0, S - 1, S - 1], radius=440, fill=255)
img.putalpha(mask)

glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
gd = ImageDraw.Draw(glow)
gd.ellipse([-300, -380, 1050, 760], fill=(255, 255, 255, 42))
gd.ellipse([1200, 1150, 2350, 2250], fill=(255, 190, 220, 60))
img = Image.alpha_composite(img, glow)

paw = Image.new("RGBA", (S, S), (0, 0, 0, 0))
d = ImageDraw.Draw(paw)
INK = (59, 42, 66, 255)
CREAM = (255, 249, 243, 255)
PINK = (255, 166, 190, 255)

# Main pad.
d.ellipse([282, 560, 1766, 1450], fill=CREAM, outline=INK, width=30)
d.ellipse([520, 820, 950, 1160], fill=(255, 210, 215, 110))
d.ellipse([1098, 820, 1528, 1160], fill=(255, 210, 215, 110))

# Four toe beans.
for cx, cy, rx, ry in ((430, 480, 150, 185), (760, 340, 150, 190),
                       (1288, 340, 150, 190), (1618, 480, 150, 185)):
    d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=CREAM, outline=INK, width=30)
    d.ellipse([cx - rx * 0.32, cy - ry * 0.10, cx + rx * 0.32, cy + ry * 0.55],
              fill=(255, 190, 205, 105))

paw = paw.rotate(-10, resample=Image.BICUBIC, center=(S // 2, S // 2))
scaled = paw.resize((int(S * 0.78), int(S * 0.78)), Image.LANCZOS)
paw = Image.new("RGBA", (S, S), (0, 0, 0, 0))
paw.alpha_composite(scaled, ((S - scaled.width) // 2, (S - scaled.height) // 2))
img = Image.alpha_composite(img, paw)

d = ImageDraw.Draw(img)
# Sparkle.
def star(cx, cy, r, color):
    pts = []
    for i in range(8):
        a = math.pi / 4 * i
        rr = r if i % 2 == 0 else r * 0.25
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
    d.polygon(pts, fill=color)

star(1600, 280, 85, (255, 255, 255, 235))
star(1730, 410, 38, (255, 255, 255, 205))
d.rounded_rectangle([14, 14, S - 15, S - 15], radius=430, outline=(255, 255, 255, 45), width=8)

img = img.resize((1024, 1024), Image.LANCZOS)
img.save("resources/meow-icon.png")
img.save("resources/meow.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
print("saved paw icon")
