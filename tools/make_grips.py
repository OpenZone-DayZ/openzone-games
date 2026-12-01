"""Grips of our own (OpenZone_Games/anims/grips/*.anm): a game grip's hand with our thing in it.

A grip clip (the game's ik/gear/*.anm) keys the hand and its fingers, RightHandOrigin and
RightHand_Dummy. The game holds the hand at  hand(body clip) * inverse(RightHandOrigin)
and the held thing at that hand times the dummy's key; the model is drawn with its X along
the dummy's X, its Y along the dummy's Z and its Z along the dummy's -Y (measured on the
stand, 2026-11-30; the dayz-modding skill, references/anm-format.md). A grip of our own is
a game grip whose RightHand_Dummy key says where OUR model sits; the fingers stay the
game's.

    ozg_grip_board   the folded board hung beside the thigh by its long top edge, the
                     fingers (the game's Chainmail grip: nearly straight) on its outer face.
                     It is placed against the body's hand, so it hangs plumb along the walk
                     whatever RightHandOrigin the grip lending the fingers has
    ozg_grip_die     a die between the last joints of the thumb and the index finger (the
                     game's thermometer grip pinches), held by its middle
    ozg_grip_piece   a chess piece or a disc in the same pinch, standing in it as the game's
                     thermometer stands, its base under the fingers, its front (+Z) to the
                     eyes while the hand is raised
    ozg_grip_figure  a stalker figurine (its front is -Z) the same, turned half round
    ozg_grip_rest   nothing: the empty hand of the invisible item that gives a squatting
                     player with no fan our squat, its fingers the empty-handed idle's

The can of dice needs none: the game's food_can grip holds it as it holds a can of beans
(seen side by side on the stand). The deck, a card and the card sharp's kit borrow the
game's grips as they are, and the fan has an animation set of its own (OZG_Hand.c).

The hand's frame (the RightHand bone): the fingers along -X, the palm looks along +Z, from
the index finger to the little one along +Y. With the arm hanging in the one-handed idle
that is: fingers down, palm towards the thigh, the index finger forward.

Needs the codec of the `dayz` MCP (dayz-agentic-modding-mcp, assets/anm.py and
assets/skeleton.py): run it with that project's Python. The game is read where it is
installed (machine.game of dayz-mcp.local.toml, or --game); nothing of it is copied.

    <mcp>/.venv/Scripts/python.exe tools/make_grips.py [--only name,..] [--out DIR]
"""
from __future__ import annotations

import argparse
import math
import os
import re
import sys

try:
    from dayz_mcp.assets import anm
    from dayz_mcp.assets import skeleton as sk
except ImportError:  # pragma: no cover - said plainly instead of a traceback
    sys.exit("make_grips: the dayz MCP's package is not importable -- run this with the "
             "dayz-agentic-modding-mcp project's Python, or put its src folder on PYTHONPATH")

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
OUT = os.path.join(REPO, "OpenZone_Games", "anims", "grips")

FINGERS = ("RightHandThumb", "RightHandIndex", "RightHandMiddle", "RightHandRing", "RightHandPinky")
AXES = {"+X": (1, 0, 0), "-X": (-1, 0, 0), "+Y": (0, 1, 0), "-Y": (0, -1, 0), "+Z": (0, 0, 1), "-Z": (0, 0, -1)}

# The models' boxes (models/README.md), in their own axes: lo x y z, hi x y z.
BOARD_BOX = ((-0.16, 0.0, -0.08), (0.16, 0.05, 0.08))
DIE_BOX = ((-0.008, 0.0, -0.008), (0.008, 0.016, 0.008))
KING_BOX = ((-0.013, 0.0, -0.013), (0.013, 0.059, 0.013))

FAN_BOX = ((-0.074, -0.03, -0.0022), (0.074, 0.082, 0.0022))

