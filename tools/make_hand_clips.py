"""A card, a die and a deck handled in the hands: their clips (OpenZone_Games/anims/hands/*.anm)
and the animation sets that name them (anims/ozg_card.asi, ozg_die.asi, ozg_deck.asi).

    study_card    "Study" of a card: held by its ends before the eyes and spun, its back
                  and its face looked at in turn; standing, crouched, lying down
    study_die     "Study" of a die: pinched and turned a quarter at a time until every
                  face has been looked at; the same three stances
    twirl         a card spun between the thumb and the middle finger, for show
    shuffle       a deck shuffled overhand in both hands, for show

Each is three clips, in, loop and out, as the game's own item actions are. The thing in the
hand turns because the clip keys RightHand_Dummy, the bone the game hangs a held item on:
nothing of it is scripted, and every client sees it with the clip.

How a clip is made (the dayz-modding skill, references/anm-format.md):

  - it is laid over the standing or the crouched one-handed idle the way the game lays an
    action over the body's movement: the spine's, the neck's and the head's keys are
    differences to whatever the body does, all of them nothing but the head's bow over the
    thing (`look`; the game's own compass clip bows nothing), the arm's are its own;
  - the hand is put where the thing is to be seen: every pose below says where the thing's
    middle is against the first-person camera, and two-bone IK brings the hand there;
  - lying down the whole body is the game's compass clip's and only the right arm is new.

The hand that holds a card by its ends is the game's food can grip with its joints turned
(ENDS); the hand that holds a die is the mod's own die grip.

Run with the `dayz` MCP project's Python (see make_fan_clips.py):

    <mcp>/.venv/Scripts/python.exe tools/make_hand_clips.py [--only name,..] [--out DIR]
"""
from __future__ import annotations

import argparse
import math
import os
import sys

from make_fan_clips import (ARM, REPO, TOL_R, TOL_T, Maker, add, anm, axis_angle, cross, dot,
                            game_from_profile, quat_from_axes, rebuild, scale, sk, smooth, sub, unit)

OUT = os.path.join(REPO, "OpenZone_Games", "anims", "hands")
FPS = 30

SPINE_BONES = ["Spine", "Spine1", "Spine2", "Spine3", "Neck", "Neck1", "Head"]
FINGERS = ["Thumb1", "Thumb2", "Thumb3", "Index1", "Index2", "Index3", "Middle1", "Middle2", "Middle3",
           "Ring", "Ring1", "Ring2", "Ring3", "Pinky", "Pinky1", "Pinky2", "Pinky3"]
IDLE = {"erc": "moves/1handed/p_1hd_erc_idle_low.anm", "cro": "moves/1handed/p_1hd_cro_idle_low.anm"}
DONOR = "actions/items/p_%s_compass_%s.anm"
CAMERA = (0.04, 0.04)   # the first-person camera from the Head bone: up its X, along its Y (dayzplayercamera1stperson.c)
PAD = 0.0075         # a finger tip's half thickness
PAD_AT = 0.55        # the pad's middle along the last joint

CARD_GRIP = "ik/gear/PunchedCard.anm"
CARD_HALF = (0.0315, 0.044)     # models/README.md: 63 x 88 mm, its middle at the origin, its face to -Z

# The hand that holds a card by the middles of its two ends, the thumb under it and the
# middle finger over it, 88 mm apart, the other fingers out of the way of the card as it
# turns: the food can's grip, its joints turned so many degrees about their own Z, Y and X
# (searched for offline, 2026-12-25: the pads 88 mm apart and square to the ends, every
# other joint a finger's thickness clear of the cylinder the turning card sweeps).
ENDS = {
    "Thumb1": (6.0, 1.0, 1.0), "Thumb2": (0.0, 6.0, 0.0), "Thumb3": (0.0, 1.0, 0.0),
    "Middle1": (0.0, -3.0, 0.0), "Middle2": (0.0, -8.0, 0.0), "Middle3": (0.0, -3.0, 0.0),
    "Index1": (0.0, -10.0, 0.0), "Index2": (0.0, -15.0, 0.0), "Index3": (0.0, -7.5, 0.0),
    "Ring1": (0.0, -5.0, 0.0), "Ring2": (0.0, -10.0, 0.0), "Ring3": (0.0, -5.0, 0.0),
}
ENDS_GRIP = "ik/gear/food_can.anm"
# the index finger flicking the card's edge: its joints bent so many degrees at the most
FLICK = {"Index1": 34.0, "Index2": 30.0, "Index3": 14.0}

DIE_GRIP = "ozg_grip_die.anm"
DIE_HALF = 0.008        # models/README.md: a 16 mm cube, its origin at the middle of its underside
# The joints a finger tip is moved with, and how far each may leave its grip before it costs
# as much as 0.2 mm at the tip (degrees).
REACH = {
    "Thumb": (("Thumb1", "x", 12.0), ("Thumb1", "y", 20.0), ("Thumb1", "z", 20.0), ("Thumb2", "y", 25.0), ("Thumb3", "y", 25.0)),
    "Index": (("Index1", "y", 25.0), ("Index1", "z", 10.0), ("Index2", "y", 30.0), ("Index3", "y", 25.0)),
    "Middle": (("Middle1", "y", 25.0), ("Middle1", "z", 12.0), ("Middle2", "y", 30.0), ("Middle3", "y", 25.0)),
    "Ring": (("Ring1", "y", 25.0), ("Ring1", "z", 12.0), ("Ring2", "y", 30.0), ("Ring3", "y", 25.0)),
    "Pinky": (("Pinky1", "y", 25.0), ("Pinky1", "z", 12.0), ("Pinky2", "y", 30.0), ("Pinky3", "y", 25.0)),
}

