# Makes the sounds of the table (design §17) from numbers: a riffle shuffle, a
# deal's quick run, the trump turned up, a card laid on the table, a card slid
# over another, the table taken, a bout swept to the discards, cards drawn, the
# deck put down on the mat and picked up; and the sleights' (card sharp's design
# §6.1), quieter, each played on one client alone: a card slipped out of a
# pocket, swapped, tossed onto the discards, pushed into the deck, drawn out of
# it, cards set on top of it; and the boards' and the dice's (boards and dice
# design §15), as the design canvas's mockups make them: a piece set down, a
# piece taken, a piece crowned, check, dice thrown, a game over, the card
# sharp's kit at work; and the dice tables' own (the canvas's boards of 2026-11-27),
# played by the window with what it shows: the dice rattling in a can shaken, landing
# on the felt, a die slipped into a can. Each of these is shaped noise and a few damped
# tones, drawn with a fixed seed: the same files every run.
# The sounds of a deck shuffled in the hands (2026-12-26), played by the clip's own
# events, are cut out of a recording (art/sounds/SOURCES.md says whose).
#
# Usage: python -I tools/make_sounds.py [--ffmpeg <ffmpeg.exe>] [--root <dir>]
#
# Writes build/sounds/<name>.wav (16-bit mono, 44.1 kHz) and, through ffmpeg's
# libvorbis, OpenZone_Games/sounds/ozg_<name>.ogg; then
# OpenZone_Games/scripts/3_Game/OpenZone_Games/OZG_SoundIds.c (an id, a name, a
# sound set and a length a sound) and the text between the markers
# "// >>> generated: sounds" and "// <<< generated: sounds" in
# OpenZone_Games/config.cpp (CfgSoundShaders and CfgSoundSets). --root writes
# all of it under another folder of the same layout instead (a check).
import argparse
import hashlib
import io
import os
import subprocess
import wave

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
FFMPEG = r"E:\Programs\ffmpeg\bin\ffmpeg.exe"

SR = 44100          # samples a second
PEAK = 0.5          # every sound is brought to this peak, -6 dBFS: card sounds are quiet
TAIL_DB = -60.0     # a sound ends where it has fallen this far under its peak
RANGE = 15          # metres a sound carries: the design's number (§17), not the owner's

# The sounds in the order of their ids (OZG_SoundIds.c): the name, its part
# of the class names, the seed, the volume of its shader, what it is.
SOUNDS = [
    ("shuffle", "Shuffle", 1101, 0.45, "a riffle shuffle: riffled, bridged, squared"),
    ("deal", "Deal", 1102, 0.40, "a deal: a quick run of cards flicked onto the cloth"),
    ("trump", "Trump", 1103, 0.35, "the trump turned up"),
    ("lay", "Lay", 1104, 0.40, "a card laid on the table"),
    ("beat", "Beat", 1105, 0.40, "a card slid over another to beat it"),
    ("take", "Take", 1106, 0.40, "the table gathered into the defender's hand"),
    ("sweep", "Sweep", 1107, 0.40, "a bout swept off to the discards"),
    ("draw", "Draw", 1108, 0.35, "cards drawn from the stock"),
    ("putdown", "PutDown", 1109, 0.45, "the deck put down on the mat"),
    ("pickup", "PickUp", 1110, 0.40, "the deck picked up"),
    # The sleights (card sharp's design §6.1): heard by the one who does it
    # and by those who saw it, each on his own client, never through the place.
    ("slip", "Slip", 1111, 0.30, "a sleight: a card slipped out of a pocket into the hand"),
    ("swap", "Swap", 1112, 0.30, "a sleight: a card of the hand swapped for one from a pocket"),
    ("toss", "Toss", 1113, 0.30, "a sleight: a card tossed onto the discards"),
    ("deckin", "DeckIn", 1114, 0.30, "a sleight: a card pushed into the deck"),
    ("deckout", "DeckOut", 1115, 0.30, "a sleight: a card drawn out of the deck"),
    ("pick", "Pick", 1116, 0.30, "a sleight: cards set on top of the deck for the dealer"),
    # The boards and the dice (boards and dice design §15), the canvas's sounds: heard on
    # the place as the cards are; the kit's click on the one client that works it.
    ("piece", "Piece", 1117, 0.45, "a piece or a disc set down on the board"),
    ("capture", "Capture", 1118, 0.50, "a piece taken: set down, and the taken one knocked off"),
    ("crown", "Crown", 1119, 0.30, "a piece crowned: a pawn promoted, a man made a king"),
    ("check", "Check", 1120, 0.25, "check"),
    ("roll", "Roll", 1121, 0.45, "dice thrown: they rattle, land and settle"),
    ("over", "Over", 1122, 0.30, "a game over"),
    ("click", "Click", 1123, 0.25, "the card sharp's kit at work, heard by its owner alone"),
    # The dice tables (the canvas's boards of 2026-11-27): played by the window of a client
    # with what it shows -- the can shaken, the dice flying out -- in place of `roll`, which
    # the place carries to everybody near; a die slipped in on the clients that see it.
    ("rattle", "Rattle", 1124, 0.45, "dice rattling in a can shaken"),
    ("land", "Land", 1125, 0.45, "dice landing on the felt"),
    ("dieslip", "DieSlip", 1126, 0.30, "a sleight: a die slipped into a can"),
    # A deck shuffled in the hands for show: heard by everybody near, by the clip's own
    # events (config.cpp, the deck's AnimEvents), never through a number a thing carries.
    # Cut out of a recording, so without a seed.
    ("chopa", "ChopA", None, 0.50, "a pack of the deck drawn out and dropped onto the others in the hand"),
    ("chopb", "ChopB", None, 0.50, "the next one"),
    ("chopc", "ChopC", None, 0.50, "and the one after it"),
    ("square", "Square", None, 0.50, "the deck knocked square in the hands, twice"),
]

