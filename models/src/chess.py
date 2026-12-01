"""The six pieces of the classic chess set (boards and dice design §3.2, §15): Poly Haven's
"Chess Set" by Riley Queen (CC0), reduced by chess_polyhaven.py into chess_classic.obj.

    blender -b -t 4 --python models/src/chess.py [-- --no-preview]

Builds models/src/chess_<k>.blend for k in k q r b n p and renders models/preview/chess_<k>.png.
The models they become are OpenZone_Games\\models\\chess\\ozg_chess_<k>.p3d (models/README.md).

Sizes are the game's: X to the right, Y up, Z forward, metres. A piece STANDS in its model
as it stands on the board, the middle of its base at the origin; rotationFlags 0 keeps it
so on the ground. One model a kind: the colour is the hidden selection `camo`, the set's
white or black picture (OZG_Chess_Classic_w*, _b*), which lie on a piece the same way. The
knight looks towards +Z and the king's cross spreads along X.

The faces are smooth, and each corner has the normal chess_classic.obj gives it: the set's
own. The set has no hard edge, and neither has the model (it prints 0 sharp edges): the
steps of the base, the rook's battlements and the cross take their edges from narrow
faces, as on the set.
"""
import os
import sys

from mathutils import Vector

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ozg_kit as kit  # noqa: E402

TEXTURE = kit.MOD + r"\models\chess\data\ozg_chess_white_co.paa"
MATERIAL = kit.MOD + r"\models\chess\data\ozg_chess.rvmat"
SOURCE = os.path.join(kit.SRC, "chess_classic.obj")
MASS = {"p": 0.015, "r": 0.025, "b": 0.022, "q": 0.03, "k": 0.035, "n": 0.022}


def read_pieces(path):
    """{kind: [(three Blender points, three uvs, three normals), ...]} from the OBJ
    chess_polyhaven.py writes."""
    points, uvs, normals, pieces = [], [], [], {}
    kind = None
    with open(path) as f:
        for line in f:
            word, _, rest = line.strip().partition(" ")
            if word == "o":
                kind = rest
                pieces[kind] = []
            elif word == "v":
                points.append(Vector([float(x) for x in rest.split()]))
            elif word == "vt":
                uvs.append(tuple(float(x) for x in rest.split()))
            elif word == "vn":
                normals.append(Vector([float(x) for x in rest.split()]).normalized())
            elif word == "f":
                corners = [c.split("/") for c in rest.split()]
                pieces[kind].append(([points[int(v) - 1] for v, _, _ in corners],
                                     [uvs[int(t) - 1] for _, t, _ in corners],
                                     [normals[int(n) - 1] for _, _, n in corners]))
    return pieces


def piece(kind, faces):
    mat = kit.material("pieces", TEXTURE, MATERIAL,
                       image=kit.source("chess", "data", "ozg_chess_white_co.png"),
                       normal=kit.source("chess", "data", "ozg_chess_nohq.png"),
                       colour=(0.85, 0.83, 0.78), rough=0.4)
    lod = kit.Lod()
    dropped = 0
    kept = []
    for pts, uvs, normals in faces:
        if len({tuple(round(c, 6) for c in p) for p in pts}) < 3:
            dropped += 1
            continue
        a, b, c = pts
        try:
            face = lod.face("body", [kit.G(p) for p in pts], uvs, kit.G((b - a).cross(c - a)), mat)
        except ValueError:                   # the same face twice
            dropped += 1
            continue
        face.smooth = True
        kept.append((pts, normals))
    lod.select("camo")
    ob = lod.finish("ozg_chess_%s 1" % kind, kit.VISUAL, 1)
    mesh = ob.data
    if len(mesh.polygons) != len(kept):
        sys.exit("%s: %d faces made, %d in the model" % (kind, len(kept), len(mesh.polygons)))
    # Each corner takes the normal of the face's point it stands on (the faces keep their order).
    corner = [None] * len(mesh.loops)
    for poly, (pts, normals) in zip(mesh.polygons, kept):
        for li in poly.loop_indices:
            co = mesh.vertices[mesh.loops[li].vertex_index].co
            k = min(range(3), key=lambda i: (pts[i] - co).length_squared)
            if (pts[k] - co).length > 1e-6:
                sys.exit("%s: a corner of the model is no point of its face" % kind)
            corner[li] = normals[k]
    mesh.normals_split_custom_set(corner)
    sharp = sum(1 for e in mesh.edges if e.use_edge_sharp)
    print("%s: %d faces, %d dropped, %d sharp edges" % (kind, len(faces) - dropped, dropped, sharp))


def bounds(faces):
    """The box round the piece in the game's axes, its bottom at Y = 0."""
    pts = [kit.G(p) for f in faces for p in f[0]]
    lo = [min(p[i] for p in pts) for i in range(3)]
    hi = [max(p[i] for p in pts) for i in range(3)]
    lo[1] = 0.0
    return tuple(lo), tuple(hi)


def main():
    pieces = read_pieces(SOURCE)
    for kind in ("k", "q", "r", "b", "n", "p"):
        kit.start()
        piece(kind, pieces[kind])
        lo, hi = bounds(pieces[kind])
        h = hi[1]
        kit.geometry("ozg_chess_%s geometry" % kind, kit.GEOMETRY, lo, hi, MASS[kind], (("autocenter", "0"),))
        kit.geometry("ozg_chess_%s view" % kind, kit.VIEW_GEOMETRY, lo, hi)
        kit.geometry("ozg_chess_%s fire" % kind, kit.FIRE_GEOMETRY, lo, hi,
                     mat=kit.penetration_material(r"dz\data\data\penetration\wood.rvmat"))
        m = 0.002
        # The inventory looks at the knight from its left, so that its muzzle points left
        # as in the table window; at the others from in front.
        view = (-0.16, h * 0.75, 0.03) if kind == "n" else (0.03, h * 0.75, 0.16)
        kit.memory("ozg_chess_%s memory" % kind, (
            ("boundingbox_min", (lo[0] - m, -0.001, lo[2] - m)),
            ("boundingbox_max", (hi[0] + m, h + 0.001, hi[2] + m)),
            ("invView", view),
            ("ce_center", (0.0, h / 2.0, 0.0)),
            ("ce_radius", (h / 2.0 + 0.01, 0.0, 0.0)),
        ))
        kit.save("chess_%s" % kind)
        if kit.wants_preview():
            kit.preview("chess_%s" % kind, (0.0, h / 2.0, 0.0), yaw=250.0 if kind == "n" else 200.0, pitch=12.0,
                        distance=0.28)


main()