DECK_GRIP = "ik/gear/Matchbox.anm"
DECK = (0.063, 0.088, 0.018)    # models/README.md: X, Y, Z, its middle at the origin
CUTS = 6                        # the packs a shuffle cuts it into, 3 mm each (models/src/deck.py)
EVENT = 790100                  # the number of the shuffle's events (OZG_ShuffleShow.c, config.cpp)

X, Y, Z = (1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0)
AXES = {"x": X, "y": Y, "z": Z}
NO_TURN = (0.0, 0.0, 0.0, 1.0)


def lerp(a, b, k):
    return tuple(x + (y - x) * k for x, y in zip(a, b))


def blend(a, b, k):
    """Between two (t, q)."""
    return lerp(a[0], b[0], k), anm.slerp(a[1], b[1], k)


def square_to(v, axis):
    """v with its part along the unit axis taken out."""
    return unit(sub(v, scale(axis, dot(v, axis))))


def frame_to(u, n, big_u, big_n):
    """The rotation that takes the directions u and n onto big_u and big_n."""
    n, big_n = square_to(n, u), square_to(big_n, big_u)
    here = quat_from_axes(u, n, cross(u, n))
    there = quat_from_axes(big_u, big_n, cross(big_u, big_n))
    return sk.qnorm(sk.qmul(there, sk.qconj(here)))


def dummy_of(x, up):
    """The held bone's rotation for a model drawn with its X along x and its Y along up: the
    bone's X is the model's X, its Z the model's Y, its Y the model's -Z."""
    return quat_from_axes(x, cross(up, x), up)


def linear(a, b):
    """x of a x = b, a small square system (Gauss, the largest pivot first)."""
    n = len(b)
    m = [list(row) + [v] for row, v in zip(a, b)]
    for i in range(n):
        p = max(range(i, n), key=lambda r: abs(m[r][i]))
        m[i], m[p] = m[p], m[i]
        for r in range(i + 1, n):
            k = m[r][i] / m[i][i]
            for c in range(i, n + 1):
                m[r][c] -= k * m[i][c]
    x = [0.0] * n
    for i in reversed(range(n)):
        x[i] = (m[i][n] - sum(m[i][c] * x[c] for c in range(i + 1, n))) / m[i][i]
    return x


# ------------------------------------------------------------------------ time

def spin(t, flicks):
    """The angle at time t of a thing flicked so many degrees at each (start, length,
    degrees): fast at once, slowing down evenly to a stand."""
    out = 0.0
    for start, length, degrees in flicks:
        u = min(1.0, max(0.0, (t - start) / length))
        out += degrees * (1.0 - (1.0 - u) ** 2)
    return out


def flick(t, flicks, back=0.09, push=0.10, home=0.32):
    """How far the finger is into its flick: drawn a little back before each start, pushed
    through in `push`, home again in `home`."""
    out = 0.0
    for start, _length, _degrees in flicks:
        u = t - start
        if -back <= u < 0.0:
            out -= 0.25 * smooth((u + back) / back)
        elif 0.0 <= u < push:
            out += -0.25 + 1.25 * smooth(u / push)
        elif push <= u < push + home:
            out += 1.0 - smooth((u - push) / home)
    return out


def kick(t, flicks, length=0.45):
    """The hand's answer to a flick: out and back, dying away."""
    out = 0.0
    for start, _length, _degrees in flicks:
        u = (t - start) / length
        if 0.0 <= u < 1.0:
            out += math.sin(2.0 * math.pi * u) * (1.0 - u)
    return out


# ------------------------------------------------------------------------ the maker

