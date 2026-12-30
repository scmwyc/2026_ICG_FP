"""Draw every texture used by the animation (faces, exam paper, signs).
Usage:  python tools/make_textures.py              (needs Pillow; run inside src/)
        python tools/make_textures.py NAME ...     only write the textures with these names
The generated PNG files are already in asset/texture, run this only after editing a text or a face.
"""
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "asset", "texture")
# (file, index in the collection): the first one that exists is used. The film was drawn with Noto Sans TC.
FONTS = [("C:/Windows/Fonts/NotoSansTC-VF.ttf", 0), ("/System/Library/Fonts/Hiragino Sans GB.ttc", 2)]
FONT = next((f for f in FONTS if os.path.exists(f[0])), FONTS[0])
ONLY = sys.argv[1:]
os.makedirs(OUT, exist_ok=True)

def font(size, weight=700):
    f = ImageFont.truetype(FONT[0], size, index=FONT[1])
    try: f.set_variation_by_axes([weight])
    except OSError: pass                    # not a variable font: one weight only
    return f

def save(img, name):
    if not ONLY or name in ONLY: img.save(os.path.join(OUT, name + ".png"))

# ------------------------------------------------------------------ faces
S = 1024
INK = (38, 24, 26, 255)

class Face:
    """Transparent decal that is projected on the front of a head. Origin at the centre, y up, range -1..1."""
    def __init__(self):
        self.im = Image.new("RGBA", (S * 2, S * 2), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.im)
    def P(self, x, y): return ((x + 1) * S, (1 - y) * S)
    def ell(self, x, y, rx, ry, fill, outline=None, w=0.0):
        a, b = self.P(x - rx, y + ry), self.P(x + rx, y - ry)
        self.d.ellipse([a, b], fill=fill, outline=outline, width=int(w * S))
    def line(self, pts, w, col=INK):
        q = [self.P(*p) for p in pts]
        self.d.line(q, fill=col, width=int(w * S), joint="curve")
        r = w * S / 2
        for p in (q[0], q[-1]): self.d.ellipse([p[0] - r, p[1] - r, p[0] + r, p[1] + r], fill=col)
    def poly(self, pts, fill): self.d.polygon([self.P(*p) for p in pts], fill=fill)
    def arc(self, x, y, rx, ry, a0, a1, w, col=INK, n=40):
        self.line([(x + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
                    y + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)], w, col)
    def blush(self, a=110):
        lay = Image.new("RGBA", self.im.size, (240, 110, 100, 0))
        dd = ImageDraw.Draw(lay)
        for sx in (-1, 1):
            p, q = self.P(sx * .62 - .15, -.17), self.P(sx * .62 + .15, -.35)
            dd.ellipse([p, q], fill=(240, 110, 100, a))
        self.im = Image.alpha_composite(lay.filter(ImageFilter.GaussianBlur(40)), self.im)
        self.d = ImageDraw.Draw(self.im)
    def eye(self, sx, x=.36, y=.02, rx=.17, ry=.24, iris=(92, 58, 40), look=(0, 0), pupil=.10):
        cx = sx * x
        self.ell(cx, y, rx, ry, (255, 255, 255, 255), INK, .022)
        ix, iy = cx + look[0], y + look[1]
        self.ell(ix, iy, pupil * 1.15, pupil * 1.5, iris + (255,))
        self.ell(ix, iy, pupil * .62, pupil * .9, (22, 14, 16, 255))
        self.ell(ix - .035, iy + .065, .036, .045, (255, 255, 255, 255))
        self.arc(cx, y, rx, ry, 15, 165, .05)              # upper lashes
    def brow(self, sx, inner, outer, w=.07, x0=.15, x1=.56, col=INK):
        self.line([(sx * x0, inner), (sx * (x0 + x1) / 2, (inner + outer) / 2 + .03), (sx * x1, outer)], w, col)
    def lids(self, sx, slope, x=.36, y=.02, h=.13, skin=(247, 205, 172, 255)):
        """angry upper eyelids: a skin coloured wedge covering the top of the eye"""
        a, b = (sx * (x - .21), y + h - slope), (sx * (x + .21), y + h + slope)
        self.poly([a, b, (sx * (x + .21), y + .30), (sx * (x - .21), y + .30)], skin)
        self.line([a, b], .05)
    def done(self, name):
        save(self.im.resize((S, S), Image.LANCZOS), name)

