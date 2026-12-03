# Draws the marks of the game window (card sharp's design §4.4, §4.5).
#
# A NOTICER is shown a SMUDGE: a pencil mark in the top left corner of the back,
# where the reader's pencil wrote the face until 2026-12-02 -- the same place on
# every card, as much lead on every one, and nothing of the face (the owner,
# 2026-12-03: the faults the mock-up of 2026-11-24 drew into the back's pattern
# were hard to see on either deck, and some much harder than others). A sign is a
# number 1..99 and picks the smudge's shape, so two marked cards tell apart: two
# pencil marks side by side, of ten kinds, each turned and moved by the sign's
# own lot, and drawn heavier or lighter until its lead is its pencil's. The
# pencil is the old one's dark lead on every back; on a dark back (SMUDGE_HARD:
# the classic one) it is pressed harder, so that both decks show it as plainly.
#
# On a FACE a sign is a small dark speck in the margin (design §4.5): one
# picture for every sign, put where the sign says on a line MARGIN in from the
# card's edge. The ninety-nine places are spread evenly over the stretches of
# that line where no face of the style carries ink (every face read against
# the paper round it) and dealt to the signs by lot, with a fixed seed: two
# signs a player notices sit apart on the faces.
#
# A READER knows the card, and is shown it at a glance (the owner, 2026-12-02;
# until then the face was pencilled into the back's corner, small and faint,
# and could not be made out): on a back, the face on a pale LABEL with a gold
# edge, as the dealer's frame labels the cards it offers, over the corner the
# smudge would take; on a face, a gold PIN under the index. The label is drawn
# four times over, for a card upright, lying on either side and turned right
# round, so that its words stand upright for the player at every seat.
#
# Usage: python -I tools/make_marks.py [--paa <ImageToPAA.exe>] [--no-paa]
#
# Reads art/cards/<style>/back.png and the faces art/cards/<style>/c_*.png
# (tools/make_cards.py, whose font and suits the label is written with). Writes
# art/marks/_smudges.png (the ninety-nine smudges on the corner of each back),
# art/marks/<style>_specks.png (the ninety-nine specks on one face, and where
# the faces of the style carry ink), art/marks/_view.png (a back, a noticed and
# a read back, a noticed and a read face, as the mock-up's sheet),
# art/marks/_labels.png (some labels, each in its four turns, larger),
# build/marks/ozg_marks_ca.png,
# OpenZone_Games/gui/imagesets/ozg_marks.imageset and, given ImageToPAA,
# ozg_marks_ca.paa beside it, and
# OpenZone_Games/scripts/5_Mission/OpenZone_Games/OZG_MarkPlaces.c.
import io
import math
import os
import random
import subprocess
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import make_cards as cards  # noqa: E402

CARDS = os.path.join(REPO, "art", "cards")
ART = os.path.join(REPO, "art", "marks")
BUILD = os.path.join(REPO, "build", "marks")
SETS = os.path.join(REPO, "OpenZone_Games", "gui", "imagesets")
CODE = os.path.join(REPO, "OpenZone_Games", "scripts", "5_Mission", "OpenZone_Games", "OZG_MarkPlaces.c")
IMAGE_TO_PAA = r"E:\Programs\Steam\steamapps\common\DayZ Tools\Bin\ImageToPAA\ImageToPAA.exe"

SET = "ozg_marks"
TEXTURE = "OpenZone_Games/gui/imagesets/ozg_marks_ca.paa"
LANCZOS = Image.Resampling.LANCZOS

W, H = 200, 280                     # a card, px (tools/make_cards.py)
CX, CY = W / 2, H / 2
S = 4                               # drawn S times larger, then reduced
STYLES = ("classic", "stalker")
SIGNS = 99
RANKS = "23456789TJQKA"
SUITS = "shdc"
FACES = [r + u for u in SUITS for r in RANKS]