# The recording and the pieces of it: (from, where the pack lands, to), in its seconds.
# Of a sound's takes the game picks one each time, and packs one after another are given
# different sounds (config.cpp), so that no take is heard twice running.
RECORDING = "217502__vkproduktion__shuffling-cards-01.mp3"
CHOPS = {
    "chopa": ((0.470, 0.7885, 0.905), (1.961, 2.2145, 2.310)),
    "chopb": ((0.985, 1.2812, 1.385), (2.440, 2.6927, 2.800)),
    "chopc": ((1.492, 1.7702, 1.870), (3.285, 3.4287, 3.500)),
}
LEAD = 0.32         # in every take the pack lands so long after the beginning (make_hand_clips.py)
KNOCKS = ((3.515, 3.5236, 3.625, 0.62), (3.888, 3.8944, 4.010, 0.50))   # the last: how loud
KNOCKS_APART = 0.2  # seconds from the one to the other, as the clip's hands knock
RUMBLE = "highpass=f=120:p=2,highpass=f=120:p=2"    # what the microphone's stand picked up
STICKS_OUT = 11.4   # a click sharper than so many times a take's level is softened


# ---------------------------------------------------------------- what sounds are made of

def n_of(ms):
    """Samples in `ms` milliseconds."""
    return int(round(ms * SR / 1000.0))


def band(rng, n, lo, hi):
    """n samples of white noise kept between lo and hi Hz, each edge falling off
    over a third of an octave; scaled to a peak of 1."""
    size = max(n, 64)
    spec = np.fft.rfft(rng.standard_normal(size))
    octave = np.log2(np.maximum(np.fft.rfftfreq(size, 1.0 / SR), 1.0))
    rise = np.clip((octave - np.log2(lo)) / 0.33 + 1.0, 0.0, 1.0)
    fall = np.clip((np.log2(hi) - octave) / 0.33 + 1.0, 0.0, 1.0)
    shaped = np.fft.irfft(spec * rise * rise * fall * fall, size)[:n]
    return shaped / (np.max(np.abs(shaped)) + 1e-12)


def snap(rng, lo, hi, decay_ms):
    """An edge or a face meeting a card or the cloth: a burst of noise that
    starts at once and falls quickly."""
    n = n_of(decay_ms * 7)
    t = np.arange(n) * 1000.0 / SR
    start = np.minimum(t / 0.5, 1.0)
    return band(rng, n, lo, hi) * start * np.exp(-t / decay_ms)