def vein(f, x, y, s=.09):
    for a in (45, 135, 225, 315):
        c, d = math.cos(math.radians(a)), math.sin(math.radians(a))
        px, py = x + c * s, y + d * s
        f.line([(px + c * s - d * s * .5, py + d * s + c * s * .5), (px - c * s * .35, py - d * s * .35),
                (px + c * s + d * s * .5, py + d * s - c * s * .5)], .026, (205, 30, 34, 255))

MOUTH, TONGUE, WHITE = (120, 28, 34, 255), (226, 104, 104, 255), (255, 255, 255, 255)

def open_mouth(f, y, rx, ry):
    f.ell(0, y, rx, ry, MOUTH, INK, .025)
    f.ell(0, y - ry * .45, rx * .6, ry * .38, TONGUE)

def teeth(f, y, w, h):
    f.poly([(-w, y - h * .7), (-w * .85, y + h), (w * .85, y + h), (w, y - h * .7), (w * .6, y - h), (-w * .6, y - h)], WHITE)
    f.line([(-w, y - h * .7), (-w * .85, y + h), (w * .85, y + h), (w, y - h * .7), (w * .6, y - h), (-w * .6, y - h), (-w, y - h * .7)], .03)
    f.line([(-w * .95, y), (w * .95, y)], .018)
    for i in range(-3, 4): f.line([(i * w / 4, y + h), (i * w / 4, y - h)], .014)

def student_faces():
    f = Face(); f.blush()                                   # worried, about to cry
    for s in (-1, 1): f.eye(s, look=(0, -.03)); f.brow(s, .46, .33)
    f.arc(0, -.50, .16, .09, 20, 160, .035)
    f.ell(.60, -.10, .045, .075, (150, 215, 250, 255), (60, 130, 190, 255), .012); f.done("face_worried")
    for k, (rx, ry) in enumerate(((.12, .13), (.17, .07))):  # talking (2 frames)
        f = Face(); f.blush()
        for s in (-1, 1): f.eye(s, look=(.03, .02)); f.brow(s, .47, .33)
        open_mouth(f, -.47, rx, ry); f.done("face_talk%d" % k)
    f = Face()                                              # despair: empty eyes, gloomy lines on the forehead, no tears
    for i in range(7): f.line([(.20 + .085 * i, .74 - .035 * i), (.20 + .085 * i, .50 - .02 * i - .05 * (i % 2))], .014, (70, 80, 130, 255))
    for s in (-1, 1):
        f.ell(s * .36, .02, .17, .22, (255, 255, 255, 255), INK, .022); f.ell(s * .36, .0, .035, .045, (40, 30, 40, 255))
        f.brow(s, .46, .30)
        f.arc(s * .36, -.05, .17, .25, 215, 325, .018, (120, 90, 110, 255))        # bags under the eyes
    f.line([(-.17, -.52), (-.10, -.44), (-.03, -.51), (.04, -.44), (.11, -.51), (.17, -.45)], .035); f.done("face_despair")
    f = Face()                                              # the dark side: only two burning slits are left of the face
    for s in (-1, 1): f.poly([(s * .17, -.05), (s * .56, .13), (s * .53, .02), (s * .34, -.07)], (255, 84, 24, 255))
    f.arc(0, -.56, .17, .08, 25, 155, .03, (96, 60, 84, 255)); f.done("face_dark")
    for name in ("face_inhale", "face_exhale"):             # calm down: a deep breath with closed eyes
        f = Face(); f.blush(80)
        for s in (-1, 1): f.arc(s * .36, .0, .15, .10, 200, 340, .05); f.brow(s, .40, .33)
        if name == "face_inhale": f.line([(-.09, -.47), (0, -.455), (.09, -.47)], .035)
        else: f.ell(0, -.48, .065, .075, MOUTH, INK, .025)
        f.done(name)
    f = Face(); f.blush(150)                                # angry
    for s in (-1, 1): f.eye(s, pupil=.075); f.lids(s, .09); f.brow(s, .16, .40, .085)
    teeth(f, -.47, .25, .10); vein(f, .60, .56); f.done("face_angry")
    f = Face()                                              # dead inside: call ended
    for s in (-1, 1): f.eye(s, pupil=.05); f.brow(s, .36, .36)
    f.line([(-.13, -.47), (.13, -.47)], .035); f.done("face_blank")
    f = Face()                                              # rage: burning eyes
    for s in (-1, 1):
        for r, c in ((1.0, (255, 90, 10, 255)), (.74, (255, 170, 20, 255)), (.45, (255, 235, 120, 255))):
            f.ell(s * .36, .0, .19 * r, .21 * r, c)
        f.poly([(s * .13, .02), (s * .60, .24), (s * .60, .36), (s * .13, .36)], (247, 205, 172, 255))
        f.brow(s, .06, .36, .10)
    teeth(f, -.45, .33, .15); vein(f, .60, .60, .10); vein(f, -.64, .52, .075); f.done("face_rage")
    f = Face(); f.blush(80)                                 # smug
    for s in (-1, 1):
        f.arc(s * .36, -.02, .16, .14, 15, 165, .055); f.brow(s, .30, .42)
    f.poly([(-.26, -.36), (.30, -.30), (.22, -.52), (.02, -.60), (-.16, -.52)], WHITE)
    f.line([(-.26, -.36), (.30, -.30), (.22, -.52), (.02, -.60), (-.16, -.52), (-.26, -.36)], .03)
    f.done("face_smug")