# name: how it is made
#   base   the game grip that lends the hand
#   axes   where the model's X, Y, Z point, in the hand's frame
#   turn   "base": the model turned as the base grip turns its own thing, then `spin`
#          degrees about the model's up
#   board  (pos) the model's origin against the BODY's hand
#   pinch  (lift) the model's origin `lift` behind the pinch, against its up
#   fan    (pivot, tilt, lean) the fan's pivot against the hand as held; its faces look
#          out of the palm, its cards rise along the fingers turned `tilt` degrees towards
#          the little finger, their tops leant `lean` degrees out of the palm
GRIPS = {
    # the fan in a hand made here (the owner, 2026-11-30: "make your own" and two
    # photographs of a booklet held up to be read): pinched between the thumb's pad and
    # the side of the index finger, standing across the palm with its faces towards the
    # thumb, the middle, ring and little fingers closed in a fist under it. The palm then
    # looks to the side while the faces look at the eyes, and the wrist stays straight.
    # The base grip lends the wrist, the hand's origin and the thumb's root to start from.
    "ozg_grip_fan": dict(base="candycane", side=dict(
        fingers={"Index": (12.0, 18.0, 10.0), "Middle": (62.0, 100.0, 45.0),
                 "Ring": (64.0, 100.0, 50.0), "Pinky": (66.0, 95.0, 50.0)},
        along=0.55, spread=12.0, finger=0.009, pad=0.007, thumb_z=0.004, alpha=-20.0, drop=0.010), box=FAN_BOX),
    # the board's long side from the index finger to the little one, its thickness
    # towards the thigh, its width down the fingers: the top edge at the knuckles, the
    # outer face 26 mm behind the palm's bone line, where the fingers' pads lie on it
    "ozg_grip_board": dict(base="Chainmail", axes=("+Y", "+Z", "+X"), board=(-0.165, 0.0, -0.026), box=BOARD_BOX),
    # the die's up along the fingers, its middle in the pinch
    "ozg_grip_die": dict(base="thermometer", axes=("+Y", "-X", "+Z"), pinch=0.008, box=DIE_BOX),
    # a piece standing in the pinch as the game's thermometer stands in it, its base 18 mm
    # under the fingers (the owner, 2026-12-01: the piece was held "bottom towards
    # himself", and the bottom should look at the ground). Measured offline on the
    # one-handed idles: with the hand raised before the eyes the piece stands within 16
    # degrees of plumb, its front (+Z, the classic set's) to the eyes; with the arm
    # hanging, standing or squatting, it lies forward, as the game's can, apple and
    # thermometer do. Spun 150 degrees about its up from the thermometer's turn: the front
    # to the eyes (330 for the stalker figurines, whose front is -Z).
    "ozg_grip_piece": dict(base="thermometer", turn="base", spin=150.0, pinch=0.018, box=KING_BOX),
    "ozg_grip_figure": dict(base="thermometer", turn="base", spin=330.0, pinch=0.018, box=KING_BOX),
    # nothing held: the invisible OZG_Rest that gives a squatting player with no fan our
    # squat (OZG_Hand.c). The fingers are the empty-handed standing idle's, the clip's own
    # (make_fan_clips.py, ozg_rest_squat), so the hand hangs open whichever of the two the
    # game draws them from; the dummy stays the base grip's
    "ozg_grip_rest": dict(base="GPSReciever", relaxed="moves/unarmed/p_erc_idle.anm"),
}