def rub(rng, ms, lo, hi, top=0.4):
    """A card sliding: soft noise that swells to its top at `top` of the way and
    fades, a little uneven, as a hand is."""
    n = n_of(ms)
    x = np.linspace(0.0, 1.0, n)
    up = np.sin(0.5 * np.pi * np.minimum(x / top, 1.0))
    down = np.cos(0.5 * np.pi * np.clip((x - top) / (1.0 - top), 0.0, 1.0))
    k = max(1, n_of(6))
    wobble = np.convolve(rng.standard_normal(n), np.ones(k) / k, mode="same")
    wobble = 1.0 + 0.6 * wobble / (np.max(np.abs(wobble)) + 1e-12)
    return band(rng, n, lo, hi) * up * down * wobble


def knock(rng, hz, decay_ms):
    """Cards landing on cloth: a low, short knock and a breath of noise."""
    n = n_of(decay_ms * 6)
    t = np.arange(n) / SR
    tone = np.sin(2.0 * np.pi * hz * t) * np.exp(-t * 1000.0 / decay_ms)
    breath = band(rng, n, 120.0, 900.0) * np.exp(-t * 1000.0 / (decay_ms * 0.5))
    return 0.8 * tone + 0.35 * breath


def put(out, sound, at_ms, gain):
    """`sound` added into `out` from `at_ms` on."""
    i = n_of(at_ms)
    j = min(len(out), i + len(sound))
    if j > i:
        out[i:j] += gain * sound[:j - i]


def flick(rng, out, at, gain):
    """One card dealt: it leaves the hand with a short rub and lands on the
    cloth with a slap."""
    put(out, rub(rng, rng.uniform(38, 52), 2000, 7000, 0.3), at, 0.35 * gain)
    land = at + rng.uniform(40, 50)
    put(out, snap(rng, 700, 4200, rng.uniform(10, 15)), land, gain)
    put(out, knock(rng, rng.uniform(130, 170), 12), land, 0.25 * gain)


# ---------------------------------------------------------------- the sounds

def shuffle(rng):
    out = np.zeros(n_of(1500))
    # The riffle: the cards fall from both thumbs, slowly at either end and
    # quickly in the middle.
    at = 30.0
    while at < 860.0:
        x = (at - 30.0) / 830.0
        put(out, snap(rng, 2500, 9500, rng.uniform(3.5, 6.5)), at, rng.uniform(0.35, 0.8))
        at += (12.0 + 20.0 * (2.0 * x - 1.0) ** 2) * rng.uniform(0.85, 1.15)
    put(out, rub(rng, 830, 3000, 8000, 0.5), 30, 0.10)      # the air between the cards
    put(out, rub(rng, 210, 1500, 6000, 0.3), 880, 0.40)     # the bridge: the cards run together
    put(out, knock(rng, 150, 16), 1080, 0.55)               # squared on the cloth
    put(out, snap(rng, 1200, 6000, 8.0), 1081, 0.35)
    put(out, knock(rng, 175, 12), 1190, 0.35)               # and once more
    put(out, snap(rng, 1200, 6000, 6.0), 1191, 0.25)
    return out


def deal(rng):
    out = np.zeros(n_of(1300))
    at = 20.0
    for _ in range(10):
        flick(rng, out, at, rng.uniform(0.7, 1.0))
        at += rng.uniform(95, 120)
    return out


def trump(rng):
    out = np.zeros(n_of(400))
    put(out, rub(rng, 70, 2000, 8000, 0.6), 0, 0.35)        # slid out from under the stock
    put(out, snap(rng, 3000, 10000, 6.0), 75, 0.70)         # turned over: a crisp flick
    put(out, snap(rng, 800, 4500, 13.0), 150, 0.80)         # laid face up
    put(out, knock(rng, 160, 10), 150, 0.20)
    return out


def lay(rng):
    out = np.zeros(n_of(300))
    put(out, rub(rng, 55, 1500, 6000, 0.35), 0, 0.30)
    put(out, snap(rng, 600, 4000, 17.0), 55, 1.00)
    put(out, knock(rng, 140, 12), 55, 0.30)
    return out