class Hands(Maker):
    def __init__(self, game):
        super().__init__(game)
        self.bind = sk.local_pose(self.skel, None, 0)
        self.donors = {}

    def donor_of(self, stance, part):
        key = (stance, part)
        if key not in self.donors:
            self.donors[key] = self.clip(DONOR % key)
        return self.donors[key]

    # -- the hand by itself, in its own frame
    def grip(self, path):
        """A grip clip's fingers, and where it holds the thing against the hand."""
        if path.startswith("ozg_"):
            with open(os.path.join(REPO, "OpenZone_Games", "anims", "grips", path), "rb") as fh:
                clip = anm.read(fh.read())
        else:
            clip = self.clip(path)
        fingers = {}
        for name in FINGERS:
            bone = clip.bone("RightHand" + name) if "RightHand" + name in clip.names() else None
            got = bone.sample(0)["r"] if bone else None
            fingers[name] = tuple(got) if got else self.bind["RightHand" + name][1]
        return fingers, sk.grip_relative(clip)

    def turned(self, fingers, turns, part=1.0):
        """The fingers with some joints turned about their own Z, then Y, then X."""
        out = dict(fingers)
        for name, (z, y, x) in turns.items():
            q = out[name]
            for axis, deg in ((Z, z), (Y, y), (X, x)):
                if deg:
                    q = sk.qmul(q, axis_angle(axis, deg * part))
            out[name] = sk.qnorm(q)
        return out

    def joints(self, fingers):
        """Every finger joint against the hand (the hand at the origin)."""
        out = {}
        for finger in ("Thumb", "Index", "Middle", "Ring", "Pinky"):
            at = ((0.0, 0.0, 0.0), NO_TURN)
            chain = [finger] if finger in ("Ring", "Pinky") else []
            for name in chain + [finger + str(j) for j in (1, 2, 3, 4)]:
                t, q = self.bind["RightHand" + name]
                at = sk.tmul(at, (t, fingers.get(name, q)))
                out[name] = at
        return out

    def pad(self, joints, finger):
        """The middle of a finger tip's pad."""
        a, b = joints[finger + "3"], joints[finger + "4"]
        return add(lerp(a[0], b[0], PAD_AT), scale(sk.qrot(a[1], Z), PAD))

    def tip(self, fingers, finger, angles, flank):
        """Where a finger's pad is and looks with its REACH joints turned by the angles; flank:
        the point so far to the side of the tip's middle instead (metres, along its own Y)."""
        at = ((0.0, 0.0, 0.0), NO_TURN)
        for name in ([finger] if finger in ("Ring", "Pinky") else []) + [finger + str(i) for i in (1, 2, 3)]:
            t, _ = self.bind["RightHand" + name]
            q = fingers[name]
            for (joint, axis, _free), deg in zip(REACH[finger], angles):
                if joint == name and deg:
                    q = sk.qmul(q, axis_angle(AXES[axis], deg))
            at = sk.tmul(at, (t, q))
        end = sk.tmul(at, (self.bind["RightHand" + finger + "4"][0], NO_TURN))[0]
        middle = lerp(at[0], end, PAD_AT)
        look = sk.qrot(at[1], Z)
        if flank:
            return add(middle, scale(sk.qrot(at[1], Y), flank)), look
        return add(middle, scale(look, PAD)), look

    def touch(self, fingers, finger, target, look=None, flank=0.0, start=None):
        """The finger's joints turned as little as they can be so that its pad (or its flank)
        is at target, looking about along `look`. Least squares: 0.2 mm of the place weighs as
        much as 20 degrees of the look and as each joint's freedom."""
        dof = REACH[finger]
        x = list(start) if start else [0.0] * len(dof)

        def off(x):
            p, n = self.tip(fingers, finger, x, flank)
            out = [c / 0.0002 for c in sub(p, target)]
            if look:
                out += [c / 0.34 for c in cross(n, look)]
            return out + [v / free for v, (_j, _a, free) in zip(x, dof)]

        for _ in range(60):
            r = off(x)
            columns = []
            for k in range(len(dof)):
                y = list(x)
                y[k] += 0.05
                columns.append([(b - a) / 0.05 for a, b in zip(r, off(y))])
            a = [[sum(u * v for u, v in zip(ci, cj)) + (1e-9 if i == j else 0.0) for j, cj in enumerate(columns)]
                 for i, ci in enumerate(columns)]
            step = linear(a, [-sum(u * v for u, v in zip(ci, r)) for ci in columns])
            x = [v + max(-10.0, min(10.0, d)) for v, d in zip(x, step)]
            if max(abs(d) for d in step) < 0.002:
                break
        out = dict(fingers)
        for (joint, axis, _free), deg in zip(dof, x):
            out[joint] = sk.qnorm(sk.qmul(out[joint], axis_angle(AXES[axis], deg)))
        return out, x

    # -- the arm
    def over(self, stance, part, frame):
        """The one-handed idle with the game's compass clip laid over it (lying down: that
        clip alone). Its additive bones are left out: they turn nothing in the frames used."""
        donor = self.donor_of(stance, part)
        if stance == "pne":
            return sk.local_pose(self.skel, donor, frame)
        pose = sk.local_pose(self.skel, self.clip(IDLE[stance]), 0)
        for bone in donor.bones:
            if bone.name not in pose:
                continue
            key = bone.sample(frame)["r"]
            if key and not bone.flags & anm.FLAG_ADDITIVE:
                pose[bone.name] = (pose[bone.name][0], tuple(key))
        return pose

    def camera(self, w):
        t, q = w["Head"]
        return add(t, add(scale(sk.qrot(q, X), CAMERA[0]), scale(sk.qrot(q, Y), CAMERA[1])))

    def put_hand(self, pose, side, t, q, pole):
        self.two_bone(pose, side + "Arm", side + "ForeArm", side + "Hand", t, pole)
        self.set_world_rotation(pose, side + "Hand", q)
        self.untwist(pose, side)

    def untwist(self, pose, side):
        """Half of the hand's turn round the forearm into the forearm's roll bone."""
        t, q = pose[side + "Hand"]
        angle = math.degrees(2.0 * math.atan2(q[0], q[3]))
        angle = (angle + 180.0) % 360.0 - 180.0
        half = axis_angle(X, angle / 2.0)
        rt, rq = pose[side + "ForeArmRoll"]
        pose[side + "ForeArmRoll"] = (rt, sk.qnorm(sk.qmul(rq, half)))
        pose[side + "Hand"] = (t, sk.qnorm(sk.qmul(sk.qconj(half), q)))

    def bend(self, pose, side="Right"):
        """How far the hand is bent off the forearm's line, degrees."""
        w = self.world(pose)
        fore = unit(sub(w[side + "Hand"][0], w[side + "ForeArm"][0]))
        hand = sk.qrot(w[side + "Hand"][1], (-1.0 if side == "Right" else 1.0, 0.0, 0.0))
        return math.degrees(math.acos(max(-1.0, min(1.0, dot(fore, hand)))))

    # -- writing
    def write(self, stance, part, frames, events=()):
        """A clip from one {bone: (t or None, q)} per frame; the additive bones' q are the
        differences. Lying down the rest of the body is the game's own clip's. events:
        (seconds, number), of the kind the game sounds with the item's own sounds."""
        n = len(frames)
        out = []
        if stance == "pne":
            donor = self.donor_of(stance, part)
            last = donor.frame_count - 1
            for bone in donor.bones:
                if bone.name in frames[0]:
                    continue
                keys = [(f, bone.sample(last * f / max(1, n - 1))) for f in range(n)]
                t = [(f, tuple(k["t"])) for f, k in keys] if keys[0][1]["t"] else None
                r = anm.continuous_quats([(f, tuple(k["r"])) for f, k in keys]) if keys[0][1]["r"] else None
                flags = bone.flags & ~(anm.FLAG_NO_TRANSLATION | anm.FLAG_NO_ROTATION)
                flags |= 0 if t else anm.FLAG_NO_TRANSLATION
                flags |= 0 if r else anm.FLAG_NO_ROTATION
                out.append(anm.Bone.from_keys(bone.name, n, t=anm.reduce_keys(t, TOL_T, False) if t else None,
                                              r=anm.reduce_keys(r, TOL_R, True) if r else None, flags=flags))
        for name in frames[0]:
            r = anm.continuous_quats([(f, frames[f][name][1]) for f in range(n)])
            r = anm.reduce_keys(r, TOL_R, True)
            t = None
            if frames[0][name][0] is not None:
                t = anm.reduce_keys([(f, frames[f][name][0]) for f in range(n)], TOL_T, False)
            flags = anm.FLAG_ADDITIVE if name in SPINE_BONES and stance != "pne" else 0
            if not t:
                flags |= anm.FLAG_NO_TRANSLATION
            out.append(anm.Bone.from_keys(name, n, t=t, r=r, flags=flags))
        marks = [anm.Event(int(round(t * FPS)), "SoundWeapon", "", number) for t, number in events]
        return anm.Clip.new(out, fps=FPS, version=6, events=marks or None)