def old_face(name, mouth, eyes="open", brow=(.40, .40), hair=(236, 236, 236), glasses=True, pupil=.07, moustache=True):
    f = Face(); f.blush(70)
    for s in (-1, 1):
        if eyes == "open": f.eye(s, rx=.13, ry=.17, pupil=pupil, iris=(70, 70, 80))
        elif eyes == "closed": f.arc(s * .36, .0, .13, .09, 200, 340, .04)
        elif eyes == "half":
            f.eye(s, rx=.13, ry=.17, pupil=pupil, iris=(70, 70, 80)); f.lids(s, .0, h=.03, skin=(240, 196, 164, 255))
        f.brow(s, *brow, .085, col=hair + (255,))
        if glasses: f.arc(s * .36, .0, .23, .24, 0, 360, .035, (52, 46, 60, 255), 60)
    if glasses: f.line([(-.13, .04), (.13, .04)], .035, (52, 46, 60, 255))
    if mouth == "open": open_mouth(f, -.52, .11, .12)
    elif mouth == "small": open_mouth(f, -.50, .12, .05)
    else: f.line([(-.10, -.52), (.10, -.52)], .035)
    if moustache:
        f.poly([(0, -.24), (.16, -.27), (.34, -.42), (.15, -.42), (0, -.37), (-.15, -.42), (-.34, -.42), (-.16, -.27)], hair + (255,))
    f.done(name)

# ------------------------------------------------------------------ exam paper
def paper():
    W, H = 1024, 1448
    im = Image.new("RGB", (W, H), (252, 250, 240)); d = ImageDraw.Draw(im)
    d.rectangle([28, 28, W - 28, H - 28], outline=(60, 60, 70), width=5)
    d.text((W / 2, 120), "學期成績試算表", font=font(84, 900), fill=(30, 30, 40), anchor="mm")
    d.text((70, 215), "科目：微積分（一）", font=font(44, 500), fill=(40, 40, 50), anchor="lm")
    d.text((70, 280), "姓名：劉思齊　　學號：167550067", font=font(44, 500), fill=(40, 40, 50), anchor="lm")
    rows = [("項目", "分數", "比重", "得分"), ("作業", "80", "30%", "24.0"), ("期中考", "50", "30%", "15.0"), ("期末考", "51", "40%", "20.4")]
    y0, rh, xs = 350, 104, [70, 370, 570, 760, 954]
    for r, row in enumerate(rows):
        y = y0 + r * rh
        if r == 0: d.rectangle([xs[0], y, xs[-1], y + rh], fill=(222, 228, 240))
        for c, t in enumerate(row):
            d.rectangle([xs[c], y, xs[c + 1], y + rh], outline=(60, 60, 70), width=4)
            d.text(((xs[c] + xs[c + 1]) / 2, y + rh / 2), t, font=font(46, 700 if r == 0 else 500), fill=(35, 35, 45), anchor="mm")
    d.text((70, 850), "學期總成績", font=font(60, 900), fill=(30, 30, 40), anchor="lm")
    red = (214, 24, 30)
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0)); dd = ImageDraw.Draw(lay)
    dd.text((W / 2, 1060), "59.4", font=font(320, 900), fill=red, anchor="mm")
    for k in range(3):
        dd.arc([110 + k * 7, 885 - k * 5, 930 - k * 4, 1262 + k * 5], 15 + k * 30, 365 + k * 28, fill=red, width=11)
    dd.line([(250, 1285), (790, 1270)], fill=red, width=13); dd.line([(270, 1310), (760, 1298)], fill=red, width=9)
    dd.text((900, 1375), "不及格", font=font(66, 900), fill=red, anchor="rm")
    lay = lay.rotate(4, center=(W / 2, 1060), resample=Image.BICUBIC)
    im.paste(lay, (0, 0), lay); save(im, "paper")

