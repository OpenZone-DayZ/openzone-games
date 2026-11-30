"""The fan's own clips (OpenZone_Games/anims/fan/*.anm), made from the game's clips.

Every pose at a game holds the fan of cards (OZG_Hand) up before the chest, its faces
turned to the holder's eyes. OpenZone_Games/anims/ozg_hand.asi names these clips for the
fan; the game plays them while the fan is in the hands (standing still, the three sitting
gestures, the crouch).

    standing      the one-handed standing idle (and its five idle variants)
    crosslegged   sit A (gesture 14): in, loop, out
    legsout       sit B (gesture 15): in, loop, out
    campfire      the campfire gesture (13), on its empty-handed clips: in, loop, out
    squatting     the crouch: a deep squat built from the standing idle

One more clip squats with the hands empty, for a seated player with no fan (a board or dice
game, cards before the deal): the same squat from the empty-handed standing idle, both
forearms across the knees, the hands as that idle holds them. The game has no squat of its
own; OpenZone_Games/anims/ozg_rest.asi names it for the invisible OZG_Rest, which the server
puts into such a player's empty hands while he squats (the owner, 2026-12-01: "for boards
and dice our own squat without the fan is enough, the other poses can stay the game's").

    ozg_rest_squat   the crouch, empty-handed

How a clip is made (the dayz-modding skill, references/anm-format.md, section 7):

  - the body is the game's clip, every track rebuilt from its floats;
  - the right arm starts from the compass loop's (it holds a thing before the chest on an
    upright torso); two-bone IK takes the wrist where the fan's middle is FAN_FWD in front
    of the eyes and FAN_DOWN below them, the elbow pointing down and out;
  - the hand is turned so the fan's faces look square at the eyes, its top as up as can be.
    The game puts the fan at hand * inverse(grip RightHandOrigin) * grip RightHand_Dummy
    (the grip is the mod's own anims/grips/ozg_grip_fan.anm, the one ozg_hand.asi is
    registered with: tools/make_grips.py makes it, so run that first); on that bone the
    fan's cards rise along +Z and its faces look along +Y (measured on the stand, 2026-11-30);
  - sitting down, the arm comes up over the second half of the clip; getting up, it goes
    down over the first half;
  - RightHand_Dummy is never carried over from the body clip (a clip keying it would take
    the fan away from the hand).

Needs the codec of the `dayz` MCP (dayz-agentic-modding-mcp, assets/anm.py and
assets/skeleton.py): run it with that project's Python, which has the package installed,
or put its src folder on PYTHONPATH. The game is read where it is installed (machine.game
of dayz-mcp.local.toml, or --game); nothing of it is copied.

    <mcp>/.venv/Scripts/python.exe tools/make_fan_clips.py [--only name,..] [--out DIR]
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
    sys.exit("make_fan_clips: the dayz MCP's package is not importable -- run this with the "
             "dayz-agentic-modding-mcp project's Python, or put its src folder on PYTHONPATH")

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
OUT = os.path.join(REPO, "OpenZone_Games", "anims", "fan")

ARM = ["RightShoulder", "RightArm", "RightArmRoll", "RightForeArm", "RightForeArmRoll", "RightHand",
       "RightArmExtra", "RightElbowExtra", "RightForeArmExtra", "RightWristExtra"]
DONOR = "actions/items/p_erc_compass_loop.anm"
GRIP = os.path.join(REPO, "OpenZone_Games", "anims", "grips", "ozg_grip_fan.anm")
FINGER_BONES = ("RightHandThumb", "RightHandIndex", "RightHandMiddle", "RightHandRing", "RightHandPinky")
TOL_T = 0.0005   # metres: keys interpolation rebuilds this closely are dropped
TOL_R = 0.05     # degrees

FAN_FWD = 0.26     # the fan's middle before the eyes (along the head's level look)
FAN_DOWN = 0.28    # below them
FAN_SIDE = 0.03    # to the holder's right
FAN_UP = 0.05      # the fan's middle from its pivot, along the cards
EYE_UP = 0.09      # the eyes from the Head bone: up its X
EYE_FWD = 0.08     # and forward along its Y
ELBOW_OUT = 0.45   # the elbow's way: to the right
ELBOW_DOWN = 0.9   # and down
FOREARM = 0.27     # the forearm's length, about: where the elbow is wanted behind the wrist
POLE_KEEP = 0.25   # how much of the old out-and-down pull stays in the elbow's way
ROLLS = (-60.0, -45.0, -30.0, -15.0, 0.0, 15.0, 30.0, 45.0, 60.0)   # the fan's lean, tried

# name: (the game's body clip, how the held arm comes in)
CLIPS = {
    "ozg_fan_erc_idle": ("moves/1handed/p_1hd_erc_idle_low.anm", "hold"),
    "ozg_fan_sita_in": ("gestures/sit/p_cro_sit_in.anm", "in"),
    "ozg_fan_sita_loop": ("gestures/sit/p_cro_sit_loop.anm", "hold"),
    "ozg_fan_sita_out": ("gestures/sit/p_cro_sit_out.anm", "out"),
    "ozg_fan_sitb_in": ("gestures/sit/p_cro_sit_v2_in.anm", "in"),
    "ozg_fan_sitb_loop": ("gestures/sit/p_cro_sit_v2_loop.anm", "hold"),
    "ozg_fan_sitb_out": ("gestures/sit/p_cro_sit_v2_out.anm", "out"),
    "ozg_fan_campfire_in": ("gestures/campfire/p_campfire_getIn.anm", "in"),
    "ozg_fan_campfire_loop": ("gestures/campfire/p_campfire_idle01.anm", "hold"),
    "ozg_fan_campfire_out": ("gestures/campfire/p_campfire_getOut.anm", "out"),
    "ozg_fan_squat": ("moves/1handed/p_1hd_erc_idle_low.anm", "squat"),
    # no fan: the empty-handed idle lends relaxed hands and fingers
    "ozg_rest_squat": ("moves/unarmed/p_erc_idle.anm", "squat_empty"),
}

# the squat (built from the standing idle: the game's crouch has one foot back on its toes)
PELVIS_H = 0.35     # the squat, as SFP's gop-style squat stands (looked at, 2026-11-30;
PELVIS_BACK = 0.12  # nothing of it copied): the pelvis low and behind the heels,
PELVIS_TILT = 25.0  # tilted forward,
SPINE_BACK = 3.0    # the back leaning forward some 17 degrees,
FEET_APART = 0.185  # the feet wide,
FEET_AHEAD = 0.12   # under the body, ahead of the pelvis,
TOES_OUT = 25.0     # turned out,
KNEE_OUT = 0.7      # the knees forward and wide


# ------------------------------------------------------------------------ small vectors

def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def scale(a, s):
    return tuple(x * s for x in a)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def unit(a):
    n = math.sqrt(dot(a, a))
    return scale(a, 1.0 / n) if n else a


def arc(u, v):
    """The shortest rotation taking unit u to unit v."""
    c = cross(u, v)
    w = 1.0 + dot(u, v)
    if w < 1e-6:
        p = cross(u, (1.0, 0.0, 0.0))
        if dot(p, p) < 1e-6:
            p = cross(u, (0.0, 1.0, 0.0))
        p = unit(p)
        return (p[0], p[1], p[2], 0.0)
    return sk.qnorm((c[0], c[1], c[2], w))


def axis_angle(axis, deg):
    h = math.radians(deg) / 2
    u = unit(axis)
    return (u[0] * math.sin(h), u[1] * math.sin(h), u[2] * math.sin(h), math.cos(h))


def quat_from_axes(x, y, z):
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


# ------------------------------------------------------------------------ the pose maker

class Maker:
    def __init__(self, game):
        self.game = game
        self.skel = sk.load_game_skeleton(game)
        self.donor = self.clip(DONOR)
        with open(GRIP, "rb") as fh:
            grip = anm.read(fh.read())
        self.grip_rel = sk.grip_relative(grip)
        # the hand that holds the fan: the grip's fingers, in every clip (a sitting
        # clip's own fingers lie open and would let the fan go)
        self.fingers = {b.name: tuple(b.sample(0)["r"]) for b in grip.bones
                        if b.name.startswith(FINGER_BONES) and b.sample(0)["r"]}
        self.held = {}
        for name in ARM:
            b = self.donor.bone(name)
            if b.flags & anm.FLAG_ADDITIVE:
                raise SystemExit("the donor's %s is additive" % name)
            self.held[name] = b.sample(0)["r"]
        bind = sk.world_pose(self.skel, sk.local_pose(self.skel, None, 0))
        self.bind_feet = {s: (sk.qrot(sk.HALF_TURN_Y, bind[s + "Foot"][0]),
                              sk.qmul(sk.HALF_TURN_Y, bind[s + "Foot"][1])) for s in ("Left", "Right")}
        self.bind_rot = {n: sk.qnorm(sk.qmul(sk.HALF_TURN_Y, bind[n][1]))
                         for n in ("Pelvis", "Spine", "Spine1", "Spine2", "Spine3", "Neck", "Neck1", "Head")
                         if n in self.skel.index}

    def clip(self, path):
        return anm.read(sk.game_entry(self.game, sk.PLAYER_CLIPS[0], path.replace("/", "\\")))

    def parent(self, bone):
        return self.skel.names[self.skel.parents[self.skel.index[bone]]]

    def world(self, pose):
        return sk.world_pose(self.skel, pose)

    def set_world_rotation(self, pose, bone, q):
        w = self.world(pose)
        pose[bone] = (pose[bone][0], sk.qnorm(sk.qmul(sk.qconj(w[self.parent(bone)][1]), q)))

    def turn_world(self, pose, bone, delta):
        w = self.world(pose)
        self.set_world_rotation(pose, bone, sk.qnorm(sk.qmul(delta, w[bone][1])))

    # -- where the fan is
    def eyes(self, w):
        ht, hq = w["Head"]
        return add(ht, add(scale(sk.qrot(hq, (1, 0, 0)), EYE_UP), scale(sk.qrot(hq, (0, 1, 0)), EYE_FWD)))

    def look_frame(self, w):
        fwd = sk.qrot(w["Head"][1], (0, 1, 0))
        fwd = unit((fwd[0], 0.0, fwd[2]))
        up = (0.0, 1.0, 0.0)
        return fwd, up, unit(cross(up, fwd))

    def fan_target(self, w):
        fwd, up, right = self.look_frame(w)
        e = self.eyes(w)
        return add(add(add(e, scale(fwd, FAN_FWD)), scale(up, -FAN_DOWN)), scale(right, FAN_SIDE))

    def fan_frame(self, hand_world):
        dummy = sk.tmul(hand_world, self.grip_rel)
        top = sk.qrot(dummy[1], (0, 0, 1))
        return dummy, add(dummy[0], scale(top, FAN_UP))

    def facing_hand(self, w, roll=0.0):
        hand_t, hand_q = w["RightHand"]
        e = self.eyes(w)
        for _ in range(4):
            _, middle = self.fan_frame((hand_t, hand_q))
            faces = unit(sub(e, middle))
            top = unit(sub((0.0, 1.0, 0.0), scale(faces, faces[1])))
            if roll:
                top = unit(sk.qrot(axis_angle(faces, roll), top))
            dummy_q = quat_from_axes(cross(faces, top), faces, top)
            hand_q = sk.qnorm(sk.qmul(dummy_q, sk.qconj(self.grip_rel[1])))
        return sk.qnorm(sk.qmul(sk.qconj(w["RightForeArmRoll"][1]), hand_q))

    def two_bone(self, pose, root, mid, end, target, pole):
        w = self.world(pose)
        a, b, c = w[root][0], w[mid][0], w[end][0]
        l1 = math.sqrt(dot(sub(b, a), sub(b, a)))
        l2 = math.sqrt(dot(sub(c, b), sub(c, b)))
        to = sub(target, a)
        d = max(abs(l1 - l2) + 1e-4, min(l1 + l2 - 1e-4, math.sqrt(dot(to, to))))
        n = unit(to)
        along = (l1 * l1 - l2 * l2 + d * d) / (2 * d)
        h = math.sqrt(max(0.0, l1 * l1 - along * along))
        p = unit(sub(pole, scale(n, dot(pole, n))))
        joint = add(add(a, scale(n, along)), scale(p, h))
        reach = add(a, scale(n, d))
        self.set_world_rotation(pose, root, sk.qnorm(sk.qmul(arc(unit(sub(b, a)), unit(sub(joint, a))), w[root][1])))
        w = self.world(pose)
        b1, c1 = w[mid][0], w[end][0]
        self.set_world_rotation(pose, mid, sk.qnorm(sk.qmul(arc(unit(sub(c1, b1)), unit(sub(reach, b1))), w[mid][1])))

    def hold_fan(self, pose, roll=0.0):
        """The arm holding the fan before the eyes, the fan leant `roll` degrees round the
        line of sight. The elbow goes where the hand's own axis points back to (its +X), so
        the forearm runs on into the hand and the wrist stays near straight, as a hand that
        holds cards up to be read does (the owner, 2026-11-30, with photographs)."""
        for name in ARM:
            if name != "RightHand":
                pose[name] = (pose[name][0], self.held[name])
        for _ in range(4):
            pose["RightHand"] = (pose["RightHand"][0], self.facing_hand(self.world(pose), roll))
            w = self.world(pose)
            _, middle = self.fan_frame(w["RightHand"])
            offset = sub(middle, w["RightHand"][0])
            target = sub(self.fan_target(w), offset)
            back = sk.qrot(w["RightHand"][1], (1.0, 0.0, 0.0))
            elbow = add(target, scale(back, FOREARM))
            _fwd, _up, right = self.look_frame(w)
            # the hand's way first; a little of the old pull out and down keeps the elbow
            # off the chest where the hand's way would put it there
            pole = add(unit(sub(elbow, w["RightArm"][0])), scale(add(scale(right, ELBOW_OUT), (0.0, -ELBOW_DOWN, 0.0)), POLE_KEEP))
            self.two_bone(pose, "RightArm", "RightForeArm", "RightHand", target, pole)
        pose["RightHand"] = (pose["RightHand"][0], self.facing_hand(self.world(pose), roll))
        self.split_twist(pose)
        return pose

    def split_twist(self, pose):
        """Half of the hand's turn round the forearm into the forearm's roll bone."""
        t, q = pose["RightHand"]
        angle = math.degrees(2.0 * math.atan2(q[0], q[3]))
        if angle > 180.0:
            angle -= 360.0
        if angle < -180.0:
            angle += 360.0
        half = axis_angle((1.0, 0.0, 0.0), angle / 2.0)
        rt, rq = pose["RightForeArmRoll"]
        pose["RightForeArmRoll"] = (rt, sk.qnorm(sk.qmul(rq, half)))
        pose["RightHand"] = (t, sk.qnorm(sk.qmul(sk.qconj(half), q)))

    def wrist_bend(self, pose):
        w = self.world(pose)
        fore = unit(sub(w["RightHand"][0], w["RightForeArm"][0]))
        hand = sk.qrot(w["RightHand"][1], (-1.0, 0.0, 0.0))
        return math.degrees(math.acos(max(-1.0, min(1.0, dot(fore, hand)))))

    def best_roll(self, pose):
        """The lean of the fan, from ROLLS, that leaves the wrist straightest."""
        best = None
        for roll in ROLLS:
            trial = self.hold_fan(dict(pose), roll)
            w = self.world(trial)
            elbow = w["RightForeArm"][0]
            # an elbow above the shoulder or across the chest is out
            if elbow[1] > w["RightArm"][0][1] or elbow[0] < w["Spine3"][0][0]:
                continue
            bend = self.wrist_bend(trial)
            if best is None or bend < best[0]:
                best = (bend, roll)
        return best[1] if best else 0.0

    def squat(self, pose):
        w = self.world(pose)
        pel = w["Pelvis"][0]
        rt, rq = w[self.parent("Pelvis")]
        pose["Pelvis"] = (sk.qrot(sk.qconj(rq), sub((pel[0], PELVIS_H, pel[2] - PELVIS_BACK), rt)), pose["Pelvis"][1])
        # square hips first: the standing idle stands on one leg, its pelvis rolled, and
        # the squat came out lopsided (one knee higher and less bent)
        for n in ("Pelvis", "Spine", "Spine1", "Spine2", "Spine3", "Neck", "Neck1", "Head"):
            if n in self.bind_rot:
                self.set_world_rotation(pose, n, self.bind_rot[n])
        self.turn_world(pose, "Pelvis", axis_angle((1.0, 0.0, 0.0), PELVIS_TILT))
        self.turn_world(pose, "Spine", axis_angle((1.0, 0.0, 0.0), -SPINE_BACK))
        for side, sign in (("Left", -1.0), ("Right", 1.0)):
            ft, fq = self.bind_feet[side]
            spot = (pel[0] + sign * FEET_APART, ft[1], pel[2] - PELVIS_BACK + FEET_AHEAD)
            self.two_bone(pose, side + "UpLeg", side + "Leg", side + "Foot", spot, (sign * KNEE_OUT, 0.0, 1.0))
            self.set_world_rotation(pose, side + "Foot", sk.qnorm(sk.qmul(axis_angle((0.0, 1.0, 0.0), sign * TOES_OUT), fq)))
        knee = self.world(pose)["LeftLeg"][0]
        # the left forearm across the left knee, the hand hanging before the body
        self.two_bone(pose, "LeftArm", "LeftForeArm", "LeftHand", add(knee, (0.18, 0.03, 0.17)), (-0.8, -0.3, 0.2))
        return pose

    def rest_right(self, pose):
        """No fan: the right forearm across the right knee, as the left lies on the left."""
        knee = self.world(pose)["RightLeg"][0]
        self.two_bone(pose, "RightArm", "RightForeArm", "RightHand", add(knee, (-0.18, 0.03, 0.17)), (0.8, -0.3, 0.2))
        return pose

    # -- one clip
    def make(self, source, mode):
        base = self.clip(source)
        n = base.frame_count
        changed = list(ARM)
        squatting = mode in ("squat", "squat_empty")
        held = mode != "squat_empty"   # the fan in the right hand, its grip's fingers round it
        if squatting:
            changed += ["LeftArm", "LeftForeArm", "Pelvis", "Spine", "LeftUpLeg", "LeftLeg", "LeftFoot",
                        "RightUpLeg", "RightLeg", "RightFoot"]
            changed += [n for n in ("Spine1", "Spine2", "Spine3", "Neck", "Neck1", "Head") if n in self.skel.index]
        keys = {name: {"t": [], "r": []} for name in changed}
        self.roll = 0.0
        if held:
            # one lean of the fan for the whole clip, chosen where the fan is held fully up
            # (the last frame of a sitting down, the first of a getting up)
            at = n - 1 if mode == "in" else 0
            sample = sk.local_pose(self.skel, base, at)
            if squatting:
                sample = self.squat(sample)
            self.roll = self.best_roll(sample)
        for f in range(n):
            pose = sk.local_pose(self.skel, base, f)
            base_r = {name: pose[name][1] for name in changed}
            if squatting:
                pose = self.squat(pose)
            if held:
                pose = self.hold_fan(pose, self.roll)
            else:
                pose = self.rest_right(pose)
            w = weight(mode, f, n)
            for name in changed:
                keys[name]["t"].append((f, pose[name][0]))
                keys[name]["r"].append((f, anm.slerp(base_r[name], pose[name][1], w)))
        out = []
        names = base.names()
        for b in base.bones:
            if b.name in changed or b.name == "RightHand_Dummy" or (held and b.name in self.fingers):
                continue
            out.append(rebuild(b, n, base.version))
        if held:
            for name, q in self.fingers.items():
                out.append(anm.Bone.from_keys(name, n, r=[(0, q), (max(1, n - 1), q)]))
        for name in changed:
            r = anm.reduce_keys(anm.continuous_quats(keys[name]["r"]), TOL_R, True)
            t = None
            flags = 0
            if name in names:
                src = base.bone(name)
                flags = src.flags & ~(anm.FLAG_NO_TRANSLATION | anm.FLAG_NO_ROTATION)
                if len(src.t):
                    t = anm.reduce_keys(keys[name]["t"], TOL_T, False)
            if not t:
                flags |= anm.FLAG_NO_TRANSLATION
            out.append(anm.Bone.from_keys(name, n, t=t, r=r, flags=flags))
        return anm.Clip.new(out, fps=base.fps, version=6,
                            events=None if base.events is None else list(base.events))

    def report(self, clip):
        """faces-to-eyes angle, top tilt from up, distance to the eyes: at the last frame."""
        w = self.world(sk.local_pose(self.skel, clip, clip.frame_count - 1))
        dummy, middle = self.fan_frame(w["RightHand"])
        faces = sk.qrot(dummy[1], (0, 1, 0))
        top = sk.qrot(dummy[1], (0, 0, 1))
        to_eye = sub(self.eyes(w), middle)
        ang = lambda a, b: math.degrees(math.acos(max(-1.0, min(1.0, dot(unit(a), unit(b))))))  # noqa: E731
        return ang(faces, to_eye), ang(top, (0.0, 1.0, 0.0)), math.sqrt(dot(to_eye, to_eye))


def smooth(u):
    u = 0.0 if u < 0 else 1.0 if u > 1 else u
    return u * u * (3 - 2 * u)


def weight(mode, f, n):
    """How much of the held arm is on at frame f of n."""
    last = max(n - 1, 1)
    if mode == "in":
        return smooth((f - 0.45 * last) / (0.5 * last))
    if mode == "out":
        return 1.0 - smooth((f - 0.05 * last) / (0.5 * last))
    return 1.0


def keys_of(track, n, tol, rot):
    if not len(track):
        return None
    dense = [(f, anm.sample(track, f, rot)) for f in range(n)]
    if rot:
        dense = anm.continuous_quats(dense)
    return anm.reduce_keys(dense, tol, rot)


def rebuild(b, n, version):
    t = keys_of(b.t, n, TOL_T, False)
    r = keys_of(b.r, n, TOL_R, True)
    s = keys_of(b.s, n, TOL_T, False) if version == 6 else None
    flags = b.flags & ~(anm.FLAG_NO_TRANSLATION | anm.FLAG_NO_ROTATION)
    if not t:
        flags |= anm.FLAG_NO_TRANSLATION
    if not r:
        flags |= anm.FLAG_NO_ROTATION
    return anm.Bone.from_keys(b.name, n, t=t, r=r, s=s, flags=flags)


def game_from_profile():
    path = os.path.join(REPO, "dayz-mcp.local.toml")
    if not os.path.isfile(path):
        return ""
    with open(path, encoding="utf-8") as fh:
        m = re.search(r'^\s*game\s*=\s*"([^"]+)"', fh.read(), re.M)
    return m.group(1) if m else ""


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", help="comma-separated clip names")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--game", default="", help="the game install (default: machine.game of dayz-mcp.local.toml)")
    a = ap.parse_args(argv)
    game = a.game or game_from_profile()
    if not game:
        sys.exit("make_fan_clips: where is the game? --game, or machine.game in dayz-mcp.local.toml")
    maker = Maker(game)
    only = set(a.only.split(",")) if a.only else None
    os.makedirs(a.out, exist_ok=True)
    for name, (source, mode) in CLIPS.items():
        if only and name not in only:
            continue
        clip = maker.make(source, mode)
        data = anm.write(clip)
        if anm.write(anm.read(data)) != data:
            sys.exit("make_fan_clips: %s does not read back as written" % name)
        with open(os.path.join(a.out, name + ".anm"), "wb") as fh:
            fh.write(data)
        if mode == "squat_empty":
            w = maker.world(sk.local_pose(maker.skel, clip, 0))
            print("%-22s %-11s %3d frames %6d B | pelvis %.2f m up | hands R (%+.2f %+.2f %+.2f) L (%+.2f %+.2f %+.2f), knees R (%+.2f %+.2f %+.2f) L (%+.2f %+.2f %+.2f)"
                  % (name, mode, clip.frame_count, len(data), w["Pelvis"][0][1], *w["RightHand"][0], *w["LeftHand"][0],
                     *w["RightLeg"][0], *w["LeftLeg"][0]))
            continue
        faces, tilt, dist = maker.report(clip)
        at = clip.frame_count - 1 if mode != "out" else 0
        bend = maker.wrist_bend(sk.local_pose(maker.skel, clip, at))
        print("%-22s %-5s %3d frames %6d B | fan leant %+3.0f deg | held: faces to the eyes %5.1f deg, top %5.1f deg from up, %.2f m away, wrist bent %4.1f deg"
              % (name, mode, clip.frame_count, len(data), maker.roll, faces, tilt, dist, bend))


if __name__ == "__main__":
    main(sys.argv[1:])