# ------------------------------------------------------------------------ one hand's play

class OneHand:
    """A thing held in the right hand alone: where, how, and what it does in the loop."""

    def __init__(self, hands, stance, spec):
        self.h, self.stance, self.spec = hands, stance, spec
        self.grip_fingers, self.grip_dummy = hands.grip(spec["grip"])
        self.rest = hands.over(stance, "in", 0)
        self.up = hands.over(stance, "loop", 0)
        self.cam = hands.camera(hands.world(self.up))
        self.bow = {}
        if stance != "pne":
            self.bow = {name: NO_TURN for name in SPINE_BONES}
            self.look_down(spec.get("look", 0.0))

    def look_down(self, degrees):
        """The head bowed over the thing, a third of it in the neck. It is for those who
        watch: the holder's own camera goes with the head's place and not with its turn."""
        for name, part in (("Neck1", 1.0 / 3.0), ("Head", 2.0 / 3.0)):
            w = self.h.world(self.up)[name][1]
            q = sk.qmul(sk.qconj(w), sk.qmul(axis_angle(X, degrees * part), w))
            self.bow[name] = sk.qnorm(sk.qmul(self.bow[name], q))
            self.up[name] = (self.up[name][0], sk.qnorm(sk.qmul(self.up[name][1], q)))
        self.cam = self.h.camera(self.h.world(self.up))

    # what a kind of thing says: the fingers and the thing against the hand at time t, and
    # the hand's frame: the axis the thing turns about and the point that is put before the eyes
    def hold(self, t):
        raise NotImplementedError

    def raised(self, t):
        """The whole pose with the thing held up, at time t of the loop."""
        spec = self.spec
        fingers, dummy, axis_h, middle_h, sway = self.hold(t)
        pose = dict(self.up)
        at = spec["at"][self.stance]
        target = add(self.cam, add(at, sway[0]))
        view = unit(sub(add(self.cam, at), self.cam))
        top = sk.qrot(axis_angle(view, -spec["roll"]), square_to(Y, view))
        side = sk.qrot(axis_angle(top, spec["phi"][self.stance]), square_to((-1.0, 0.0, 0.0), top))
        q = frame_to(axis_h, Z, top, side)
        q = sk.qnorm(sk.qmul(sway[1], q))
        self.h.put_hand(pose, "Right", sub(target, sk.qrot(q, middle_h)), q, spec["pole"])
        return pose, fingers, dummy

    def frame(self, pose, fingers, dummy, bow):
        out = {}
        for name in ARM:
            out[name] = (None, pose[name][1])
        for name in FINGERS:
            out["RightHand" + name] = (None, fingers[name])
        out["RightHand_Dummy"] = dummy
        for name, q in self.bow.items():
            out[name] = (None, anm.slerp(NO_TURN, q, bow))
        return out

    def between(self, k_arm, k_hold, pose, fingers, dummy):
        """Part of the way from the hand hanging with the thing in its grip to the pose."""
        mid = {n: (pose[n][0], anm.slerp(self.rest[n][1], pose[n][1], k_arm)) for n in ARM}
        fin = {n: anm.slerp(self.grip_fingers[n], fingers[n], k_hold) for n in FINGERS}
        return self.frame(mid, fin, blend(self.grip_dummy, dummy, k_hold), k_arm)

    def events(self):
        """The events of the clips, by part: (seconds, number)."""
        return {}

    def clips(self):
        n_in, n_out = self.spec["frames"]
        stay = self.spec.get("stay", 0)
        first = self.raised(0.0)
        n_loop = int(round(self.spec["loop"] * FPS))
        ins = [self.between(smooth(f / (n_in - 1.0)), smooth((f - 0.30 * n_in) / (0.55 * n_in)), *first)
               for f in range(n_in)]
        loop = [self.frame(*self.raised(f / float(FPS)), 1.0) for f in range(n_loop)]
        loop.append(loop[0])
        outs = [self.between(1.0 - smooth(f / (n_out - 1.0)), 1.0 - smooth((f - 0.05 * n_out) / (0.55 * n_out)), *first)
                for f in [0] * stay + list(range(n_out))]
        events = self.events()
        return {part: self.h.write(self.stance, part, frames, events.get(part, ()))
                for part, frames in (("in", ins), ("loop", loop), ("out", outs))}