def paper_back():
    """the score shines through the back of the paper (the uv are already mirrored when it is seen from behind)"""
    im = Image.open(os.path.join(OUT, "paper.png")).convert("RGB")
    save(Image.blend(im, Image.new("RGB", im.size, (248, 246, 238)), .84), "paper_back")

def paper_taped():
    """the same paper, stuck on the rocket with 4 strips of tape"""
    p = Image.open(os.path.join(OUT, "paper.png")).convert("RGB"); w, h = p.size; m = 90
    im = Image.new("RGBA", (w + 2 * m, h + 2 * m), (252, 250, 240, 0)); im.paste(p, (m, m)); d = ImageDraw.Draw(im)
    d.rectangle([m, m, m + w, m + h], outline=INK, width=9)
    for sx in (-1, 1):
        for sy in (-1, 1):
            cx, cy = (m + 40 if sx < 0 else m + w - 40), (m + 40 if sy < 0 else m + h - 40); a = math.radians(-45 * sx * sy)
            q = [(cx + math.cos(a) * x - math.sin(a) * y, cy + math.sin(a) * x + math.cos(a) * y) for x, y in ((-150, -45), (150, -45), (150, 45), (-150, 45))]
            d.polygon(q, fill=(250, 200, 60, 255)); d.line(q + q[:2], fill=INK, width=9)
    save(im, "paper_taped")

def phone_screens():
    for name, bg, state in (("phone_contact", (34, 40, 58), "手機"), ("phone_dial", (24, 92, 74), "撥號中…")):
        im = Image.new("RGB", (512, 1040), bg); d = ImageDraw.Draw(im); white = (255, 255, 255)
        d.ellipse([146, 90, 366, 310], fill=(226, 190, 164)); d.arc([176, 160, 256, 240], 0, 360, fill=(52, 46, 60), width=9); d.arc([256, 160, 336, 240], 0, 360, fill=(52, 46, 60), width=9)
        d.polygon([(256, 236), (326, 276), (256, 262), (186, 276)], fill=white)
        d.text((256, 400), "微積分教授", font=font(84, 900), fill=white, anchor="mm")
        d.text((256, 545), "E405", font=font(170, 900), fill=(255, 214, 92), anchor="mm")
        d.text((256, 690), state, font=font(72, 700), fill=(214, 226, 236), anchor="mm")
        d.ellipse([166, 790, 346, 970], fill=(52, 190, 96) if name == "phone_contact" else (222, 60, 54))
        a0 = 0 if name == "phone_contact" else 135          # receiver: green = call, red = hang up
        r = Image.new("RGBA", (180, 180), (0, 0, 0, 0)); e = ImageDraw.Draw(r)
        e.arc([42, 42, 170, 170], 135, 285, fill=white, width=22); e.ellipse([48, 108, 92, 152], fill=white); e.ellipse([104, 36, 148, 80], fill=white)
        r = r.rotate(-a0, resample=Image.BICUBIC); im.paste(r, (166, 790), r); save(im, name)

def away_note():
    """hangs on the door of E404: nobody was hurt in this film"""
    im = Image.new("RGB", (768, 384), (250, 232, 150)); d = ImageDraw.Draw(im)
    d.rectangle([12, 12, 755, 371], outline=(60, 44, 30), width=8)
    d.text((384, 140), "出差中", font=font(170, 900), fill=(180, 40, 34), anchor="mm")
    d.text((384, 300), "下週一回來", font=font(76, 700), fill=(60, 44, 30), anchor="mm"); save(im, "away")