def beat(rng):
    out = np.zeros(n_of(400))
    put(out, rub(rng, 150, 2500, 9500, 0.55), 0, 0.45)      # card on card: brighter and longer
    put(out, snap(rng, 1500, 7000, 9.0), 150, 0.55)         # it settles on the card beneath
    return out


def take(rng):
    out = np.zeros(n_of(650))
    for at in (0.0, 70.0, 150.0):                           # the cards drawn together
        put(out, rub(rng, rng.uniform(80, 110), 1500, 6000, 0.4), at, 0.40)
    put(out, knock(rng, 160, 14), 330, 0.45)                # squared in the hand
    put(out, snap(rng, 1200, 5000, 7.0), 331, 0.30)
    put(out, knock(rng, 185, 10), 410, 0.30)
    return out


def sweep(rng):
    out = np.zeros(n_of(650))
    put(out, rub(rng, 330, 800, 6000, 0.6), 0, 0.55)        # the pile pushed along the cloth
    put(out, knock(rng, 120, 18), 350, 0.45)                # dropped onto the heap
    put(out, snap(rng, 700, 3500, 12.0), 352, 0.35)
    return out


def draw(rng):
    out = np.zeros(n_of(500))
    for at in (0.0, 170.0):
        put(out, rub(rng, 65, 2000, 7000, 0.3), at, 0.35)   # slid off the top of the stock
        put(out, snap(rng, 1500, 6000, 6.0), at + 70, 0.30) # into the hand
    return out


def putdown(rng):
    out = np.zeros(n_of(400))
    put(out, knock(rng, 110, 22), 0, 0.85)                  # the deck on the mat
    put(out, snap(rng, 900, 4000, 10.0), 2, 0.30)
    put(out, rub(rng, 45, 1000, 5000, 0.2), 5, 0.25)        # its edges settle
    return out


def pickup(rng):
    out = np.zeros(n_of(400))
    put(out, rub(rng, 85, 1000, 5000, 0.3), 0, 0.35)        # lifted off the mat
    put(out, knock(rng, 170, 11), 160, 0.35)                # squared in the hand
    put(out, snap(rng, 1200, 5000, 6.0), 161, 0.25)
    put(out, knock(rng, 190, 9), 230, 0.25)
    return out


def slip(rng):
    out = np.zeros(n_of(450))
    put(out, rub(rng, 170, 400, 2500, 0.5), 0, 0.45)        # out of the pocket: cloth
    put(out, rub(rng, 90, 2000, 7000, 0.4), 150, 0.40)      # slid in among the cards
    put(out, snap(rng, 1800, 7000, 5.0), 245, 0.35)         # it joins the fan
    return out


def swap(rng):
    out = np.zeros(n_of(600))
    put(out, rub(rng, 90, 2000, 7000, 0.35), 0, 0.40)       # a card slid out of the fan
    put(out, rub(rng, 160, 400, 2500, 0.5), 80, 0.40)       # the pocket
    put(out, rub(rng, 90, 2000, 7000, 0.45), 230, 0.40)     # the other slid in
    put(out, snap(rng, 1800, 7000, 5.0), 325, 0.30)
    return out


def toss(rng):
    out = np.zeros(n_of(450))
    put(out, snap(rng, 3000, 10000, 4.0), 0, 0.45)          # flicked off the fingers
    put(out, rub(rng, 110, 2500, 8000, 0.3), 5, 0.20)       # through the air, a breath
    put(out, snap(rng, 900, 5000, 9.0), 120, 0.60)          # onto the heap
    put(out, knock(rng, 150, 8), 120, 0.15)
    return out


def deckin(rng):
    out = np.zeros(n_of(450))
    put(out, rub(rng, 170, 1500, 6500, 0.7), 0, 0.45)       # pushed along the deck's edge
    put(out, knock(rng, 165, 10), 175, 0.40)                # home among the others
    put(out, snap(rng, 1200, 5500, 6.0), 176, 0.30)
    return out


def deckout(rng):
    out = np.zeros(n_of(500))
    put(out, snap(rng, 2500, 9000, 3.5), 0, 0.30)           # caught by a fingernail
    put(out, rub(rng, 150, 2000, 8000, 0.3), 10, 0.45)      # drawn out of the deck
    put(out, rub(rng, 140, 400, 2500, 0.5), 170, 0.35)      # into the pocket
    return out