# The smudge: its corner, where the old pencil wrote (card pixels); the width
# of a stroke; the ten kinds of mark; its picture, of the card's pixels. The
# pencil's two pressures, an ink and the lead every smudge of it carries (the
# alpha summed over its pixels): light, the middle of what the old pencil's
# faces carried (90 to 202, 134 the median, read off its sheet of 2026-11-25);
# hard, what shows as plainly on the dark red of the classic back, held by eye
# against the light one on the stalkers' back at the owner's 3840 x 1600 (a
# pale pencil changed the classic back as much by the numbers and was lost in
# its cream lattice). The styles marked hard.
SMUDGE = (15, 24, 68, 34)
SMUDGE_WIDTH = 2.4
# No tick among them (the owner, 2026-12-03: "do not put a tick").
SMUDGE_MARKS = ("scribble", "cross", "loop", "wave", "zigzag", "hook", "dashes", "spiral", "arc", "squiggle")
SMUDGE_PX = 0.75
PENCILS = {"light": ((22, 12, 12, 150), 134.0), "hard": ((10, 4, 4, 230), 220.0)}
SMUDGE_HARD = ("classic",)
# The mock-up drew at a card's size, pixel by pixel, and Pillow counts a shape's last
# pixels in whole; drawn larger and reduced, a shape covers as much when it is this
# much larger all round, in card pixels (held against the mock-up's sheet, 2026-11-25).
GROW = 0.5
# The speck on a face (design §4.5): a dark ink, as the mock-up's dot; its radius
# (GROW comes on top); how far in from a card's edge its
# middle lies, on a line that runs round the corners; the least distance
# between two specks' middles. CORNER is a card's corner radius, as
# tools/make_cards.py draws it.
SPECK = (20, 10, 8, 230)
SPECK_R = 2.2
MARGIN = 6.0
SPECK_GAP = 6.5
CORNER = 13.0
# The label on a back its reader sees: its box on a card, px, and its picture,
# about as large as the window draws it (a fan's card is 58 units wide, the
# stock's 84). The plate inside it: LABEL_M left clear all round, for a turned
# picture's edge to be soft; a dark line, a gold edge, the pale ground. The
# rank and the suit are the cards' own (make_cards.py), the suit under the rank
# where the label stands upright with its card, beside it where the card lies
# on its side: either way the box on the card is the same narrow one, what a
# crowded fan leaves in sight.
LABEL = (5, 6, 62, 116)
LABEL_PX = (36, 68)
LABEL_M = 2.0
LABEL_LINE = 1.6
LABEL_EDGE = 3.4
LABEL_R = 9.0
LABEL_DARK = (30, 22, 14)
LABEL_GOLD = (232, 176, 44)
LABEL_PAPER = (252, 247, 233)
LABEL_RED = (200, 26, 40)
LABEL_BLACK = (24, 22, 24)
TALL_TOP, TALL_CAP = 12.0, 46.0     # rank over suit: the top of the rank, its capital height,
TALL_SUIT_Y, TALL_SUIT = 85.0, 36.0  # the suit's middle and its height
WIDE_CAP, WIDE_SUIT = 39.0, 35.0    # rank beside suit, with WIDE_GAP between them
WIDE_GAP = 7.0
RANK_MOST = 44.0                    # a rank is drawn no wider than this
# The pin on a face its reader sees: a gold ring round a dark dot, under the
# index, where no face of either style carries ink; on the trump, whose top end
# alone comes out from under the stock, in the other top corner.
PIN = (8, 103, 28, 28)
PIN_TOP = (164, 10, 28, 28)
PIN_PX = 24
PIN_RINGS = ((12.6, "dark"), (11.2, "gold"), (6.8, "dark"), (5.7, "paper"), (3.9, "dark"))
# What is ink on a face: a pixel this much darker than the paper round it (a
# median of MEDIAN px), or this much more coloured, in a patch OPEN px across
# at the least -- the dirt and the creases of a worn face are thinner, and
# are paper; a speck's middle keeps a square of CLEAR px round it free of ink.
INK_DARK = 28
INK_COLOUR = 45
MEDIAN = 21
OPEN = 3
CLEAR = 11


def s(*v):
    """Card pixels on the S sheet."""
    return [a * S for a in v]


def sheet(ink):
    """A clear sheet a card large, S times, of one ink."""
    return Image.new("RGBA", (W * S, H * S), ink[:3] + (0,))


def reduce(big, ink):
    """The S sheet brought to a card's size: its alpha resampled, its colour the ink
    everywhere, so that neither a resampling nor a texture filter that reaches past an
    edge finds black there."""
    out = Image.new("RGBA", (W, H), ink[:3] + (0,))
    out.putalpha(big.getchannel("A").resize((W, H), LANCZOS))
    return out


# ---------------------------------------------------------------- the reader's label and pin

def rank_mask(rank, cap):
    """A rank as the cards write it, its capitals `cap` card pixels high: a mask cards.S times
    larger, cut to its ink, and how far under its top the baseline is."""
    mask, base = cards.glyphs("10" if rank == "T" else rank, cap, track=-0.03)
    if mask.width > RANK_MOST * cards.S:
        mask = mask.resize((int(RANK_MOST * cards.S), mask.height), LANCZOS)
    return mask, base


def suit_mask(suit, size):
    """A suit `size` card pixels high, as the cards draw it: a mask cards.S times larger, cut
    to its ink."""
    n = int(size * cards.S * 1.4)
    im = Image.new("L", (n, n), 0)
    d = ImageDraw.Draw(im)
    for pts in cards.SHAPES[suit]:
        d.polygon([(n / 2 + x * size * cards.S, n / 2 + y * size * cards.S) for x, y in pts], fill=255)
    return im.crop(im.getbbox())