class Card(OneHand):
    """A card between the thumb and the middle finger, spun by the index finger."""

    def __init__(self, hands, stance, spec):
        super().__init__(hands, stance, spec)
        can, _ = hands.grip(ENDS_GRIP)
        self.fingers = hands.turned(can, ENDS)
        joints = hands.joints(self.fingers)
        low, high = hands.pad(joints, "Thumb"), hands.pad(joints, "Middle")
        self.axis = unit(sub(high, low))
        self.middle = scale(add(low, high), 0.5)
        self.reach = math.dist(low, high)
        self.facing = None

    def hold(self, t):
        flicks = self.spec["flicks"]
        k = flick(t, flicks)
        fingers = self.h.turned(self.fingers, {n: (0.0, d * k, 0.0) for n, d in FLICK.items()})
        jerk = kick(t, flicks)
        wave = 2.0 * math.pi * t / self.spec["loop"]
        sway = ((0.003 * math.sin(wave), 0.005 * jerk + 0.003 * math.cos(wave), 0.0),
                sk.qnorm(sk.qmul(axis_angle(Y, 4.0 * jerk), axis_angle(X, self.spec["nod"] * math.sin(2.0 * wave)))))
        return fingers, self.dummy(spin(t, flicks)), self.axis, self.middle, sway

    def dummy(self, degrees):
        """The card's place against the hand, turned so far from facing the eyes."""
        if self.facing is None:
            self.facing = self.to_eyes()
        # the model's face is its -Z: its X so that X x up runs away from the eyes
        away = scale(self.facing, -1.0)
        x = cross(self.axis, away)
        x = sk.qrot(axis_angle(self.axis, degrees), x)
        return self.middle, dummy_of(x, self.axis)

    def to_eyes(self):
        """The way from the card to the eyes in the hand's frame, square to the card's axis."""
        self.facing = Z
        pose = self.raised(0.0)[0]
        t, q = self.h.world(pose)["RightHand"]
        middle = add(t, sk.qrot(q, self.middle))
        return square_to(sk.qrot(sk.qconj(q), sub(self.cam, middle)), self.axis)


class Die(OneHand):
    """A die in the tips of the thumb and the index finger, the middle finger beside it. The
    two roll it a quarter (the index finger drawn in, the thumb pushed out), the middle one
    turns it a quarter between them, three times over: two quarter turns about square axes
    make a third of a turn about the die's diagonal, so after three pairs it lies as it did,
    and each of its six faces has stood before the eyes once."""

    # where the pinch lets both pads lie flattest on a 16 mm die (scanned offline, 2026-12-25)
    MIDDLE = (-0.115, -0.040, 0.066)    # the die's middle in the hand's frame
    LEAN = -8.0         # the way from the thumb to the index finger, off the hand's own line
    SLIDE = 0.0055      # how far each tip slides for a roll, either way from its place
    BEHIND = (0.003, 0.002)     # the thumb's and the index finger's pads, back from the die's middle

    def __init__(self, hands, stance, spec):
        super().__init__(hands, stance, spec)
        self.middle = self.MIDDLE
        self.p = sk.qrot(axis_angle(Y, self.LEAN), (-1.0, 0.0, 0.0))    # from the thumb to the index finger
        self.f = square_to(Z, self.p)                                   # the way the tips point
        self.s = cross(self.p, self.f)                                  # towards the other fingers
        self.known = {}

    def moves(self):
        """(start, length, the axis turned about, degrees) of the six quarters."""
        out, t = [], self.spec["first"]
        for _ in range(3):
            for axis, deg in ((self.s, -90.0), (self.p, 90.0)):
                out.append((t, self.spec["quarter"], axis, deg))
                t += self.spec["loop"] / 6.0
        return out

    def hold(self, t):
        key = round(t, 5)
        if key not in self.known:
            self.known[key] = self.held(t)
        return self.known[key]

    def held(self, t):
        turn, gap, slide, push = NO_TURN, DIE_HALF, 0.0, 0.0
        loop = self.spec["loop"]
        for start, length, axis, deg in self.moves():
            u = smooth((t - start) / length)
            if u > 0.0:
                turn = sk.qnorm(sk.qmul(axis_angle(axis, deg * u), turn))
            ready, after = 0.22, 0.26
            if axis is self.s:
                if 0.0 < u < 1.0:
                    gap = DIE_HALF * (math.cos(math.radians(90.0 * u)) + math.sin(math.radians(90.0 * u)))
                slide += self.wave(t, start, length, ready, after)
            else:
                push += self.wave(t, start, length, ready, after)
        # the thumb only pushes out: drawn back it would climb over the die's face
        thumb = add(self.middle, add(scale(self.p, -gap), scale(self.f, self.SLIDE * max(0.0, slide) - self.BEHIND[0])))
        index = add(self.middle, add(scale(self.p, gap), scale(self.f, -self.SLIDE * slide - self.BEHIND[1])))
        beside = add(self.middle, add(scale(self.s, 0.0095), scale(self.f, -0.007 * push)))
        fingers, _ = self.h.touch(self.grip_fingers, "Thumb", thumb, look=self.p)
        fingers, _ = self.h.touch(fingers, "Index", index, look=scale(self.p, -1.0))
        fingers, _ = self.h.touch(fingers, "Middle", beside, flank=-0.008)
        wave = 2.0 * math.pi * t / loop
        sway = ((0.002 * math.sin(wave), 0.002 * math.cos(2.0 * wave), 0.0),
                sk.qnorm(sk.qmul(axis_angle(Y, 4.0 * math.sin(wave)), axis_angle(X, self.spec["nod"] * math.cos(wave)))))
        up = sk.qrot(turn, self.p)
        dummy = (sub(self.middle, scale(up, DIE_HALF)), dummy_of(sk.qrot(turn, self.s), up))
        return fingers, dummy, self.p, self.middle, sway

    @staticmethod
    def wave(t, start, length, ready, after):
        """A finger's stroke: drawn back before it, across the thing with it, home after."""
        if start - ready <= t < start:
            return -smooth((t - start + ready) / ready)
        if start <= t < start + length:
            return -1.0 + 2.0 * smooth((t - start) / length)
        if start + length <= t < start + length + after:
            return 1.0 - smooth((t - start - length) / after)
        return 0.0


