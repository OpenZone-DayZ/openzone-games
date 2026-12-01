"""A fan of up to sixteen playing cards as held in one hand.

    blender -b -t 4 --python models/src/hand.py [-- --no-preview]

Builds models/src/hand.blend from nothing and renders models/preview/hand.png.
The model it becomes is OpenZone_Games\\models\\hand\\ozg_hand.p3d (models/README.md).

Sizes are the game's: X to the right, Y up, Z forward, metres. The fan is drawn in a
frame of its own: the pivot, where the fingers hold it, is the origin; the cards rise
towards +Y, the fan spreads along X, the backs look towards +Z and the faces towards
-Z, where the holder's eyes are. card1 is the holder's leftmost card (at -X) and card16
his rightmost; each card lies over its left neighbour, the way a fan is held so that
every card's corner shows.

The places are built standing straight up, one over another; each is a bone (slotN: its
back and its face) that model.cfg turns about fan_axis, the pivot, through -90..+90
degrees. The game sets every place's angle from the count it holds (OZG_Hand.OZG_Turn):
12 degrees between neighbours while the fan fits in 120 degrees, past that 120 degrees
shared out (game in the world design §4.4). This script writes that model.cfg. BACKS, TURN and SHIFT then say how that stands in the model,
and so in the hand: the model is that frame when they are "+Z" and zeros.

Each card's back is selection cardN and wears the deck sheet's back; its face is
selection faceN and wears a single card's whole picture, as the card item does.

The game's own Paper, whose pose a fan may borrow, stands the same way: a sheet 0.22
wide along X and 0.29 high along Y, thin along Z, with its MIDDLE at the origin (read off
dz\\gear\\consumables\\Paper.p3d). So in that pose the fan's pivot is where the middle
of the sheet would be.
"""
import math
import os
import sys

sys.dont_write_bytecode = True      # no __pycache__ beside the sources
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ozg_kit as kit  # noqa: E402

BACKS = "+Z"                # where the backs look: "+Z", or "-Z" (the fan turned half round the vertical axis)
TURN = (0.0, 0.0, 0.0)      # then, degrees: yaw (clockwise seen from above), tilt (the top goes towards +Z),
#                             lean (the top goes towards +X); it is leaned first, then tilted, then turned
SHIFT = (0.0, 0.0, 0.0)     # then moved, metres along X, Y, Z: the pivot leaves the origin by this much

CARDS = 16
STEP = 12.0                 # the preview's angle only: the game turns the places itself
PIVOT_UP = 0.012            # the pivot, up from a card's bottom edge on its middle line
# The stack's depth. The grip (tools/make_grips.py, ozg_grip_fan) pinches the fan
# between the index finger, whose side touches the cards' plane z = 0 from behind, and
# the thumb's pad about 2 mm in front of it; a card behind the finger's skin shows the
# finger through it (the owner saw it through fans of one to six, 2026-12-01: the
# first fan's eight places, centred on z = 0, had the same flaw for short hands). So
# every place lies in front of the finger and behind the thumb, from BACK_DEPTH (the
# first place) to FRONT_DEPTH (the last), each card a hair thick. The game fills the
# LAST places (OZG_Hand.FirstPlace): a short hand lies against the thumb.
BACK_DEPTH = -0.00085       # z of the first place: in front of the index finger's skin
FRONT_DEPTH = -0.00195      # z of the last place: behind the thumb's pad
GAP = (BACK_DEPTH - FRONT_DEPTH) / (CARDS - 1)   # each place this much nearer the holder
THICK = 0.00003             # between the two sides of one card

MASS = 0.05                 # kg

# What a face wears in the model (the config and the script put on others): a single
# card's picture of the classic deck and the single card's material.
FACE_TEXTURE = kit.MOD + r"\data\cards\classic\ozg_classic_As_co.paa"
CARD_MATERIAL = kit.MOD + r"\data\cards\ozg_card.rvmat"


def pose():
    return kit.Pose(TURN[0], TURN[1], TURN[2], SHIFT, backwards=(BACKS == "-Z"))


def picture(name):
    path = os.path.join(kit.REPO, "build", "cards", "3d", "classic", name + "_co.png")
    return path if os.path.isfile(path) else ""


def visual():
    sheet = kit.sheet_material()
    # Each face is a single card's whole picture (tools/make_cards.py), as on the card
    # item: the config names a spread of the classic deck's, the script puts on others.
    face_mat = kit.material("fan face", FACE_TEXTURE, CARD_MATERIAL, image=picture("c_As"),
                            colour=(0.95, 0.93, 0.88), rough=0.6)
    lod = kit.Lod(pose())
    w, h = kit.CARD_WIDE, kit.CARD_LONG
    for i in range(CARDS):
        part = "card%d" % (i + 1)
        face = "face%d" % (i + 1)
        slot = "slot%d" % (i + 1)
        # Every place stands straight up; model.cfg turns it about the pivot (slotN).
        right = (1.0, 0.0, 0.0)          # the card's own right, as its holder sees it
        up = (0.0, 1.0, 0.0)
        depth = BACK_DEPTH - i * GAP

        def corner(side, z):
            """The card's bottom corner on the holder's left (-1) or right (+1)."""
            return (side * right[0] * w / 2.0 - up[0] * PIVOT_UP,
                    side * right[1] * w / 2.0 - up[1] * PIVOT_UP,
                    z)

        # The back, as somebody in front of the holder sees it: the holder's right is his left.
        lod.rect(part, corner(+1, depth + THICK / 2.0), (-right[0], -right[1], 0.0), up,
                 w, h, kit.SHEET_BACK, sheet)
        # The face, as the holder sees it: a selection of its own, the whole picture.
        lod.rect(face, corner(-1, depth - THICK / 2.0), right, up, w, h, (0.0, 0.0, 1.0, 1.0), face_mat)
        lod.select(part, part)
        lod.select(face, face)
        lod.select(slot, part, face)
    return lod.finish("ozg_hand 1", kit.VISUAL, 1)