def label(face, quarter):
    """The label of a face for a card turned `quarter` quarters clockwise, as it lies in the
    CARD's frame: its words stand upright on the screen."""
    rank, suit = face[0], face[1]
    wide = quarter % 2 == 1
    w, h = (LABEL[3], LABEL[2]) if wide else (LABEL[2], LABEL[3])
    k = cards.S
    size = (w * k, h * k)

    def box(inset):
        return (inset * k, inset * k, (w - inset) * k - 1, (h - inset) * k - 1)

    rgb = Image.new("RGB", size, LABEL_DARK)
    d = ImageDraw.Draw(rgb)
    for inset, fill in ((LABEL_LINE, LABEL_GOLD), (LABEL_LINE + LABEL_EDGE, LABEL_PAPER)):
        d.rounded_rectangle(box(LABEL_M + inset), radius=(LABEL_R - inset) * k, fill=fill)
    alpha = Image.new("L", size, 0)
    ImageDraw.Draw(alpha).rounded_rectangle(box(LABEL_M), radius=LABEL_R * k, fill=255)

    ink = LABEL_RED if suit in "hd" else LABEL_BLACK
    if wide:
        (rm, base), sm = rank_mask(rank, WIDE_CAP), suit_mask(suit, WIDE_SUIT)
        x = (size[0] - rm.width - int(WIDE_GAP * k) - sm.width) // 2
        rgb.paste(ink, (x, int((h + WIDE_CAP) / 2 * k) - base), rm)
        rgb.paste(ink, (x + rm.width + int(WIDE_GAP * k), (size[1] - sm.height) // 2), sm)
    else:
        (rm, base), sm = rank_mask(rank, TALL_CAP), suit_mask(suit, TALL_SUIT)
        rgb.paste(ink, ((size[0] - rm.width) // 2, int((TALL_TOP + TALL_CAP) * k) - base), rm)
        rgb.paste(ink, ((size[0] - sm.width) // 2, int(TALL_SUIT_Y * k) - sm.height // 2), sm)
    out = rgb.convert("RGBA")
    out.putalpha(alpha)
    # PIL turns counter-clockwise, as the words must stand against a card turned clockwise.
    return out.rotate(90 * quarter, expand=True).resize(LABEL_PX, LANCZOS)


def pin():
    """The pin: rings of PIN_RINGS about the middle of its box."""
    n = PIN[2] * cards.S
    inks = {"dark": LABEL_DARK, "gold": LABEL_GOLD, "paper": LABEL_PAPER}

    def disc(image, r, fill):
        c = n / 2
        ImageDraw.Draw(image).ellipse((c - r * cards.S, c - r * cards.S, c + r * cards.S, c + r * cards.S), fill=fill)

    rgb = Image.new("RGB", (n, n), LABEL_DARK)
    for r, name in PIN_RINGS:
        disc(rgb, r, inks[name])
    alpha = Image.new("L", (n, n), 0)
    disc(alpha, PIN_RINGS[0][0], 255)
    out = rgb.convert("RGBA")
    out.putalpha(alpha)
    return out.resize((PIN_PX, PIN_PX), LANCZOS)


def laid(card, picture, box):
    """A card with a picture laid on it at a box, as the window lays it."""
    out = card.copy()
    out.alpha_composite(picture.resize((box[2], box[3]), LANCZOS), (box[0], box[1]))
    return out


def labels_sheet(faces):
    """Some labels three times larger: a column a face, a row a turn of the card."""
    w, h = LABEL_PX[0] * 3, LABEL_PX[1] * 3
    out = Image.new("RGB", (len(faces) * (w + 18) + 18, 4 * (h + 18) + 18), (70, 20, 30))
    for k, face in enumerate(faces):
        for q in range(4):
            big = label(face, q).resize((w, h), LANCZOS)
            out.paste(big, (18 + k * (w + 18), 18 + q * (h + 18)), big)
    return out


# ---------------------------------------------------------------- the smudges

def marks_of(kind, rng):
    """A pencil mark of a kind in a unit square (x and y from 0 to 1): its strokes, each a
    list of points."""
    if kind == "scribble":
        # a pencil tried on the card: a run of small loops, as a hand writes "llll"
        return [[(0.1 + 0.8 * u - 0.16 * math.sin(4 * math.pi * u), 0.5 - 0.42 * math.cos(4 * math.pi * u))
                 for u in (k / 40 for k in range(41))]]
    if kind == "cross":
        return [[(0.0, 0.0), (1.0, 1.0)], [(0.0, 1.0), (1.0, 0.0)]]
    if kind == "loop":
        return [[(0.5 + 0.5 * math.cos(a), 0.5 + 0.45 * math.sin(a))
                 for a in (2 * math.pi * 1.15 * k / 40 for k in range(41))]]
    if kind == "wave":
        return [[(k / 24, 0.5 + 0.4 * math.sin(3 * math.pi * k / 24)) for k in range(25)]]
    if kind == "zigzag":
        return [[(0.0, 0.15), (0.25, 0.85), (0.5, 0.15), (0.75, 0.85), (1.0, 0.15)]]
    if kind == "hook":
        return [[(0.25, 0.0), (0.25, 0.6)] + [(0.5 - 0.25 * math.cos(math.pi * k / 12),
                                              0.6 + 0.35 * math.sin(math.pi * k / 12)) for k in range(1, 13)]]
    if kind == "dashes":
        return [[(0.0, 0.3), (1.0, 0.1)], [(0.0, 0.9), (1.0, 0.7)]]
    if kind == "spiral":
        return [[(0.5 + (0.12 + 0.38 * k / 40) * math.cos(3 * math.pi * k / 40),
                  0.5 + (0.12 + 0.38 * k / 40) * math.sin(3 * math.pi * k / 40)) for k in range(41)]]
    if kind == "arc":
        return [[(0.5 - 0.5 * math.cos(math.pi * k / 16), 0.15 + 0.7 * math.sin(math.pi * k / 16)) for k in range(17)]]
    # a squiggle: a smooth line through five points of the sign's own lot
    knots = [(k / 4, rng.uniform(0.1, 0.9)) for k in range(5)]
    line = []
    for k in range(4):
        p0, p1, p2, p3 = knots[max(0, k - 1)], knots[k], knots[k + 1], knots[min(4, k + 2)]
        for j in range(8):
            u = j / 8
            line.append(tuple(0.5 * (2 * p1[i] + (p2[i] - p0[i]) * u + (2 * p0[i] - 5 * p1[i] + 4 * p2[i] - p3[i]) * u * u
                                     + (3 * p1[i] - p0[i] - 3 * p2[i] + p3[i]) * u * u * u) for i in (0, 1)))
    line.append(knots[4])
    return [line]


def length_of(strokes):
    return sum(math.hypot(b[0] - a[0], b[1] - a[1]) for st in strokes for a, b in zip(st, st[1:]))


def smudge_strokes(sign):
    """The strokes of a sign's smudge in card pixels: two marks side by side in the corner,
    each turned and moved by the sign's lot and as long as half the lead asks."""
    rng = random.Random("smudge:%d" % sign)
    first, second = divmod(sign - 1, len(SMUDGE_MARKS))
    x0, y0, w, h = SMUDGE
    out = []
    for half, kind in enumerate((SMUDGE_MARKS[first], SMUDGE_MARKS[second])):
        unit = marks_of(kind, rng)
        turn = math.radians(rng.uniform(-25, 25))
        c, s_ = math.cos(turn), math.sin(turn)
        unit = [[((x - 0.5) * c - (y - 0.5) * s_, (x - 0.5) * s_ + (y - 0.5) * c) for x, y in st] for st in unit]
        # as long as half the light pencil's lead asks at the nominal width, no larger than
        # its half of the corner
        ink, lead = PENCILS["light"]
        size = lead / (2 * SMUDGE_WIDTH * ink[3] / 255.0) / length_of(unit)
        xs = [x for st in unit for x, _ in st]
        ys = [y for st in unit for _, y in st]
        room = min((w / 2 - SMUDGE_WIDTH * 2) / (max(xs) - min(xs)), (h - SMUDGE_WIDTH * 2) / (max(ys) - min(ys)))
        size = min(size, room)
        cx = x0 + w * (0.25 + 0.5 * half) + rng.uniform(-2.5, 2.5)
        cy = y0 + h * 0.5 + rng.uniform(-2.5, 2.5)
        out += [[(cx + x * size, cy + y * size) for x, y in st] for st in unit]
    return out


_GRAIN = []


def grain():
    """The lead's grain over a sheet a card large, S times: the same every run (a fixed lot),
    so that the script makes the same pictures again."""
    if not _GRAIN:
        noise = Image.frombytes("L", (W * S, H * S), random.Random("smudge:grain").randbytes(W * S * H * S))
        _GRAIN.append(noise.filter(ImageFilter.GaussianBlur(1.2)).point(lambda v: min(255, 150 + v // 2)))
    return _GRAIN[0]


def draw_smudge(strokes, width, ink):
    """The strokes in a pencil's ink on a clear sheet a card large: round ends and joints,
    the lead a little grainy."""
    big = Image.new("L", (W * S, H * S), 0)
    d = ImageDraw.Draw(big)
    r = width * S / 2
    for st in strokes:
        d.line([(x * S, y * S) for x, y in st], fill=255, width=max(1, round(width * S)), joint="curve")
        for x, y in (st[0], st[-1]):
            d.ellipse((x * S - r, y * S - r, x * S + r, y * S + r), fill=255)
    big = ImageChops.multiply(big, grain())
    out = Image.new("RGBA", (W, H), ink[:3] + (0,))
    alpha = big.resize((W, H), LANCZOS).point(lambda v: v * ink[3] // 255)
    out.putalpha(alpha)
    return out


def lead_of(img):
    return sum(img.getchannel("A").getdata()) / 255.0


def smudge(sign, pencil):
    """A sign's smudge in a pencil (PENCILS) on a clear sheet a card large, its lead brought
    to the pencil's by the width of its strokes."""
    ink, want = PENCILS[pencil]
    strokes = smudge_strokes(sign)
    width = SMUDGE_WIDTH
    img = draw_smudge(strokes, width, ink)
    for _ in range(3):
        lead = lead_of(img)
        if abs(lead - want) <= want * 0.03:
            break
        width = max(1.4, min(3.6, width * want / lead))
        img = draw_smudge(strokes, width, ink)
    return img


def cut_pair(images):
    """Pictures cut to the box all of them cover, a pixel round it, and that box."""
    boxes = [im.getchannel("A").getbbox() for im in images]
    if not all(boxes):
        raise SystemExit("error: a smudge drew nothing")
    x0, y0 = max(0, min(b[0] for b in boxes) - 1), max(0, min(b[1] for b in boxes) - 1)
    x1, y1 = min(W, max(b[2] for b in boxes) + 1), min(H, max(b[3] for b in boxes) + 1)
    return [im.crop((x0, y0, x1, y1)) for im in images], (x0, y0, x1 - x0, y1 - y0)


def pencil_of(style):
    return "hard" if style in SMUDGE_HARD else "light"


def smudges_sheet(styles, pictures):
    """The ninety-nine on the top left corner of each back, in its pencil, at a card's
    size: ten a row, a block a style."""
    cw, ch, cols, gap = 100, 70, 10, 6
    rows = (SIGNS + cols - 1) // cols
    block = cols * (cw + gap) + gap
    out = Image.new("RGB", (len(styles) * (block + 20), rows * (ch + gap) + gap), (45, 45, 45))
    for b, style in enumerate(styles):
        back = Image.open(os.path.join(CARDS, style, "back.png")).convert("RGBA")
        for k, pic in enumerate(pictures[pencil_of(style)]):
            on = back.copy()
            on.alpha_composite(pic)
            corner = on.crop((0, 0, cw, ch))
            out.paste(corner, (b * (block + 20) + gap + (k % cols) * (cw + gap), gap + (k // cols) * (ch + gap)), corner)
    return out


def cut_out(img):
    """A picture cut to what it covers, a pixel round it, and that box (x, y, w, h)."""
    b = img.getchannel("A").getbbox()
    if not b:
        raise SystemExit("error: a mark drew nothing")
    x0, y0 = max(0, b[0] - 1), max(0, b[1] - 1)
    x1, y1 = min(W, b[2] + 1), min(H, b[3] + 1)
    return img.crop((x0, y0, x1, y1)), (x0, y0, x1 - x0, y1 - y0)


# ---------------------------------------------------------------- the specks

def face_names(style):
    """The faces a style has pictures of: art/cards/<style>/c_*.png, jokers too."""
    folder = os.path.join(CARDS, style)
    return sorted(n for n in os.listdir(folder) if n.startswith("c_") and n.endswith(".png"))


def inked(style):
    """Where any face of a style carries ink or a picture, at a card's size (255 inked,
    0 clear): each face read against the paper round every pixel, the darker or more
    coloured patches kept, all faces laid together. And how many faces there are."""
    out = None
    names = face_names(style)
    for name in names:
        rgb = Image.open(os.path.join(CARDS, style, name)).convert("RGB")
        if rgb.size != (W, H):
            raise SystemExit("error: %s/%s is %s, not %d x %d" % (style, name, rgb.size, W, H))
        lum = rgb.convert("L")
        paper = lum.filter(ImageFilter.MedianFilter(MEDIAN))
        dark = ImageChops.subtract(paper, lum).point(lambda v: 255 if v > INK_DARK else 0)
        r, g, b = rgb.split()
        colour = ImageChops.subtract(ImageChops.lighter(ImageChops.lighter(r, g), b),
                                     ImageChops.darker(ImageChops.darker(r, g), b))
        tinted = ImageChops.subtract(colour, colour.filter(ImageFilter.MedianFilter(MEDIAN)))
        ink = ImageChops.lighter(dark, tinted.point(lambda v: 255 if v > INK_COLOUR else 0))
        ink = ink.filter(ImageFilter.MinFilter(OPEN)).filter(ImageFilter.MaxFilter(OPEN))
        out = ink if out is None else ImageChops.lighter(out, ink)
    if out is None:
        raise SystemExit("error: no faces in " + os.path.join(CARDS, style))
    return out, len(names)


def margin_line():
    """The line a speck's middle may lie on: MARGIN in from a card's edge and round its
    corners, clockwise from the top left, a point about every half pixel."""
    pts = []
    r = CORNER - MARGIN

    def line(x0, y0, x1, y1):
        n = max(2, int(math.hypot(x1 - x0, y1 - y0) / 0.5))
        pts.extend((x0 + (x1 - x0) * k / n, y0 + (y1 - y0) * k / n) for k in range(n))

    def bend(cx, cy, a0):
        n = max(2, int(math.pi / 2 * r / 0.5))
        for k in range(n):
            a = math.radians(a0 + 90.0 * k / n)
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))

    line(CORNER, MARGIN, W - CORNER, MARGIN)
    bend(W - CORNER, CORNER, -90)
    line(W - MARGIN, CORNER, W - MARGIN, H - CORNER)
    bend(W - CORNER, H - CORNER, 0)
    line(W - CORNER, H - MARGIN, CORNER, H - MARGIN)
    bend(CORNER, H - CORNER, 90)
    line(MARGIN, H - CORNER, MARGIN, CORNER)
    bend(CORNER, CORNER, 180)
    return pts


def speck_places(style, ink):
    """Ninety-nine places for a speck on the faces of a style, spread evenly along the
    stretches of the margin line clear of every face's ink and SPECK_GAP apart at the
    least, then dealt to the signs by lot: element n - 1 is sign n's middle. And the
    spacing they were spread at."""
    near = ink.filter(ImageFilter.MaxFilter(CLEAR))
    path = margin_line()
    clear = [near.getpixel((min(W - 1, int(round(x))), min(H - 1, int(round(y))))) == 0 for x, y in path]
    length = 0.0
    for k in range(1, len(path)):
        if clear[k] and clear[k - 1]:
            length += math.hypot(path[k][0] - path[k - 1][0], path[k][1] - path[k - 1][1])
    spacing = length / SIGNS
    while spacing >= SPECK_GAP:
        chosen, run = [], spacing
        for k, (x, y) in enumerate(path):
            if k > 0 and clear[k] and clear[k - 1]:
                run += math.hypot(x - path[k - 1][0], y - path[k - 1][1])
            if not clear[k] or run < spacing:
                continue
            if all(math.hypot(x - cx, y - cy) >= SPECK_GAP for cx, cy in chosen):
                chosen.append((x, y))
                run = 0.0
        if len(chosen) >= SIGNS:
            chosen = chosen[:SIGNS]
            random.Random("%s:specks" % style).shuffle(chosen)
            return chosen, spacing
        spacing *= 0.98
    raise SystemExit("error: %s: the margin has room for fewer than %d specks" % (style, SIGNS))


def speck():
    """The speck as one picture cut out round it, and the box it was cut from on a card
    where the speck's middle is the card's middle."""
    big = sheet(SPECK)
    d = ImageDraw.Draw(big)
    g, r = GROW, SPECK_R
    d.ellipse(s(CX - r - g, CY - r * 0.9 - g, CX + r * 0.95 + g, CY + r + g), fill=SPECK)
    return cut_out(reduce(big, SPECK))


def speck_box(box, place):
    """The box of the speck's picture on a card, for a speck whose middle is `place`."""
    bx, by, bw, bh = box
    return bx + int(round(place[0] - CX)), by + int(round(place[1] - CY)), bw, bh


def specks_sheet(style, ink, places, pic, box):
    """The queen of spades of a style with all ninety-nine specks on her, and beside her
    where the faces of the style carry ink (grey) with the specks laid on it; both twice a
    card's size."""
    on = Image.open(os.path.join(CARDS, style, "c_Qs.png")).convert("RGBA")
    grey = Image.new("RGBA", (W, H), (255, 255, 255, 255))
    grey.paste((150, 150, 150, 255), None, ink)
    for place in places:
        x, y, _, _ = speck_box(box, place)
        on.alpha_composite(pic, (x, y))
        grey.alpha_composite(pic, (x, y))
    big_on = on.resize((2 * W, 2 * H), LANCZOS)
    out = Image.new("RGB", (4 * W + 30, 2 * H + 20), (45, 45, 45))
    out.paste(big_on, (10, 10), big_on)
    out.paste(grey.resize((2 * W, 2 * H), LANCZOS).convert("RGB"), (2 * W + 20, 10))
    return out


# ---------------------------------------------------------------- the sheets

def shelves(pieces, size, gap=4):
    """Pieces laid in shelves over a sheet, the tallest first, `gap` apart; None when they
    do not fit."""
    order = sorted(pieces, key=lambda n: (-pieces[n].height, n))
    x, y, row, spots = gap, gap, 0, {}
    for name in order:
        w, h = pieces[name].size
        if x + w + gap > size[0]:
            x, y, row = gap, y + row + gap, 0
        if y + h + gap > size[1]:
            return None
        spots[name] = (x, y)
        x, row = x + w + gap, max(row, h)
    return spots


def atlas(pieces):
    """The pieces on the smallest sheet of these that takes them, `gap` apart so that a
    smaller copy of the texture (a mip level) does not run one into another, each with a
    pixel of its own colour round it, clear."""
    for size in ((1024, 1024), (2048, 1024)):
        spots = shelves(pieces, size)
        if spots:
            break
    else:
        raise SystemExit("error: the marks do not fit a sheet of 2048 x 1024")
    out = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(out)
    for name in sorted(spots):
        x, y = spots[name]
        im = pieces[name]
        d.rectangle((x - 1, y - 1, x + im.width, y + im.height), fill=im.getpixel((0, 0))[:3] + (0,))
        out.paste(im, (x, y))
    return out, spots


def view_sheet(rows):
    """A row a style: the back, a noticed back, a read back, a noticed face, a read face; at
    their size and as small as a fan shows them, as the mock-up's sheet."""
    n = len(rows[0])
    out = Image.new("RGB", (n * 210 + n * 80, len(rows) * 300 - 10), (45, 45, 45))
    for r, shown in enumerate(rows):
        for k, im in enumerate(shown):
            out.paste(im, (k * 210, 5 + r * 300), im)
            small = im.resize((70, 98), LANCZOS)
            out.paste(small, (n * 210 + k * 80, 5 + r * 300), small)
    return out


def imageset(size, spots, pieces):
    lines = ["// GENERATED by tools/make_marks.py -- edit the script, not this file.",
             "ImageSetClass {", ' Name "%s"' % SET, " RefSize %d %d" % size, " Textures {",
             "  ImageSetTextureClass {", "   mpix 0", '   path "%s"' % TEXTURE, "  }", " }", " Images {"]
    for name in sorted(spots):
        x, y = spots[name]
        w, h = pieces[name].size
        lines += ["  ImageSetDefClass %s {" % name, '   Name "%s"' % name, "   Pos %d %d" % (x, y),
                  "   Size %d %d" % (w, h), "   Flags 0", "  }"]
    lines += [" }", " Groups {", " }", "}"]
    return "\n".join(lines) + "\n"


CODE_TOP = """// GENERATED by tools/make_marks.py -- edit the script, not this file.
//
// Where the game window draws a mark (card sharp's design §4.4, §4.5), in
// pixels of a 200 x 280 card: on a back, the box of each sign's smudge in
// set:ozg_marks, in the top left corner of every back -- the pencil pressed
// harder on a dark back (HardOn) -- and the box of a reader's
// label over that corner; on a face, the box of the speck each sign puts in its
// margin, by the style of the face, and the box of a reader's pin. A style with
// no specks here (another mod's deck) shows smudges, labels and pins, and no
// speck.
class OZG_MarkPlaces
{
    static const string IMAGESET = "ozg_marks";
    static const float CARD_W = 200;
    static const float CARD_H = 280;

    protected static ref map<string, ref array<int>> s_Boxes;

    // The box of the smudge of sign `sign` on a back of any style: the light
    // pencil's and the hard one's lie in one box; false: none is drawn.
    static bool SignBox(string style, int sign, out int x, out int y, out int w, out int h)
    {
        return BoxOf("n" + sign.ToString(), x, y, w, h);
    }

    // The box of the label a reader sees on a back, the same for every face.
    static bool LabelBox(out int x, out int y, out int w, out int h)
    {
        return BoxOf("label", x, y, w, h);
    }

    // The box of the pin a reader sees on a face; `trump`: on the trump, whose
    // top end alone comes out from under the stock.
    static bool PinBox(bool trump, out int x, out int y, out int w, out int h)
    {
        if (trump)
            return BoxOf("pin_top", x, y, w, h);
        return BoxOf("pin", x, y, w, h);
    }

    // The smudge of sign `sign` on a back of `style`, in the pencil of that back.
    static string SignImage(string style, int sign)
    {
        string name = "n" + sign.ToString();
        if (HardOn(style))
            name = "h" + name;
        return "set:" + IMAGESET + " image:" + name;
    }

    // Is a back of `style` dark, so that the pencil is pressed harder on it?
    static bool HardOn(string style)
    {
        return %HARD%;
    }

    // The label of `face` for a card turned `quarter` quarters clockwise (0 to
    // 3): its words stand upright on the screen.
    static string LabelImage(int quarter, string face)
    {
        string name = "r" + quarter.ToString();
        name = name + "_" + face;
        return "set:" + IMAGESET + " image:" + name;
    }

    static string PinImage()
    {
        return "set:" + IMAGESET + " image:pin";
    }

    // The box of the speck sign `sign` puts on a face of `style`; false:
    // none is drawn.
    static bool SpeckBox(string style, int sign, out int x, out int y, out int w, out int h)
    {
        return BoxOf(style + "_f" + sign.ToString(), x, y, w, h);
    }

    // The speck: one picture for every sign and every style.
    static string SpeckImage()
    {
        return "set:" + IMAGESET + " image:speck";
    }

    protected static bool BoxOf(string key, out int x, out int y, out int w, out int h)
    {
        if (!s_Boxes)
            FillBoxes();
        array<int> b;
        if (!s_Boxes.Find(key, b) || !b)
            return false;
        x = b[0];
        y = b[1];
        w = b[2];
        h = b[3];
        return true;
    }

    protected static void PutBox(string key, int x, int y, int w, int h)
    {
        array<int> b = new array<int>();
        b.Insert(x);
        b.Insert(y);
        b.Insert(w);
        b.Insert(h);
        s_Boxes.Set(key, b);
    }

    protected static void FillBoxes()
    {
        s_Boxes = new map<string, ref array<int>>();
"""

CODE_END = """    }
}
"""


def code(boxes):
    hard = " || ".join('style == "%s"' % st for st in SMUDGE_HARD) or "false"
    keys = ["label", "pin", "pin_top"]
    keys += ["n%d" % n for n in range(1, SIGNS + 1)]
    keys += ["%s_f%d" % (st, n) for st in STYLES for n in range(1, SIGNS + 1)]
    body = ['        PutBox("%s", %d, %d, %d, %d);' % ((k,) + tuple(boxes[k])) for k in keys]
    return CODE_TOP.replace("%HARD%", hard) + "\n".join(body) + "\n" + CODE_END


# ---------------------------------------------------------------- the run

def main():
    paa = IMAGE_TO_PAA
    if "--paa" in sys.argv:
        paa = sys.argv[sys.argv.index("--paa") + 1]
    if "--no-paa" in sys.argv or not os.path.isfile(paa):
        paa = None
    for folder in (ART, BUILD, SETS):
        os.makedirs(folder, exist_ok=True)

    pieces, boxes = {}, {}
    for face in FACES:
        for quarter in range(4):
            pieces["r%d_%s" % (quarter, face)] = label(face, quarter)
    pin_pic = pin()
    pieces["pin"] = pin_pic
    boxes["label"], boxes["pin"], boxes["pin_top"] = LABEL, PIN, PIN_TOP
    labels_sheet(("Kh", "Td", "As", "6c", "9s", "Qd", "Jc", "2h")).save(os.path.join(ART, "_labels.png"))

    smudged = {"light": [], "hard": []}
    leads = {"light": [], "hard": []}
    for sign in range(1, SIGNS + 1):
        pair = [smudge(sign, pencil) for pencil in ("light", "hard")]
        for pencil, full in zip(("light", "hard"), pair):
            smudged[pencil].append(full)
            leads[pencil].append(lead_of(full))
        (light, hard), boxes["n%d" % sign] = cut_pair(pair)
        for prefix, pic in (("n", light), ("hn", hard)):
            small = pic.resize((max(1, round(pic.width * SMUDGE_PX)), max(1, round(pic.height * SMUDGE_PX))), LANCZOS)
            pieces["%s%d" % (prefix, sign)] = small
    smudges_sheet(STYLES, smudged).save(os.path.join(ART, "_smudges.png"))
    for pencil in ("light", "hard"):
        print("smudges, %s pencil: %d, lead %.0f to %.0f (asked %.0f)"
              % (pencil, SIGNS, min(leads[pencil]), max(leads[pencil]), PENCILS[pencil][1]))

    speck_pic, speck_cut = speck()
    pieces["speck"] = speck_pic
    rows = []
    for style in STYLES:
        back = Image.open(os.path.join(CARDS, style, "back.png")).convert("RGBA")
        if back.size != (W, H):
            raise SystemExit("error: the %s back is %s, not %d x %d" % (style, back.size, W, H))
        noticed_back = back.copy()
        noticed_back.alpha_composite(smudged[pencil_of(style)][0])
        read = laid(back, label("Kh", 0), LABEL)
        ink, faces = inked(style)
        if ink.crop((PIN[0], PIN[1], PIN[0] + PIN[2], PIN[1] + PIN[3])).getbbox():
            raise SystemExit("error: %s: a face carries ink where the reader's pin goes" % style)
        specks, spacing = speck_places(style, ink)
        for sign, place in enumerate(specks, start=1):
            boxes["%s_f%d" % (style, sign)] = speck_box(speck_cut, place)
        specks_sheet(style, ink, specks, speck_pic, speck_cut).save(os.path.join(ART, "%s_specks.png" % style))
        noticed = Image.open(os.path.join(CARDS, style, "c_Kh.png")).convert("RGBA")
        x, y, _, _ = boxes["%s_f1" % style]
        noticed.alpha_composite(speck_pic, (x, y))
        known = laid(Image.open(os.path.join(CARDS, style, "c_Kh.png")).convert("RGBA"), pin_pic, PIN)
        rows.append([back, noticed_back, read, noticed, known])
        print("%s: %d specks round %d faces, %.1f px apart" % (style, SIGNS, faces, spacing))
    view_sheet(rows).save(os.path.join(ART, "_view.png"))

    sheet_img, spots = atlas(pieces)
    png = os.path.join(BUILD, SET + "_ca.png")
    sheet_img.save(png)
    with io.open(os.path.join(SETS, SET + ".imageset"), "w", encoding="utf-8", newline="\n") as f:
        f.write(imageset(sheet_img.size, spots, pieces))
    with io.open(CODE, "w", encoding="utf-8", newline="\n") as f:
        f.write(code(boxes))
    print("%s: %d pictures on %d x %d; OZG_MarkPlaces.c: %d boxes"
          % (SET, len(pieces), sheet_img.size[0], sheet_img.size[1], len(boxes)))
    if paa is None:
        print("no .paa made")
        return
    target = os.path.join(SETS, SET + "_ca.paa")
    if os.path.exists(target):
        os.remove(target)
    done = subprocess.run([paa, png, target], capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if done.returncode != 0 or not os.path.isfile(target):
        raise SystemExit("error: ImageToPAA failed: " + done.stdout + done.stderr)
    print("%s_ca.paa: %d KB" % (SET, os.path.getsize(target) // 1024))


if __name__ == "__main__":
    main()