class Shuffle(OneHand):
    """A deck shuffled overhand. The right hand has it by its ends and lifts it out of the
    left one time after time, each time leaving a pack behind; then it takes the whole again.

    The deck's own frame: l from the thumb's end to the far end, u from the edge that lies on
    the left hand's fingers up to the edge in the right hand's palm, n across the pile, from
    the left hand's finger tips to its thumb. Whenever the right hand is down, the bone the
    held deck hangs on and LeftHand_Dummy are in ONE place: there a pack goes over from the
    deck in the right hand to the one a client shows in the left (OZG_ShuffleShow.c), and
    since both draw it in the same place nothing jumps. The clip says when, by its events."""

    PALM = 62.0         # how far the right palm looks across the pile and not down on it
    HELD = 0.009        # the ends are held so much above the deck's middle
    SLANT = 32.0        # how the deck leans on the left hand's finger tips
    CRADLE = (-0.093, -0.004, 0.012)    # where its lower edge lies on them (a right hand's frame)

    def __init__(self, hands, stance, spec):
        super().__init__(hands, stance, spec)
        h = hands
        # the right hand: the ends' hold, the index finger bent onto the upper edge
        can, _ = h.grip(ENDS_GRIP)
        f = h.turned(can, ENDS)
        low, high = h.tip(f, "Thumb", [0.0] * 5, 0.0)[0], h.tip(f, "Middle", [0.0] * 4, 0.0)[0]
        l = unit(sub(high, low))
        palm = square_to(Z, l)
        across = cross(l, palm)
        c, s = math.cos(math.radians(self.PALM)), math.sin(math.radians(self.PALM))
        u = add(scale(palm, -c), scale(across, -s))
        n = add(scale(palm, s), scale(across, -c))
        middle = sub(scale(add(low, high), 0.5), scale(u, self.HELD))
        self.right = (middle, l, u, n)
        at = lambda a, b, d: add(middle, add(scale(l, a), add(scale(u, b), scale(n, d))))   # noqa: E731
        f, _ = h.touch(f, "Ring", at(0.044, -0.009, -0.003), look=scale(l, -1.0))
        f, _ = h.touch(f, "Index", at(0.012, 0.0315, 0.002), look=scale(u, -1.0))
        self.fingers = f
        # the left hand, worked out in a right hand's frame (its bones turn alike, their
        # places are the right ones' with every sign turned): the finger tips along the
        # pile's far side, the thumb over its near one
        d = math.radians(self.SLANT)
        l, u, n = (0.0, -1.0, 0.0), (-math.sin(d), 0.0, math.cos(d)), (math.cos(d), 0.0, math.sin(d))
        middle = add(self.CRADLE, scale(u, DECK[0] / 2.0))
        self.left = (middle, l, u, n)
        self.cradle = dict(h.grip(DECK_GRIP)[0])
        for name in FINGERS:
            if not name.startswith("Thumb"):
                self.cradle[name] = h.bind["RightHand" + name][1]
        at = self.in_left
        for finger, a, b in (("Index", 0.030, 0.004), ("Middle", 0.008, 0.012), ("Ring", -0.014, 0.008), ("Pinky", -0.035, -0.004)):
            self.cradle, _ = h.touch(self.cradle, finger, at(a, b, -DECK[2] / 2.0 - 0.0025), look=n)
        self.known = {}

    def in_left(self, a, b, d):
        middle, l, u, n = self.left
        return add(middle, add(scale(l, a), add(scale(u, b), scale(n, d))))

    # -- time
    def downs(self):
        """When the right hand is down: once for every pack but the last lift."""
        out = [self.spec["first"]]
        for length in self.spec["lifts"]:
            out.append(out[-1] + length)
        return out

    def lift(self, t):
        """(how high the right hand's pack is, 0..1; which lift; how far into it, 0..1)."""
        downs = self.downs()
        for k, (a, b) in enumerate(zip(downs, downs[1:])):
            if a <= t < b:
                rest = self.spec["rest"]
                v = min(1.0, max(0.0, (t - a - rest) / (b - a - 2.0 * rest)))
                return 0.5 - 0.5 * math.cos(2.0 * math.pi * v), k, v
        return 0.0, -1, 0.0

    def left_with(self, t):
        """How many packs are in the left hand."""
        return sum(1 for d in self.downs() if t >= d) if t < self.spec["whole"] else 0

    def events(self):
        """EVENT + n: so many packs are in the left hand; EVENT: the deck is whole in the
        right one. The out clip may begin anywhere in the loop: it keeps both hands on the
        deck for its first frames (`stay`) and says so once they have come together."""
        loop = [(d, EVENT + k + 1) for k, d in enumerate(self.downs())] + [(self.spec["whole"], EVENT)]
        return {"loop": loop, "out": [(0.23, EVENT)]}

    # -- the pose
    def place(self, t):
        """The deck's frame in the left hand and in the right one at time t: (middle, l, u, n)."""
        spec = self.spec
        up, k, v = self.lift(t)
        yaw, slope, tilt = spec["lie"][self.stance]
        q = sk.qmul(axis_angle(Y, -yaw), axis_angle(X, -slope))
        l = sk.qrot(q, Z)
        level = unit(cross(Y, l))
        u = sk.qrot(axis_angle(l, -tilt), cross(l, level))
        # knocking the deck square, and the two hands' give
        downs = self.downs()
        knock = kick(t, ((downs[-1] + 0.10, 0.0, 0.0), (downs[-1] + 0.30, 0.0, 0.0)), 0.20)
        wave = 2.0 * math.pi * t / spec["loop"]
        middle = add(self.cam, spec["at"][self.stance])
        middle = add(middle, (0.003 * math.sin(wave), -0.008 * up + 0.004 * math.cos(wave), 0.0))
        middle = add(middle, scale(u, 0.006 * knock))
        turn = axis_angle(Z, 2.0 * math.sin(wave) - 3.0 * up)
        l, u = sk.qrot(turn, l), sk.qrot(turn, u)
        n = cross(l, u)
        left = (middle, l, u, n)
        # the pack goes up out of the left hand, a little towards the thumb and leaning
        high = spec["high"] * (1.0 - 0.08 * max(k, 0))
        lean = sk.qmul(axis_angle(l, -7.0 * up), axis_angle(n, 9.0 * up))
        right = (add(middle, add(scale(u, high * up), scale(n, 0.010 * math.sin(math.pi * min(1.0, up * 1.3)) if up else 0.0))),
                 sk.qrot(lean, l), sk.qrot(lean, u), sk.qrot(lean, n))
        return left, right

    def thumb(self, t):
        """How far from the pile's middle the left thumb's pad is: on the packs left while
        the right hand is up, out of its way as it comes down, on the whole deck under it."""
        whole = DECK[2] / 2.0
        up, k, v = self.lift(t)
        if k < 0:
            return whole
        on = -whole + (k + 1) * DECK[2] / CUTS
        if v < 0.45:
            return whole + (on - whole) * smooth(v / 0.35)
        if v < 0.80:
            return on + (whole + 0.014 - on) * smooth((v - 0.45) / 0.35)
        return whole + 0.014 * (1.0 - smooth((v - 0.80) / 0.20))

    def raised(self, t):
        key = round(t, 5)
        if key in self.known:
            return self.known[key]
        left, right = self.place(t)
        pose = dict(self.up)
        # the right hand
        m, l, u, n = self.right
        q = sk.qnorm(sk.qmul(quat_from_axes(right[1], right[2], right[3]), sk.qconj(quat_from_axes(l, u, n))))
        self.h.put_hand(pose, "Right", sub(right[0], sk.qrot(q, m)), q, self.spec["pole"])
        # the left hand: its own frame is the right one's with every sign turned
        m, l, u, n = (scale(v, -1.0) for v in self.left)
        q = sk.qnorm(sk.qmul(quat_from_axes(left[1], left[2], left[3]), sk.qconj(quat_from_axes(l, u, n))))
        self.h.put_hand(pose, "Left", sub(left[0], sk.qrot(q, m)), q, self.spec["pole_left"])
        cradle, _ = self.h.touch(self.cradle, "Thumb", self.in_left(0.012, 0.004, self.thumb(t)), look=scale(self.left[3], -1.0))
        # the thing in each hand: the model's X along u, its Y along l
        m, l, u, n = self.right
        dummy = (m, dummy_of(u, l))
        m, l, u, n = (scale(v, -1.0) for v in self.left)
        self.known[key] = pose, (self.fingers, cradle), (dummy, (m, dummy_of(u, l)))
        return self.known[key]

    def frame(self, pose, fingers, dummy, bow):
        out = {}
        for name in ARM:
            out[name] = (None, pose[name][1])
            left = name.replace("Right", "Left")
            out[left] = (None, pose[left][1])
        for side, hand in (("Right", fingers[0]), ("Left", fingers[1])):
            for name in FINGERS:
                out[side + "Hand" + name] = (None, hand[name])
        out["RightHand_Dummy"], out["LeftHand_Dummy"] = dummy
        for name, q in self.bow.items():
            out[name] = (None, anm.slerp(NO_TURN, q, bow))
        return out

    def between(self, k_arm, k_hold, pose, fingers, dummy):
        names = ARM + [n.replace("Right", "Left") for n in ARM]
        mid = {n: (pose[n][0], anm.slerp(self.rest[n][1], pose[n][1], k_arm)) for n in names}
        right = {n: anm.slerp(self.grip_fingers[n], fingers[0][n], k_hold) for n in FINGERS}
        left = {n: anm.slerp(self.rest["LeftHand" + n][1], fingers[1][n], k_hold) for n in FINGERS}
        return self.frame(mid, (right, left), (blend(self.grip_dummy, dummy[0], k_hold), dummy[1]), k_arm)