def memory():
    """The axis the places turn about: through the pivot, from the faces' side to the backs'."""
    lod = kit.Lod()
    lod.point("fan_axis_0", (0.0, 0.0, -0.01))
    lod.point("fan_axis_1", (0.0, 0.0, 0.01))
    lod.select("fan_axis", "fan_axis_0", "fan_axis_1")
    return lod.finish("ozg_hand memory", kit.MEMORY, 0)


def write_model_cfg():
    """OpenZone_Games/models/hand/model.cfg: one bone a place, one rotation each (-90..+90 deg)."""
    bones = ", ".join('"slot%d", ""' % (i + 1) for i in range(CARDS))
    sections = ", ".join(['"card%d"' % (i + 1) for i in range(CARDS)] +
                         ['"face%d"' % (i + 1) for i in range(CARDS)])
    lines = [
        "// Model configuration of ozg_hand.p3d. GENERATED by models/src/hand.py",
        "// (write_model_cfg): edit the script, not this file.",
        "//",
        "// A fan of %d places, each a bone (slotN: its back cardN and its face faceN) turning" % CARDS,
        "// about fan_axis, the pivot. Phase 0.5 stands it up; the script (OZG_Hand.OZG_Turn)",
        "// sets each place's phase from the angle it wants, -90..+90 degrees, positive with",
        "// the card's top towards the holder's right. sections[] lets the config and the",
        "// script reach each back and each face.",
        "",
        "class CfgSkeletons",
        "{",
        "\tclass OZG_Hand_Skeleton",
        "\t{",
        "\t\tisDiscrete = 1;",
        "\t\tskeletonInherit = \"\";",
        "\t\tskeletonBones[] = {%s};" % bones,
        "\t};",
        "};",
        "",
        "class CfgModels",
        "{",
        "\tclass ozg_hand",
        "\t{",
        "\t\tskeletonName = \"OZG_Hand_Skeleton\";",
        "\t\tsectionsInherit = \"\";",
        "\t\tsections[] = {%s};" % sections,
        "\t\tclass Animations",
        "\t\t{",
    ]
    for i in range(CARDS):
        n = i + 1
        lines += [
            "\t\t\tclass slot%d" % n,
            "\t\t\t{",
            "\t\t\t\ttype = \"rotation\";",
            "\t\t\t\tsource = \"slot%d\";" % n,
            "\t\t\t\tselection = \"slot%d\";" % n,
            "\t\t\t\taxis = \"fan_axis\";",
            "\t\t\t\tmemory = 1;",
            "\t\t\t\tminValue = 0;",
            "\t\t\t\tmaxValue = 1;",
            "\t\t\t\tangle0 = \"rad 90\";",
            "\t\t\t\tangle1 = \"rad -90\";",
            "\t\t\t};",
        ]
    lines += ["\t\t};", "\t};", "};", ""]
    path = os.path.join(kit.REPO, "OpenZone_Games", "models", "hand", "model.cfg")
    with open(path, "w", encoding="utf-8", newline="\r\n") as fh:
        fh.write("\n".join(lines))
    print("wrote", path)


def main():
    kit.start()
    visual()
    memory()
    write_model_cfg()
    # Something for the engine to weigh and to drop: a box the size of one card standing
    # at the pivot. autocenter = 0 keeps the origin where it is drawn.
    kit.geometry("ozg_hand geometry", kit.GEOMETRY,
                 (-0.03, -PIVOT_UP, -0.005), (0.03, 0.09 - PIVOT_UP, 0.005),
                 MASS, (("autocenter", "0"),), pose=pose())
    kit.save("hand")
    if kit.wants_preview():
        # Two of them for the picture: on the left as the others see it, the backs; on the
        # right the same fan turned round, as its holder sees it. The places stand one
        # over another, straight up: the game turns them (model.cfg).
        import bpy
        fan = bpy.data.objects["ozg_hand 1"]
        twin = fan.copy()
        twin.rotation_euler = (0.0, 0.0, math.pi)
        twin.location = kit.P((-0.11, 0.0, 0.0))
        fan.location = kit.P((0.11, 0.0, 0.0))
        bpy.context.scene.collection.objects.link(twin)
        kit.preview("hand", (0.0, 0.022, 0.0), yaw=180.0, pitch=16.0, distance=0.9, floor_y=-0.12)


main()