def pick(rng):
    out = np.zeros(n_of(550))
    for at in (0.0, 120.0):                                 # cards set on top, one, two
        put(out, rub(rng, 80, 2000, 7000, 0.35), at, 0.35)
        put(out, snap(rng, 1500, 6500, 5.0), at + 85, 0.30)
    put(out, knock(rng, 170, 11), 300, 0.35)                # the deck squared
    put(out, snap(rng, 1200, 5000, 6.0), 301, 0.25)
    return out


# ---------------------------------------------------------------- boards and dice
#
# The boards' and the dice's sounds (boards and dice design §15): the design canvas's
# mockups make them in the browser out of two things, and so do these, number for number.
# hit: white noise falling as (1 - t)^3 through the browser's band-pass (a BiquadFilter,
# RBJ's band-pass of constant 0 dB peak), left ringing after the noise ends; tone: an
# oscillator whose gain rises from 0.0001 to its top in 10 ms and falls back to 0.0001 by
# its length, exponentially, as the browser's exponentialRampToValueAtTime does.

def biquad_band(x, f, q):
    w0 = 2.0 * np.pi * f / SR
    alpha = np.sin(w0) / (2.0 * q)
    a0 = 1.0 + alpha
    b0, b2 = alpha / a0, -alpha / a0
    a1, a2 = -2.0 * np.cos(w0) / a0, (1.0 - alpha) / a0
    y = np.zeros_like(x)
    x1 = x2 = y1 = y2 = 0.0
    for i in range(len(x)):
        v = b0 * x[i] + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1 = x1, x[i]
        y2, y1 = y1, v
        y[i] = v
    return y


def hit(rng, out, at, f, q, gain, length):
    n = max(1, int(SR * length))
    burst = rng.uniform(-1.0, 1.0, n) * (1.0 - np.arange(n) / n) ** 3
    ring = np.concatenate([burst, np.zeros(n_of(40))])
    put(out, biquad_band(ring, f, q), at * 1000.0, gain)