CARD_AT = {"erc": (0.02, -0.10, 0.30), "cro": (0.02, -0.10, 0.27), "pne": (0.03, -0.05, 0.27)}
CARD_PHI = {"erc": 42.0, "cro": 55.0, "pne": 58.0}
PLAY_AT = {"erc": (0.10, -0.145, 0.34), "cro": (0.10, -0.13, 0.28)}
PLAY_PHI = {"erc": 50.0, "cro": 60.0}
SHUFFLE_AT = {"erc": (-0.01, -0.135, 0.31), "cro": (-0.01, -0.13, 0.285)}
SHUFFLE_LIE = {"erc": (27.0, 0.0, 28.0), "cro": (27.0, -8.0, 28.0)}
DIE_AT = {"erc": (0.01, -0.06, 0.185), "cro": (0.01, -0.06, 0.185), "pne": (0.015, -0.035, 0.185)}
DIE_PHI = {"erc": -55.0, "cro": -55.0, "pne": -55.0}

# at: the thing's middle from the first-person camera (right, up, ahead), by stance
# roll: its axis leant to the holder's right; phi: how far the palm looks away from him, by
#       stance (more of it where the arm reaches further, or the wrist would break)
# pole: the elbow's way; look: how far the head is bowed over the thing, for those who watch
# (not lying down); loop: seconds; frames: of the in and the out clip; stay: how many
# more frames the out clip keeps its first pose for
# flicks: (when, how long the spin lasts, how many degrees); nod: the hand's slow tilt
PLAYS = {
    "study_card": dict(kind=Card, grip=CARD_GRIP, stances=("erc", "cro", "pne"), at=CARD_AT, roll=12.0, phi=CARD_PHI,
                       pole=(0.45, -0.9, 0.0), look=10.0, loop=3.4, frames=(20, 18), nod=5.0,
                       flicks=((0.40, 0.80, 540.0), (2.35, 0.50, 180.0))),
    "study_die": dict(kind=Die, grip=DIE_GRIP, stances=("erc", "cro", "pne"), at=DIE_AT, roll=-25.0, phi=DIE_PHI,
                      pole=(0.45, -0.9, 0.0), look=12.0, loop=3.9, frames=(20, 18), nod=2.5, first=0.30, quarter=0.32),
    "twirl": dict(kind=Card, grip=CARD_GRIP, stances=("erc", "cro"), at=PLAY_AT, roll=14.0, phi=PLAY_PHI,
                  pole=(0.45, -0.9, 0.0), look=8.0, loop=3.4, frames=(18, 18), nod=2.0,
                  flicks=((0.10, 0.95, 720.0), (1.17, 0.80, 540.0), (2.09, 1.15, 900.0))),
    # lie: how the deck lies before the holder, by stance (scanned offline for the least bent
    #       wrists): its far end so far to his left, that end so far up, its upper edge leant
    #       so far to his right, so that he sees its back
    # first, lifts, rest: when the right hand is first down, how long each lift takes, how
    #       long it stands down at either end of one; whole: when it has the whole deck again
    "shuffle": dict(kind=Shuffle, grip=DECK_GRIP, stances=("erc", "cro"), at=SHUFFLE_AT, lie=SHUFFLE_LIE,
                    pole=(0.7, -0.7, -0.1), pole_left=(-0.60, -0.80, -0.1), look=16.0, loop=2.7, frames=(20, 18),
                    high=0.062, first=0.10, lifts=(0.38, 0.35, 0.34, 0.34, 0.36), rest=0.045, whole=2.40, stay=8),
}