def sign(name, big, small, bg=(28, 74, 112)):
    im = Image.new("RGB", (768, 384), bg); d = ImageDraw.Draw(im)
    d.rectangle([14, 14, 753, 369], outline=(240, 240, 240), width=8)
    d.text((384, 145), big, font=font(190, 900), fill=(255, 255, 255), anchor="mm")
    d.text((384, 305), small, font=font(66, 700), fill=(235, 240, 245), anchor="mm"); save(im, name)

def building_sign():
    im = Image.new("RGB", (384, 1536), (150, 34, 34)); d = ImageDraw.Draw(im)
    d.rectangle([16, 16, 367, 1519], outline=(250, 226, 160), width=10)
    for i, t in enumerate(["工", "程", "三", "館"]):
        d.text((192, 215 + i * 368), t, font=font(270 if len(t) == 1 else 235, 900), fill=(255, 238, 190), anchor="mm")
    save(im, "sign_building")

def posters():
    for n, (bg, a, b) in enumerate([((250, 214, 90), "停修截止", "昨天"), ((130, 200, 170), "走廊", "禁止奔跑"), ((235, 140, 130), "期末考", "加油")]):
        im = Image.new("RGB", (512, 704), bg); d = ImageDraw.Draw(im)
        d.rectangle([18, 18, 493, 685], outline=(50, 40, 40), width=8)
        d.text((256, 230), a, font=font(108, 900), fill=(50, 36, 36), anchor="mm")
        d.text((256, 430), b, font=font(170 if len(b) < 4 else 104, 900), fill=(50, 36, 36), anchor="mm")
        for i in range(3): d.line([(90, 570 + i * 32), (420 - i * 50, 570 + i * 32)], fill=(80, 60, 60), width=9)
        save(im, "poster%d" % n)

# ------------------------------------------------------------------ overlays (the film has no subtitles)
def reticle():
    im = Image.new("RGBA", (1024, 1024), (0, 0, 0, 0)); d = ImageDraw.Draw(im); c = (255, 44, 36, 255)
    for i in range(4): d.arc([90, 90, 934, 934], i * 90 + 14, i * 90 + 76, fill=c, width=22)
    d.ellipse([230, 230, 794, 794], outline=c, width=9)
    for a in range(4):
        x, y = math.cos(a * math.pi / 2), math.sin(a * math.pi / 2)
        d.line([(512 + x * 210, 512 + y * 210), (512 + x * 480, 512 + y * 480)], fill=c, width=14)
    save(im, "reticle")

def to_be_continued():
    im = Image.new("RGBA", (1500, 300), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    arrow = [(20, 150), (190, 20), (190, 80), (1470, 80), (1430, 150), (1470, 220), (190, 220), (190, 280)]
    d.polygon(arrow, fill=(244, 214, 122, 255)); d.line(arrow + arrow[:2], fill=(46, 26, 22, 255), width=14, joint="curve")
    d.text((820, 148), "TO BE CONTINUED", font=font(112, 900), fill=(46, 26, 22), anchor="mm"); save(im, "tbc")

if __name__ == "__main__":
    student_faces()
    old_face("prof_calm", "line", "half", (.36, .38)); old_face("prof_sip", "line", "closed", (.40, .40))
    old_face("prof_talk", "small", "half", (.36, .40)); old_face("prof_shock", "open", "open", (.50, .42), pupil=.045)
    old_face("prof2_shock", "open", "open", (.48, .40), (60, 44, 40), False, .045, False)
    old_face("prof3_shock", "small", "open", (.46, .42), (120, 90, 60), True, .05, False)
    old_face("prof_notice", "line", "open", (.42, .40)); old_face("prof_gulp", "line", "open", (.52, .38), pupil=.04)
    old_face("prof2_look", "line", "open", (.40, .40), (60, 44, 40), False, .07, False)
    old_face("prof3_look", "line", "open", (.40, .40), (120, 90, 60), True, .07, False)
    paper(); paper_back(); paper_taped(); phone_screens(); away_note()
    for n in range(401, 414): sign("sign_%d" % n, "E%d" % n, "教授研究室")
    building_sign(); posters(); reticle(); to_be_continued()
    print("textures written to", os.path.normpath(OUT))