def tone(out, at, f, length, gain, kind="sine"):
    n = n_of((length + 0.03) * 1000.0)
    t = np.arange(n) / SR
    wave_ = np.zeros(n)
    if kind == "sine":
        wave_ = np.sin(2.0 * np.pi * f * t)
    else:
        # band-limited, as the browser's oscillator is: the odd harmonics under Nyquist
        k = 1
        while k * f < SR / 2.0:
            if kind == "square":
                wave_ += np.sin(2.0 * np.pi * k * f * t) / k
            else:
                sign = 1.0 if (k // 2) % 2 == 0 else -1.0
                wave_ += sign * np.sin(2.0 * np.pi * k * f * t) / (k * k)
            k += 2
        wave_ *= (4.0 / np.pi) if kind == "square" else (8.0 / np.pi ** 2)
    low = 0.0001
    rise = 0.01
    env = np.zeros(n)
    up = t < rise
    env[up] = low * (gain / low) ** (t[up] / rise)
    down = (t >= rise) & (t < length)
    env[down] = gain * (low / gain) ** ((t[down] - rise) / (length - rise))
    put(out, wave_ * env, at * 1000.0, 1.0)


def piece(rng):
    out = np.zeros(n_of(200))
    hit(rng, out, 0.0, 1400, 1.6, 0.9, 0.05)
    tone(out, 0.0, 170, 0.07, 0.25)
    return out


def capture(rng):
    out = np.zeros(n_of(300))
    hit(rng, out, 0.0, 1500, 1.6, 0.9, 0.05)
    tone(out, 0.0, 170, 0.07, 0.25)
    hit(rng, out, 0.09, 1100, 1.4, 1.0, 0.07)
    tone(out, 0.09, 130, 0.09, 0.3)
    return out


def crown(rng):
    out = np.zeros(n_of(500))
    tone(out, 0.05, 660, 0.16, 0.18, "triangle")
    tone(out, 0.17, 990, 0.26, 0.16, "triangle")
    return out


def check(rng):
    out = np.zeros(n_of(320))
    tone(out, 0.0, 520, 0.11, 0.1, "square")
    tone(out, 0.14, 520, 0.11, 0.08, "square")
    return out


def roll(rng):
    out = np.zeros(n_of(900))
    t = 0.0
    for k in range(9):
        hit(rng, out, t, 2200 + rng.uniform() * 1800, 3, 0.55, 0.025)
        t += 0.035 + k * 0.006
    hit(rng, out, t + 0.02, 1300, 1.5, 0.9, 0.05)
    tone(out, t + 0.02, 150, 0.08, 0.25)
    hit(rng, out, t + 0.11, 1600, 1.8, 0.5, 0.04)
    return out


def over(rng):
    out = np.zeros(n_of(800))
    tone(out, 0.0, 523, 0.18, 0.14, "triangle")
    tone(out, 0.15, 659, 0.18, 0.14, "triangle")
    tone(out, 0.3, 784, 0.34, 0.14, "triangle")
    return out


def click(rng):
    out = np.zeros(n_of(100))
    hit(rng, out, 0.0, 3000, 2, 0.35, 0.015)
    return out


def rattle(rng):
    out = np.zeros(n_of(1000))
    t = 0.0
    for _k in range(13):
        hit(rng, out, t, 2600 + rng.uniform() * 2200, 4, 0.5, 0.03)
        tone(out, t, 900 + rng.uniform() * 500, 0.03, 0.05, "triangle")
        t += 0.036 + rng.uniform() * 0.02
    return out


def land(rng):
    out = np.zeros(n_of(400))
    hit(rng, out, 0.0, 1300, 1.5, 0.9, 0.05)
    tone(out, 0.0, 150, 0.08, 0.25)
    hit(rng, out, 0.09, 1600, 1.8, 0.6, 0.04)
    hit(rng, out, 0.17, 1900, 2, 0.35, 0.03)
    return out


def dieslip(rng):
    # the canvas sounds it 0.38 s after the die leaves the hand, as it gets to the can:
    # the window waits that long itself (OZG_GameMenuCans.c), the sound has no lead
    out = np.zeros(n_of(200))
    hit(rng, out, 0.0, 2400, 3, 0.45, 0.03)
    tone(out, 0.0, 1100, 0.04, 0.05, "triangle")
    return out


MAKERS = {"shuffle": shuffle, "deal": deal, "trump": trump, "lay": lay, "beat": beat,
          "take": take, "sweep": sweep, "draw": draw, "putdown": putdown, "pickup": pickup,
          "slip": slip, "swap": swap, "toss": toss, "deckin": deckin, "deckout": deckout,
          "pick": pick, "piece": piece, "capture": capture, "crown": crown, "check": check,
          "roll": roll, "over": over, "click": click, "rattle": rattle, "land": land,
          "dieslip": dieslip}


def takes(name):
    """The files of a sound, without folder and ending: one, or its takes."""
    return ["ozg_" + name] + ["ozg_%s%d" % (name, i) for i in range(2, len(CHOPS.get(name, ())) + 1)]


# ---------------------------------------------------------------- out of a recording

def through(ffmpeg, filters, path=None, x=None):
    """A file, or samples, through ffmpeg's filters: mono samples."""
    source = ["-i", path] if path else ["-f", "f32le", "-ar", str(SR), "-ac", "1", "-i", "-"]
    out = subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", *source, "-af", filters,
                          "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"],
                         input=None if path else x.astype("<f4").tobytes(),
                         stdout=subprocess.PIPE, check=True).stdout
    return np.frombuffer(out, "<f4").astype(float)


def piece_of(x, start, end, rise_ms, fall_ms):
    """A piece of the recording with its edges faded."""
    y = x[n_of(start * 1000.0):n_of(end * 1000.0)].copy()
    a, b = n_of(rise_ms), n_of(fall_ms)
    y[:a] *= np.sin(np.linspace(0.0, 0.5 * np.pi, a)) ** 2
    y[-b:] *= np.cos(np.linspace(0.0, 0.5 * np.pi, b)) ** 2
    return y


def level(x, ms):
    """How loud x is where it is loudest: the greatest RMS of so many milliseconds."""
    n = n_of(ms)
    return max(np.sqrt(np.mean(x[i:i + n] ** 2)) for i in range(0, max(1, len(x) - n), 441))