def quat_from_cols(x, y, z):
    m00, m10, m20 = x
    m01, m11, m21 = y
    m02, m12, m22 = z
    tr = m00 + m11 + m22
    if tr > 0:
        s = math.sqrt(tr + 1.0) * 2
        return sk.qnorm(((m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25 * s))
    if m00 > m11 and m00 > m22:
        s = math.sqrt(1.0 + m00 - m11 - m22) * 2
        return sk.qnorm((0.25 * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s))
    if m11 > m22:
        s = math.sqrt(1.0 + m11 - m00 - m22) * 2
        return sk.qnorm(((m01 + m10) / s, 0.25 * s, (m12 + m21) / s, (m02 - m20) / s))
    s = math.sqrt(1.0 + m22 - m00 - m11) * 2
    return sk.qnorm(((m02 + m20) / s, (m12 + m21) / s, 0.25 * s, (m10 - m01) / s))


def dummy_turn(axes):
    """The dummy's rotation that draws the model's X, Y, Z along `axes`: the dummy's X is
    the model's X, its Y the model's -Z, its Z the model's Y."""
    dx, dy, dz = (AXES[a] for a in axes)
    return quat_from_cols(dx, tuple(-v for v in dz), dy)


def fan_turn(tilt, lean):
    """The dummy's rotation for the fan: faces out of the palm (+Z), up along the fingers
    (-X) turned `tilt` towards the little finger (+Y), the top leant `lean` out of the palm."""
    t, l = math.radians(tilt), math.radians(lean)
    up0 = (-math.cos(t), math.sin(t), 0.0)
    up = tuple(math.cos(l) * a + math.sin(l) * b for a, b in zip(up0, (0.0, 0.0, 1.0)))
    back = tuple(math.cos(l) * a + math.sin(l) * b for a, b in zip((0.0, 0.0, -1.0), up0))
    x = (up[1] * back[2] - up[2] * back[1], up[2] * back[0] - up[0] * back[2], up[0] * back[1] - up[1] * back[0])
    return quat_from_cols(x, tuple(-c for c in back), up)


def model_axes(q):
    return (sk.qrot(q, (1, 0, 0)), sk.qrot(q, (0, 0, 1)), tuple(-v for v in sk.qrot(q, (0, 1, 0))))


def key(clip, bone):
    s = clip.bone(bone).sample(0)
    return (tuple(s["t"]), tuple(s["r"]))


def hand_points(skel, grip):
    """Every finger joint against the hand as held (the hand at the origin)."""
    local = sk.local_pose(skel, None, 0)
    for b in grip.bones:
        if b.name.startswith(FINGERS):
            s = b.sample(0)
            t, q = local[b.name]
            local[b.name] = (tuple(s["t"]) if s["t"] else t, tuple(s["r"]) if s["r"] else q)
    out = {"RightHand": ((0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0))}
    for i, n in enumerate(skel.names):
        p = skel.parents[i]
        if p >= 0 and skel.names[p] in out and n.startswith(FINGERS):
            out[n] = sk.tmul(out[skel.names[p]], local[n])
    return {n: v[0] for n, v in out.items()}


def mid(a, b):
    return tuple((x + y) / 2 for x, y in zip(a, b))


def box_distance(dummy, box, p):
    """How far p is from the model's box held at `dummy` (minus: inside)."""
    ax = model_axes(dummy[1])
    d = [p[k] - dummy[0][k] for k in range(3)]
    m = [sum(d[k] * ax[c][k] for k in range(3)) for c in range(3)]
    lo, hi = box
    out = [max(lo[c] - m[c], 0.0, m[c] - hi[c]) for c in range(3)]
    if any(o > 0 for o in out):
        return math.sqrt(sum(o * o for o in out))
    return -min(min(m[c] - lo[c], hi[c] - m[c]) for c in range(3))


def flex(deg):
    """A finger joint bent `deg` degrees about its own Y, the way the game's grips bend them
    (towards the palm)."""
    h = math.radians(deg) / 2
    return (0.0, math.sin(h), 0.0, math.cos(h))


def turn_about(axis, deg):
    h = math.radians(deg) / 2
    return (axis[0] * math.sin(h), axis[1] * math.sin(h), axis[2] * math.sin(h), math.cos(h))


def hand_world(skel, keys, base):
    """Every hand bone against the hand (the hand at the origin): `keys` {bone: rotation}
    over the base grip's keys over the bind pose."""
    local = sk.local_pose(skel, None, 0)
    for b in base.bones:
        if b.name.startswith(FINGERS) or b.name in ("RightHandRing", "RightHandPinky"):
            s = b.sample(0)
            t, q = local[b.name]
            local[b.name] = (tuple(s["t"]) if s["t"] else t, tuple(s["r"]) if s["r"] else q)
    for name, q in keys.items():
        local[name] = (local[name][0], q)
    out = {"RightHand": ((0.0, 0.0, 0.0), (0.0, 0.0, 0.0, 1.0))}
    for i, n in enumerate(skel.names):
        p = skel.parents[i]
        if p >= 0 and skel.names[p] in out and (n.startswith(FINGERS) or n in ("RightHandRing", "RightHandPinky")):
            out[n] = sk.tmul(out[skel.names[p]], local[n])
    return out


def own_hand(skel, base, spec):
    """The fan's hand, made here: {bone: rotation} for the fingers and the thumb, and the
    thumb's pad and the index finger's point it presses against (the hand's frame).

    The fingers bend as spec["fingers"] says (each joint about its own Y; the first keeps
    the bind pose's spread); the thumb starts from the base grip's and is turned at its
    root and bent at its two joints until its pad lies spec["gap"] in front of the index
    finger's middle phalanx, on the palm's side, where the cards are."""
    bind = sk.local_pose(skel, None, 0)
    keys = {}
    for finger, angles in spec["fingers"].items():
        for j, deg in enumerate(angles):
            name = "RightHand%s%d" % (finger, j + 1)
            if j == 0:
                bq = bind[name][1]
                own = 2 * math.degrees(math.asin(max(-1.0, min(1.0, bq[1]))))
                keys[name] = sk.qnorm(sk.qmul(bq, flex(deg - own)))
            else:
                keys[name] = flex(deg)
    w = hand_world(skel, keys, base)
    i2, i3 = w["RightHandIndex2"], w["RightHandIndex3"]
    palmar = sk.qrot(i2[1], (0.0, 0.0, 1.0))
    index_at = mid(i2[0], i3[0])
    target = tuple(p + n * spec["gap"] for p, n in zip(index_at, palmar))
    t1 = key(base, "RightHandThumb1")[1]
    best = None
    for a in range(-40, 41, 5):
        for b in range(-40, 41, 5):
            q1 = sk.qnorm(sk.qmul(sk.qmul(t1, turn_about((0.0, 0.0, 1.0), a)), turn_about((0.0, 1.0, 0.0), b)))
            for c in range(0, 61, 10):
                for d in range(0, 61, 10):
                    trial = dict(keys)
                    trial["RightHandThumb1"] = q1
                    trial["RightHandThumb2"] = flex(c)
                    trial["RightHandThumb3"] = flex(d)
                    tw = hand_world(skel, trial, base)
                    pad = mid(tw["RightHandThumb3"][0], tw["RightHandThumb4"][0])
                    err = math.dist(pad, target)
                    if best is None or err < best[0]:
                        best = (err, trial, pad)
    err, keys, pad = best
    return keys, pad, index_at, palmar, err


def pinch_dummy(skel, base, keys, pad, index_at, palmar, drop):
    """The fan between the index finger and the thumb: its backs on the index's pad, its
    faces to the thumb, its top away from the closed fingers, its pivot `drop` below the
    pinch towards them."""
    w = hand_world(skel, keys, base)
    faces = palmar
    pinch = tuple(p + n * 0.009 for p, n in zip(index_at, palmar))
    fist = mid(mid(w["RightHandMiddle2"][0], w["RightHandRing2"][0]), mid(w["RightHandMiddle3"][0], w["RightHandRing3"][0]))
    away = tuple(a - b for a, b in zip(pinch, fist))
    along = sum(x * y for x, y in zip(away, faces))
    up = tuple(a - along * f for a, f in zip(away, faces))
    n = math.sqrt(sum(c * c for c in up))
    up = tuple(c / n for c in up)
    back = tuple(-c for c in faces)
    x = (up[1] * back[2] - up[2] * back[1], up[2] * back[0] - up[0] * back[2], up[0] * back[1] - up[1] * back[0])
    q = quat_from_cols(x, faces, up)
    pivot = tuple(p - u * drop for p, u in zip(pinch, up))
    return (pivot, q)


def side_hand(skel, base, spec):
    """The fan held as a booklet is (the owner's photographs, 2026-11-30): pinched between
    the thumb's pad and the side of the index finger, standing across the palm -- its
    faces towards the thumb (the hand's -Y), so the palm looks to the side while the faces
    look at the eyes and the forearm runs on into the hand. The middle, ring and little
    fingers closed in a fist under it.

    Returns the finger keys, the dummy and how far the thumb's pad missed its mark."""
    bind = sk.local_pose(skel, None, 0)
    keys = {}
    for finger, angles in spec["fingers"].items():
        for j, deg in enumerate(angles):
            name = "RightHand%s%d" % (finger, j + 1)
            if j == 0:
                bq = bind[name][1]
                own = 2 * math.degrees(math.asin(max(-1.0, min(1.0, bq[1]))))
                keys[name] = sk.qnorm(sk.qmul(bq, flex(deg - own)))
            else:
                keys[name] = flex(deg)
    # the index finger turned a little away from the thumb, towards the middle one, so
    # that its tip does not come round into the cards (the owner, 2026-11-30: "the finger
    # passes through the fan ... move the index finger away a little")
    keys["RightHandIndex1"] = sk.qnorm(sk.qmul(keys["RightHandIndex1"], turn_about((0.0, 0.0, 1.0), -spec["spread"])))
    w = hand_world(skel, keys, base)
    # where along the index the cards are pinched, and the plane they stand in: the
    # index's side, the finger's own half thickness off its bone line
    along = spec["along"]
    i1, i2 = w["RightHandIndex1"][0], w["RightHandIndex2"][0]
    at = tuple(a + (b - a) * along for a, b in zip(i1, i2))
    # the cards' plane clear of the whole index finger, not only of the pinch: the
    # finger's half thickness off its nearest joint
    nearest = min(w["RightHand%s" % j][0][1] for j in ("Index1", "Index2", "Index3", "Index4"))
    plane_y = nearest - spec["finger"]
    target = (at[0], plane_y - 0.0022 - spec["pad"], at[2] + spec["thumb_z"])
    t1 = key(base, "RightHandThumb1")[1]
    best = None
    for a in range(-60, 61, 5):
        for b in range(-60, 61, 5):
            q1 = sk.qnorm(sk.qmul(sk.qmul(t1, turn_about((0.0, 0.0, 1.0), a)), turn_about((0.0, 1.0, 0.0), b)))
            for c in range(0, 71, 10):
                for d in range(0, 71, 10):
                    trial = dict(keys)
                    trial["RightHandThumb1"] = q1
                    trial["RightHandThumb2"] = flex(c)
                    trial["RightHandThumb3"] = flex(d)
                    tw = hand_world(skel, trial, base)
                    pad = mid(tw["RightHandThumb3"][0], tw["RightHandThumb4"][0])
                    err = math.dist(pad, target)
                    # the thumb's pad, not its tip, on the cards: the tip a little past
                    tip = tw["RightHandThumb4"][0]
                    if tip[1] > plane_y - 0.0022:
                        err += 0.02
                    if best is None or err < best[0]:
                        best = (err, trial)
    err, keys = best
    al = math.radians(spec["alpha"])
    up = (-math.cos(al), 0.0, math.sin(al))       # in the cards' plane: along the fingers,
    faces = (0.0, -1.0, 0.0)                       # turned `alpha` towards the palm's side
    back = (0.0, 1.0, 0.0)
    x = (up[1] * back[2] - up[2] * back[1], up[2] * back[0] - up[0] * back[2], up[0] * back[1] - up[1] * back[0])
    q = quat_from_cols(x, faces, up)
    pivot = (at[0] - up[0] * spec["drop"], plane_y, at[2] - up[2] * spec["drop"])
    return keys, (pivot, q), err


def with_keys(grip, keys, dummy):
    """The base grip with the given bones' rotations and RightHand_Dummy keyed constant."""
    n = max(1, grip.frame_count)
    bones = []
    seen = set()
    for b in grip.bones:
        seen.add(b.name)
        if b.name == "RightHand_Dummy":
            bones.append(anm.Bone.from_keys(b.name, b.nframes, t=[(f, dummy[0]) for f in range(n)],
                                            r=[(f, dummy[1]) for f in range(n)], flags=b.flags))
        elif b.name in keys:
            s = b.sample(0)
            t = [(f, tuple(s["t"])) for f in range(n)] if s["t"] else None
            bones.append(anm.Bone.from_keys(b.name, b.nframes, t=t, r=[(f, keys[b.name]) for f in range(n)]))
        else:
            bones.append(b)
    for name, q in keys.items():
        if name not in seen:
            bones.append(anm.Bone.from_keys(name, grip.bones[0].nframes, r=[(f, q) for f in range(n)]))
    return anm.Clip.new(bones, fps=grip.fps, version=grip.version, events=grip.events, props=grip.props)


def with_dummy(grip, dummy):
    """The base grip with RightHand_Dummy keyed to `dummy` on every frame."""
    bones = []
    for b in grip.bones:
        if b.name == "RightHand_Dummy":
            n = b.nframes
            keys_t = [(f, dummy[0]) for f in range(max(1, grip.frame_count))]
            keys_r = [(f, dummy[1]) for f in range(max(1, grip.frame_count))]
            bones.append(anm.Bone.from_keys(b.name, n, t=keys_t, r=keys_r, flags=b.flags))
        else:
            bones.append(b)
    return anm.Clip.new(bones, fps=grip.fps, version=grip.version, events=grip.events, props=grip.props)


def game_from_profile():
    path = os.path.join(REPO, "dayz-mcp.local.toml")
    if not os.path.isfile(path):
        return ""
    with open(path, encoding="utf-8") as fh:
        m = re.search(r'^\s*game\s*=\s*"([^"]+)"', fh.read(), re.M)
    return m.group(1) if m else ""


def make(game, skel, spec):
    grip = anm.read(sk.game_entry(game, sk.PLAYER_CLIPS[0], "ik\\gear\\" + spec["base"] + ".anm"))
    if "relaxed" in spec:
        body = anm.read(sk.game_entry(game, sk.PLAYER_CLIPS[0], spec["relaxed"].replace("/", "\\")))
        keys = {}
        for b in body.bones:
            r = b.sample(0)["r"] if b.name.startswith(FINGERS) else None
            if r:
                keys[b.name] = tuple(r)
        dummy = key(grip, "RightHand_Dummy")
        return with_keys(grip, keys, dummy), dummy, {}
    if "side" in spec:
        keys, dummy, err = side_hand(skel, grip, spec["side"])
        clip = with_keys(grip, keys, dummy)
        w = hand_world(skel, keys, grip)
        near = {n: box_distance(dummy, spec["box"], v[0]) for n, v in w.items() if n != "RightHand"}
        near["(thumb off its mark)"] = err
        return clip, dummy, near
    if "hand" in spec:
        keys, pad, index_at, palmar, err = own_hand(skel, grip, spec["hand"])
        dummy = pinch_dummy(skel, grip, keys, pad, index_at, palmar, spec["hand"]["drop"])
        clip = with_keys(grip, keys, dummy)
        w = hand_world(skel, keys, grip)
        near = {n: box_distance(dummy, spec["box"], v[0]) for n, v in w.items() if n != "RightHand"}
        near["(thumb off its mark, mm)"] = err * 1000
        return clip, dummy, near
    if "fan" in spec:
        pivot, tilt, lean = spec["fan"]
        dummy = (tuple(pivot), fan_turn(tilt, lean))
        clip = with_dummy(grip, dummy)
        hp = hand_points(skel, grip)
        near = {n: box_distance(dummy, spec["box"], p) for n, p in hp.items() if n != "RightHand"}
        return clip, dummy, near
    if spec.get("turn") == "base":
        turn = sk.qnorm(sk.qmul(key(grip, "RightHand_Dummy")[1], turn_about((0.0, 0.0, 1.0), spec["spin"])))
    else:
        turn = dummy_turn(spec["axes"])
    if "board" in spec:
        # against the body's hand: the dummy's key takes RightHandOrigin in
        dummy = sk.tmul(key(grip, "RightHandOrigin"), (tuple(spec["board"]), turn))
    else:
        hp = hand_points(skel, grip)
        pinch = mid(mid(hp["RightHandThumb3"], hp["RightHandThumb4"]), mid(hp["RightHandIndex3"], hp["RightHandIndex4"]))
        up = sk.qrot(turn, (0.0, 0.0, 1.0))           # the model's Y is the dummy's Z
        dummy = (tuple(c - spec["pinch"] * u for c, u in zip(pinch, up)), turn)
    clip = with_dummy(grip, dummy)
    hp = hand_points(skel, grip)
    near = {n: box_distance(dummy, spec["box"], p) for n, p in hp.items() if n != "RightHand"}
    return clip, dummy, near


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", help="comma-separated grip names")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--game", default="", help="the game install (default: machine.game of dayz-mcp.local.toml)")
    a = ap.parse_args(argv)
    game = a.game or game_from_profile()
    if not game:
        sys.exit("make_grips: where is the game? --game, or machine.game in dayz-mcp.local.toml")
    skel = sk.load_game_skeleton(game)
    only = set(a.only.split(",")) if a.only else None
    os.makedirs(a.out, exist_ok=True)
    for name, spec in GRIPS.items():
        if only and name not in only:
            continue
        clip, dummy, near = make(game, skel, spec)
        data = anm.write(clip)
        if anm.write(anm.read(data)) != data:
            sys.exit("make_grips: %s does not read back as written" % name)
        with open(os.path.join(a.out, name + ".anm"), "wb") as fh:
            fh.write(data)
        closest = sorted(near.items(), key=lambda kv: kv[1])[:3]
        print("%-16s %5d B  hand of %-12s thing at (%+.3f %+.3f %+.3f) | nearest finger joints: %s"
              % (name, len(data), spec["base"], *dummy[0],
                 ", ".join("%s %+.1f mm" % (n.replace("RightHand", ""), d * 1000) for n, d in closest)))


if __name__ == "__main__":
    main(sys.argv[1:])