# The animation sets: the item's own lines over the one-handed set. A play's clips stand in
# for the game's in the slots its action's command plays (OZG_Study.c, OZG_Flourish.c).
SETS = {
    "ozg_card": {"ActionContinuous2.ViewCompass": "study_card", "ActionContinuous.OpenItem": "twirl"},
    "ozg_die": {"ActionContinuous2.ViewCompass": "study_die"},
    "ozg_deck": {"ActionContinuous.OpenItem": "shuffle"},
}
ASI = """AnimSetInstanceSource {
 Template "{F0C651DE8E24A5DE}DZ/anims/workspaces/player/player_main/player_main.ast"
 ParentTemplates {
  "{7324B2E80BB624A1}DZ/anims/workspaces/player/player_main/player_main_1h.asi"
 }
 Lines {
%s }
}
"""
ASI_LINE = """  AnimSetInstanceSource_Line "%s%s.%s" {
   Resource "OpenZone_Games/anims/hands/ozg_%s_%s_%s.anm"
  }
"""


def write_sets(folder):
    for name, slots in SETS.items():
        lines = []
        for slot, play in slots.items():
            for stance in PLAYS[play]["stances"]:
                for part in ("in", "loop", "out"):
                    lines.append(ASI_LINE % (slot, stance.capitalize(), part.capitalize(), play, stance, part))
        with open(os.path.join(folder, name + ".asi"), "w", encoding="ascii", newline="\r\n") as fh:
            fh.write(ASI % "".join(sorted(lines)))
        print("%s.asi: %d lines" % (name, len(lines)))


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", help="comma-separated names (study_card, twirl, ...)")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--sets", default=os.path.dirname(OUT), help="where the .asi go")
    ap.add_argument("--game", default="", help="the game install (default: machine.game of dayz-mcp.local.toml)")
    a = ap.parse_args(argv)
    game = a.game or game_from_profile()
    if not game:
        sys.exit("make_hand_clips: where is the game? --game, or machine.game in dayz-mcp.local.toml")
    hands = Hands(game)
    only = set(a.only.split(",")) if a.only else None
    os.makedirs(a.out, exist_ok=True)
    for name, spec in PLAYS.items():
        if only and name not in only:
            continue
        for stance in spec["stances"]:
            play = spec["kind"](hands, stance, spec)
            pose = play.raised(0.0)[0]
            for part, clip in play.clips().items():
                data = anm.write(clip)
                if anm.write(anm.read(data)) != data:
                    sys.exit("make_hand_clips: %s_%s_%s does not read back as written" % (name, stance, part))
                with open(os.path.join(a.out, "ozg_%s_%s_%s.anm" % (name, stance, part)), "wb") as fh:
                    fh.write(data)
                print("%-11s %s %-4s %3d frames %6d B | wrist bent %2.0f deg" % (name, stance, part, clip.frame_count, len(data), hands.bend(pose)))
    write_sets(a.sets)


if __name__ == "__main__":
    main(sys.argv[1:])