def recorded(ffmpeg, path):
    """{file: samples} of the shuffle in the hands. The takes are brought near one another
    (to 1.5 dB of their middle), a pack lands at LEAD in each, the sharpest clicks are
    softened, and all of them are written at one gain, the loudest at PEAK."""
    x = through(ffmpeg, RUMBLE, path=path)
    cuts, loud = {}, {}
    for name, pieces in CHOPS.items():
        for take, (start, lands, end) in zip(takes(name), pieces):
            y = piece_of(x, start, end, 6.0, 45.0)
            loud[take] = level(y, 60.0)
            cuts[take] = np.concatenate([np.zeros(n_of((LEAD - (lands - start)) * 1000.0)), y])
    middle = np.exp(np.mean(np.log(list(loud.values()))))
    for take, value in loud.items():
        cuts[take] *= np.clip(value / middle, 10.0 ** (-1.5 / 20.0), 10.0 ** (1.5 / 20.0)) * middle / value
    square = np.zeros(n_of(400))
    first = KNOCKS[0][1] - KNOCKS[0][0]
    for i, (start, hits, end, gain) in enumerate(KNOCKS):
        y = piece_of(x, start, end, 3.0, 50.0)
        put(square, y, (first + i * KNOCKS_APART - (hits - start)) * 1000.0, gain * middle / level(y, 30.0))
    cuts["ozg_square"] = square
    # ffmpeg's limiter: 1.5 ms ahead of a click, 45 ms back after it
    soft = "alimiter=limit=0.5:attack=1.5:release=45:level=disabled:latency=1"
    for take, y in cuts.items():
        y = np.concatenate([y * 0.5 / (STICKS_OUT * middle), np.zeros(n_of(100))])
        cuts[take] = through(ffmpeg, soft, x=y)[:len(y)]
    top = max(np.max(np.abs(y)) for y in cuts.values())
    return {take: ended(y * PEAK / top) for take, y in cuts.items()}


def finish(x):
    """Brought to PEAK and ended: what is written."""
    return ended(x / (np.max(np.abs(x)) + 1e-12) * PEAK)


def ended(x):
    """Ended where it falls under TAIL_DB (and 20 ms more), the last 10 ms faded out."""
    floor = PEAK * 10.0 ** (TAIL_DB / 20.0)
    loud = np.nonzero(np.abs(x) > floor)[0]
    end = len(x)
    if len(loud):
        end = min(len(x), int(loud[-1]) + n_of(20))
    x = x[:end].copy()
    fade = min(len(x), n_of(10))
    x[len(x) - fade:] *= np.linspace(1.0, 0.0, fade)
    return x


# ---------------------------------------------------------------- files

def write_wav(path, x):
    data = np.clip(np.round(x * 32767.0), -32768, 32767).astype("<i2").tobytes()
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data)


def encode(ffmpeg, wav_path, ogg_path):
    """Ogg Vorbis through libvorbis, quality 4, with nothing in the file that
    changes from run to run (no encoder version, no random stream number)."""
    subprocess.run([ffmpeg, "-hide_banner", "-loglevel", "error", "-y", "-i", wav_path,
                    "-map_metadata", "-1", "-c:a", "libvorbis", "-q:a", "4",
                    "-fflags", "+bitexact", "-flags:a", "+bitexact", ogg_path], check=True)


def read(path):
    raw = io.open(path, "rb").read()
    bom = raw.startswith(b"\xef\xbb\xbf")
    text = raw.decode("utf-8-sig")
    crlf = "\r\n" in text
    return text.replace("\r\n", "\n"), bom, crlf


def write(path, text, bom, crlf):
    if crlf:
        text = text.replace("\n", "\r\n")
    data = text.encode("utf-8")
    if bom:
        data = b"\xef\xbb\xbf" + data
    io.open(path, "wb").write(data)


def between(text, opener, closer, lines):
    i = text.index(opener)
    j = text.index(closer)
    i = text.index("\n", i) + 1
    j = text.rindex("\n", 0, j) + 1
    return text[:i] + "\n".join(lines) + "\n" + text[j:]


def config_lines():
    lines = ["class CfgSoundShaders", "{", "    class baseCharacter_SoundShader;"]
    for name, part, _seed, volume, _what in SOUNDS:
        lines += ["    class OZG_%s_SoundShader: baseCharacter_SoundShader" % part,
                  "    {",
                  "        samples[] = {%s};" % ", ".join(
                      '{"OpenZone_Games\\sounds\\%s", 1}' % take for take in takes(name)),
                  "        volume = %.2f;" % volume,
                  "        range = %d;" % RANGE,
                  "    };"]
    lines += ["};", "class CfgSoundSets", "{", "    class baseCharacter_SoundSet;"]
    for _name, part, _seed, _volume, _what in SOUNDS:
        lines += ["    class OZG_%s_SoundSet: baseCharacter_SoundSet" % part,
                  "    {",
                  '        soundShaders[] = {"OZG_%s_SoundShader"};' % part,
                  "    };"]
    lines.append("};")
    return lines


def ids_code(lengths):
    out = ["// GENERATED by tools/make_sounds.py -- edit the script, not this file.",
           "//",
           "// The sounds of the table (design §17), an id each: what a game hears",
           "// (OZG_Game.HearSound), what a place's number carries (OZG_Sounds.PackLot)",
           "// and what a client plays (OZG_Sounds.PlayLocal). Beside each id its name,",
           "// its sound set in config.cpp and its length in milliseconds.",
           "class OZG_SoundIds",
           "{"]
    for i, (name, _part, _seed, _volume, what) in enumerate(SOUNDS, 1):
        out.append("    static const int %s = %d;    // %s" % (name.upper(), i, what))
    out.append("    static const int LAST = %d;" % len(SOUNDS))
    out.append("")
    out.append("    // Beside every id from 0 (none): its name, its set and its length.")
    out.append("    static void Fill(array<string> names, array<string> sets, array<int> lengths)")
    out.append("    {")
    out.append('        names.Insert("");')
    out.append('        sets.Insert("");')
    out.append("        lengths.Insert(0);")
    for (name, part, _seed, _volume, _what), ms in zip(SOUNDS, lengths):
        out.append('        names.Insert("%s");' % name)
        out.append('        sets.Insert("OZG_%s_SoundSet");' % part)
        out.append("        lengths.Insert(%d);" % ms)
    out.append("    }")
    out.append("}")
    return "\n".join(out) + "\n"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ffmpeg", default=FFMPEG)
    parser.add_argument("--root", default=REPO)
    args = parser.parse_args()
    root = os.path.abspath(args.root)
    wavs = os.path.join(root, "build", "sounds")
    oggs = os.path.join(root, "OpenZone_Games", "sounds")
    code = os.path.join(root, "OpenZone_Games", "scripts", "3_Game", "OpenZone_Games", "OZG_SoundIds.c")
    config = os.path.join(root, "OpenZone_Games", "config.cpp")
    for folder in (wavs, oggs, os.path.dirname(code)):
        os.makedirs(folder, exist_ok=True)

    cuts = recorded(args.ffmpeg, os.path.join(REPO, "art", "sounds", RECORDING))
    lengths = []
    for name, _part, seed, _volume, _what in SOUNDS:
        longest = 0
        for take in takes(name):
            x = cuts[take] if take in cuts else finish(MAKERS[name](np.random.RandomState(seed)))
            wav_path = os.path.join(wavs, take[len("ozg_"):] + ".wav")
            ogg_path = os.path.join(oggs, take + ".ogg")
            write_wav(wav_path, x)
            encode(args.ffmpeg, wav_path, ogg_path)
            ms = int(round(len(x) * 1000.0 / SR))
            longest = max(longest, ms)
            digest = hashlib.sha256(io.open(ogg_path, "rb").read()).hexdigest()[:12]
            print("%-8s %5d ms  ogg %6d B  %s" % (take[len("ozg_"):], ms, os.path.getsize(ogg_path), digest))
        lengths.append(longest)

    with io.open(code, "w", encoding="utf-8", newline="\n") as f:
        f.write(ids_code(lengths))
    text, bom, crlf = read(config)
    text = between(text, "// >>> generated: sounds", "// <<< generated: sounds", config_lines())
    write(config, text, bom, crlf)
    print("%d sounds, %d ms in all; OZG_SoundIds.c and config.cpp written" % (len(SOUNDS), sum(lengths)))


if __name__ == "__main__":
    main()
