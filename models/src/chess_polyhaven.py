"""The classic chess set from Poly Haven's "Chess Set" by Riley Queen (CC0,
https://polyhaven.com/a/chess_set): one piece of each kind, reduced, for chess.py.

    blender -b -t 4 --python models/src/chess_polyhaven.py -- <chess_set_1k.gltf>

Reads the glTF of the set's 1k download (its textures/ folder beside it) and writes

    models/src/chess_classic.obj                the six pieces, reduced, each corner with its
                                                UV and its normal
    models/chess/data/ozg_chess_white_co.png    the white pieces' picture, PICTURE px
    models/chess/data/ozg_chess_black_co.png    the black pieces' picture: the same layout
    models/chess/data/ozg_chess_nohq.png        the white pieces' normal map, its green
                                                turned over as the game reads it

The pieces are the white ones (piece_<kind>_white, the first of each); the black ones lie
on their picture the same way, which this script checks and prints. Each piece is scaled by
SCALE (the king 58.9 mm high, its base 25.9 mm across, on a square of 35 mm) and stands with
the middle of its base at the origin. The knight looks towards Blender's +Y (the game's +Z),
the king's cross spreads along X, so both show their faces from there.

THE REDUCTION. The set's pieces have 1640 to 4172 triangles, and the glTF splits a point
wherever its UV changes, so each piece comes as 11 to 47 separate patches. They are welded
into one closed surface first. (Until 2026-12-01 they were reduced unwelded: each patch was
cut down on its own, their edges no longer met, and the models had holes.) Then edges are
collapsed, the cheapest first by the quadric error (Garland and Heckbert: a plane for each
face of the set, all of the same weight), always moving a point onto a neighbour, so that
every point left is a point of the set, where the set has it, with its UV and its normal.
A collapse is made only when

- no face turns over, in space or on the picture, or turns by more than MAX_TURN degrees,
  and no two faces fold more than FOLD_SLACK degrees beyond what the set's faces do there;
- a point on a UV seam moves along the seam and a point where seams meet stays, so that no
  face crosses a seam; a point on the ground moves only onto another, so that the piece
  stands on the ground as the set's does;
- the faces left stay within TOLERANCE of the set's surface, and every point of the set
  taken away so far stays within TOLERANCE of them, within UV_SLACK texels (UV_EDGE on a
  seam) of its place on the picture, and under a normal within NORMAL_SLACK degrees of its
  own.

The reduction goes on while any collapse is left, so each piece ends with the fewest
triangles that keep its shape, its picture and its shading (printed for each piece).

THE NORMALS are the set's own, and the set has no hard edge: no point of it carries two
normals. Its steps, the rook's battlements and the cross get their edges from narrow faces,
and those stay, since the normals may not turn by more than NORMAL_SLACK anywhere. The OBJ
carries the normals (vn), and chess.py puts them on the model.

The points are Blender's: X right, Y forward, Z up, metres; the game's (X, Y, Z) is the
(x, z, y) of a point here. Faces go round counter-clockwise seen from outside.
"""
import heapq
import math
import os
import sys
from collections import defaultdict

import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from mathutils.geometry import closest_point_on_tri

HERE = os.path.dirname(os.path.abspath(__file__))
MODELS = os.path.dirname(HERE)
OBJ = os.path.join(HERE, "chess_classic.obj")
DATA = os.path.join(MODELS, "chess", "data")
KINDS = ("k", "q", "r", "b", "n", "p")
NAMES = {"k": "piece_king_%s", "q": "piece_queen_%s", "r": "piece_rook_%s_01", "b": "piece_bishop_%s_01",
         "n": "piece_knight_%s_01", "p": "piece_pawn_%s_01"}
SCALE = 0.62
BASE_BAND = 0.0025           # metres of the original above its lowest point that count as the base
TOLERANCE = 0.00015          # metres a point of the set may lie off the reduced surface
UV_SLACK = 1.0               # texels a point of the set may move on the picture
UV_EDGE = 0.25               # the same for a point on a seam, at the edge of its patch of the picture
NORMAL_SLACK = 15.0          # degrees a point of the set may see its normal turn
MAX_TURN = 60.0              # degrees a face may turn in one collapse
FOLD_SLACK = 30.0            # degrees two faces may fold more than the set's faces where they meet
PICTURE = 512


def baked(ob):
    """The object's mesh in the world, as a new mesh."""
    me = ob.data.copy()
    me.transform(ob.matrix_world)
    return me


def stand(me):
    """Moves the mesh so that the middle of its base is at the origin, and scales it."""
    zs = [v.co.z for v in me.vertices]
    low = min(zs)
    base = [v.co for v in me.vertices if v.co.z < low + BASE_BAND]
    cx = (min(c.x for c in base) + max(c.x for c in base)) / 2.0
    cy = (min(c.y for c in base) + max(c.y for c in base)) / 2.0
    me.transform(Matrix.Scale(SCALE, 4) @ Matrix.Translation((-cx, -cy, -low)))


def turn_to(me, kind):
    """The knight's muzzle towards +Y; the king's cross along X."""
    h = max(v.co.z for v in me.vertices)
    if kind == "n":
        upper = [v.co for v in me.vertices if v.co.z > 0.55 * h]
        tip = max(upper, key=lambda c: c.x * c.x + c.y * c.y)
        angle = math.atan2(tip.y, tip.x)
        me.transform(Matrix.Rotation(math.pi / 2.0 - angle, 4, 'Z'))
        print("knight: the muzzle was at %.1f degrees from +X, turned to +Y" % math.degrees(angle))
    if kind == "k":
        top = [v.co for v in me.vertices if v.co.z > 0.9 * h]
        wide_x = max(c.x for c in top) - min(c.x for c in top)
        wide_y = max(c.y for c in top) - min(c.y for c in top)
        if wide_y > wide_x:
            me.transform(Matrix.Rotation(math.pi / 2.0, 4, 'Z'))
        print("king: the top %.1f mm along X, %.1f along Y%s" % (
            wide_x * 1000, wide_y * 1000, ", turned a quarter" if wide_y > wide_x else ""))


class Piece:
    """The set's piece: its points as the glTF has them (one UV and one normal each), its
    triangles as triples of those points, and for each point its place on the welded surface."""

    def __init__(self, me):
        if any(len(p.vertices) != 3 for p in me.polygons):
            sys.exit("the set's piece is not all triangles")
        self.co = [v.co.copy() for v in me.vertices]
        self.uv = [None] * len(self.co)
        self.normal = [None] * len(self.co)
        uv = me.uv_layers.active.data
        for li, loop in enumerate(me.loops):
            self.uv[loop.vertex_index] = uv[li].uv.copy()
            self.normal[loop.vertex_index] = me.corner_normals[li].vector.normalized()
        self.faces = [tuple(p.vertices) for p in me.polygons]
        places = {}
        self.at = [places.setdefault(tuple(round(c, 9) for c in co), len(places)) for co in self.co]
        copies = defaultdict(int)
        for w in self.at:
            copies[w] += 1
        self.on_seam = [copies[w] > 1 for w in self.at]
        self.patches = len(self._patches())
        self.bvh = BVHTree.FromPolygons(self.co, self.faces)

    def _patches(self):
        root = list(range(len(self.co)))

        def find(i):
            while root[i] != i:
                root[i] = root[root[i]]
                i = root[i]
            return i
        for f in self.faces:
            for i in f[1:]:
                root[find(i)] = find(f[0])
        return {find(i) for i in range(len(self.co))}


def collapsed(piece):
    """The triangles left after collapsing edges (THE REDUCTION), as triples of the set's points."""
    at, co, uv, normal = piece.at, piece.co, piece.uv, piece.normal
    count = max(at) + 1
    where = [None] * count
    for i, w in enumerate(at):
        where[w] = co[i]
    faces = [list(f) for f in piece.faces]
    alive = [True] * len(faces)
    riders = [[] for _ in faces]             # the set's points taken away, each on the face nearest it
    around = [set() for _ in range(count)]
    for fi, f in enumerate(faces):
        for i in f:
            around[at[i]].add(fi)
    quadric = [[0.0] * 10 for _ in range(count)]
    for f in piece.faces:
        a, b, c = (co[i] for i in f)
        n = (b - a).cross(c - a)
        if n.length < 1e-20:
            continue
        x, y, z = n.normalized()
        d = -(x * a.x + y * a.y + z * a.z)
        q = (x * x, x * y, x * z, x * d, y * y, y * z, y * d, z * z, z * d, d * d)
        for i in f:
            mine = quadric[at[i]]
            for k in range(10):
                mine[k] += q[k]
    stamp = [0] * count
    gone = [False] * count
    turn = math.cos(math.radians(MAX_TURN))
    bend = math.radians(NORMAL_SLACK)
    fold_slack = math.radians(FOLD_SLACK)

    def corner(fi, w):
        return next(i for i in faces[fi] if at[i] == w)

    def same(i, j):
        return i == j or (uv[i] - uv[j]).length < 1e-6

    def shared(a, b):
        return [fi for fi in around[a] if fi in around[b]]

    def seam(a, b):
        fs = shared(a, b)
        return len(fs) != 2 or not (same(corner(fs[0], a), corner(fs[1], a)) and
                                    same(corner(fs[0], b), corner(fs[1], b)))

    def neighbours(w):
        return {at[i] for fi in around[w] for i in faces[fi]} - {w}

    def fans(a):
        """The faces at a, in groups that meet across edges that are not seams."""
        root = {fi: fi for fi in around[a]}

        def find(x):
            while root[x] != x:
                x = root[x]
            return x
        for x in neighbours(a):
            fs = shared(a, x)
            if len(fs) == 2 and not seam(a, x):
                root[find(fs[0])] = find(fs[1])
        groups = defaultdict(list)
        for fi in around[a]:
            groups[find(fi)].append(fi)
        return list(groups.values())

    def normal_of(f):
        p, q, r = (where[at[i]] for i in f)
        return (q - p).cross(r - p)

    def uv_area(f):
        p, q, r = (uv[i] for i in f)
        return (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x)

    def plan(a, b):
        """What collapsing a onto b changes: [(face, its new corners)], and each group of faces
        at a with a's own point on that side; None when it may not be done."""
        if where[a].z < 1e-6 <= where[b].z:
            return None
        edge = shared(a, b)
        if len(edge) != 2:
            return None
        seams = [x for x in neighbours(a) if seam(a, x)]
        if seams and (len(seams) != 2 or b not in seams):
            return None
        groups = fans(a)
        if len(groups) != (2 if seams else 1):
            return None
        if neighbours(a) & neighbours(b) != {at[i] for fi in edge for i in faces[fi]} - {a, b}:
            return None
        at_b = {frozenset(at[i] for i in faces[fi]) for fi in around[b]}
        changes = []
        sides = []
        for group in groups:
            mine = [fi for fi in group if fi in edge]
            if len(mine) != (1 if seams else 2):
                return None
            new_b = corner(mine[0], b)
            for fi in group:
                if fi in edge:
                    continue
                new = [new_b if at[i] == a else i for i in faces[fi]]
                if frozenset(at[i] for i in new) in at_b:
                    return None
                before, after = normal_of(faces[fi]), normal_of(new)
                if after.length < 1e-14 or after.dot(normal[new[0]] + normal[new[1]] + normal[new[2]]) <= 0.0:
                    return None
                if before.length > 1e-14 and before.normalized().dot(after.normalized()) < turn:
                    return None
                area = uv_area(new)
                if abs(area) < 1e-14 or area * uv_area(faces[fi]) <= 0.0:
                    return None
                changes.append((fi, new))
            sides.append((group, corner(mine[0], a)))
        return changes, sides

    def folds(fi, new, new_of, gone_faces):
        """Whether face fi, its corners `new`, meets a neighbour at a fold FOLD_SLACK degrees
        sharper than the set's faces make there."""
        mine = [at[i] for i in new]
        facing = normal_of(new).normalized()
        middle = sum((where[w] for w in mine), Vector()) / 3.0
        for k in range(3):
            u, v = mine[k], mine[(k + 1) % 3]
            for g in (around[u] | around[v] | set(new_of)) - gone_faces - {fi}:
                corners = new_of.get(g, faces[g])
                if not {u, v} <= {at[i] for i in corners}:
                    continue
                other = normal_of(corners).normalized()
                fold = facing.angle(other, 0.0)
                if fold < fold_slack:
                    continue
                edge = (where[u] + where[v]) / 2.0
                theirs = []
                for centre in (middle, sum((where[at[i]] for i in corners), Vector()) / 3.0):
                    step = centre - edge
                    theirs.append(piece.bvh.find_nearest(edge + step * min(1.0, 0.0001 / max(step.length, 1e-9)))[1])
                if fold > theirs[0].angle(theirs[1], 0.0) + fold_slack:
                    return True
        return False

    def placed(changes, sides):
        """[(face, point)]: a, and every point of the set riding on a face that changes, put on
        the nearest new face of its own side; None when a new face strays farther than
        TOLERANCE from the set's surface, or a point lies farther than that from its face,
        more than UV_SLACK texels (UV_EDGE on a seam) off its own place on the picture, or
        under a normal more than NORMAL_SLACK degrees off its own."""
        new_of = dict(changes)
        gone_faces = {fi for group, _ in sides for fi in group if fi not in new_of}
        for fi, new in changes:
            p, q, r = (where[at[k]] for k in new)
            for s in ((p + q + r) / 3.0, (p + q) / 2.0, (q + r) / 2.0, (r + p) / 2.0):
                if piece.bvh.find_nearest(s)[3] > TOLERANCE:
                    return None
            if folds(fi, new, new_of, gone_faces):
                return None
        out = []
        for group, own in sides:
            near = [(fi, new_of[fi]) for fi in group if fi in new_of]
            if not near:
                return None
            for i in [own] + [i for fi in group for i in riders[fi]]:
                best = None
                for fi, new in near:
                    tri = [where[at[k]] for k in new]
                    on = closest_point_on_tri(co[i], *tri)
                    d = (on - co[i]).length
                    if best is None or d < best[0]:
                        best = (d, fi, new, on, tri)
                d, fi, new, on, tri = best
                if d > TOLERANCE:
                    return None
                w = weights(on, *tri)
                slack = UV_EDGE if piece.on_seam[i] else UV_SLACK
                if (uv[new[0]] * w[0] + uv[new[1]] * w[1] + uv[new[2]] * w[2] - uv[i]).length * PICTURE > slack:
                    return None
                n = normal[new[0]] * w[0] + normal[new[1]] * w[1] + normal[new[2]] * w[2]
                if n.length < 1e-9 or n.angle(normal[i]) > bend:
                    return None
                out.append((fi, i))
        return out

    def cost(a, b):
        q = [s + t for s, t in zip(quadric[a], quadric[b])]
        x, y, z = where[b]
        return (q[0] * x * x + 2 * q[1] * x * y + 2 * q[2] * x * z + 2 * q[3] * x + q[4] * y * y
                + 2 * q[5] * y * z + 2 * q[6] * y + q[7] * z * z + 2 * q[8] * z + q[9])

    heap = []

    def offer(a, b):
        for x, y in ((a, b), (b, a)):
            if plan(x, y) is not None:
                heapq.heappush(heap, (cost(x, y), x, y, stamp[x], stamp[y]))

    for w in range(count):
        for x in neighbours(w):
            if w < x:
                offer(w, x)
    while heap:
        _, a, b, sa, sb = heapq.heappop(heap)
        if gone[a] or gone[b] or sa != stamp[a] or sb != stamp[b]:
            continue
        planned = plan(a, b)
        if planned is None:
            continue
        changes, sides = planned
        moves = placed(changes, sides)
        if moves is None:
            continue
        for group, _ in sides:
            for fi in group:
                riders[fi] = []
        for fi in shared(a, b):
            alive[fi] = False
            for i in faces[fi]:
                around[at[i]].discard(fi)
        for fi, new in changes:
            faces[fi] = new
            around[b].add(fi)
        for fi, i in moves:
            riders[fi].append(i)
        around[a] = set()
        gone[a] = True
        for k in range(10):
            quadric[b][k] += quadric[a][k]
        touched = {b} | neighbours(b)
        for w in touched:
            stamp[w] += 1
        for w in touched:
            for x in neighbours(w):
                offer(w, x)
    return [f for fi, f in enumerate(faces) if alive[fi]]


def weights(p, a, b, c):
    """The barycentric weights of p (put onto the plane of a, b, c) in that triangle."""
    v0, v1, v2 = b - a, c - a, p - a
    d00, d01, d11, d20, d21 = v0.dot(v0), v0.dot(v1), v1.dot(v1), v2.dot(v0), v2.dot(v1)
    den = d00 * d11 - d01 * d01
    if abs(den) < 1e-30:
        return (1.0, 0.0, 0.0)
    v = (d11 * d20 - d01 * d21) / den
    w = (d00 * d21 - d01 * d20) / den
    return (1.0 - v - w, v, w)


def straying(piece, low, where):
    """The farthest, in metres, the reduced surface and the set's lie from each other."""
    pts = [where[w] for w in sorted(where)]
    index = {w: k for k, w in enumerate(sorted(where))}
    tris = [[index[piece.at[i]] for i in f] for f in low]
    bvh = BVHTree.FromPolygons(pts, tris)
    far = max(bvh.find_nearest(co)[3] for co in piece.co)
    for t in tris:
        a, b, c = (pts[k] for k in t)
        for p in (a, (a + b + c) / 3.0):
            far = max(far, piece.bvh.find_nearest(p)[3])
    return far


def open_edges(low, at):
    count = defaultdict(int)
    for f in low:
        t = [at[i] for i in f]
        for k in range(3):
            count[frozenset((t[k], t[(k + 1) % 3]))] += 1
    return sum(1 for n in count.values() if n != 2)


def uv_box(me):
    uv = me.uv_layers.active.data
    us = [d.uv.x for d in uv]
    vs = [d.uv.y for d in uv]
    return min(us), min(vs), max(us), max(vs)


def write_obj(pieces):
    lines = ["# The classic chess set: Poly Haven's \"Chess Set\" by Riley Queen (CC0,",
             "# https://polyhaven.com/a/chess_set), one piece of each kind, reduced by",
             "# models/src/chess_polyhaven.py. Blender's axes: X right, Y forward, Z up, metres;",
             "# the game's (X, Y, Z) is (x, z, y). Faces counter-clockwise seen from outside.",
             "# Every point is a point of the set; each corner has its UV and its normal (v/vt/vn).",
             "# The pictures: models/chess/data/ozg_chess_white_co.png and ..._black_co.png."]
    bases = [1, 1, 1]
    for kind in KINDS:
        piece, low, where = pieces[kind]
        lines.append("o %s" % kind)
        tables = [{}, {}, {}]
        rows = ([], [], [])
        faces = []
        for f in low:
            corner = []
            for i in f:
                n = piece.normal[i]
                keys = (piece.at[i], (round(piece.uv[i].x, 5), round(piece.uv[i].y, 5)),
                        (round(n.x, 5), round(n.y, 5), round(n.z, 5)))
                numbers = []
                for t, key, row in zip(tables, keys, rows):
                    if key not in t:
                        t[key] = len(row)
                        row.append(key)
                    numbers.append(t[key])
                corner.append("%d/%d/%d" % tuple(b + k for b, k in zip(bases, numbers)))
            faces.append("f " + " ".join(corner))
        lines += ["v %.6f %.6f %.6f" % tuple(where[w]) for w in rows[0]]
        lines += ["vt %.5f %.5f" % uv for uv in rows[1]]
        lines += ["vn %.5f %.5f %.5f" % n for n in rows[2]]
        lines += faces
        bases = [b + len(row) for b, row in zip(bases, rows)]
    with open(OBJ, "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("wrote", OBJ)


def write_picture(src, dst, normal=False):
    """`src` at PICTURE px as a PNG; a normal map gets its green turned over."""
    img = bpy.data.images.load(src)
    if normal:
        img.colorspace_settings.name = 'Non-Color'
    img.scale(PICTURE, PICTURE)
    if normal:
        n = PICTURE * PICTURE * 4
        px = [0.0] * n
        img.pixels.foreach_get(px)
        for i in range(1, n, 4):
            px[i] = 1.0 - px[i]
        img.pixels.foreach_set(px)
    img.filepath_raw = dst
    img.file_format = 'PNG'
    img.save()
    print("wrote", dst)


def main():
    src = sys.argv[sys.argv.index("--") + 1]
    textures = os.path.join(os.path.dirname(os.path.abspath(src)), "textures")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=src)
    pieces = {}
    for kind in KINDS:
        white, black = (bpy.data.objects[NAMES[kind] % c] for c in ("white", "black"))
        print("%s: the picture's box, white %s, black %s" % (
            kind, tuple(round(x, 4) for x in uv_box(white.data)), tuple(round(x, 4) for x in uv_box(black.data))))
        me = baked(white)
        stand(me)
        turn_to(me, kind)
        piece = Piece(me)
        low = collapsed(piece)
        where = {piece.at[i]: piece.co[i] for f in low for i in f}
        h = max(p.z for p in where.values())
        r = max(math.hypot(p.x, p.y) for p in where.values())
        print("%s: %d triangles in %d patches welded and reduced to %d, %d open edges, within %.2f mm of the "
              "set's piece; %.2f mm high, %.2f mm round the axis at most" % (
                  kind, len(piece.faces), piece.patches, len(low), open_edges(low, piece.at),
                  straying(piece, low, where) * 1000, h * 1000, r * 1000))
        pieces[kind] = (piece, low, where)
    write_obj(pieces)
    os.makedirs(DATA, exist_ok=True)
    write_picture(os.path.join(textures, "chess_set_pieces_white_diff_1k.jpg"),
                  os.path.join(DATA, "ozg_chess_white_co.png"))
    write_picture(os.path.join(textures, "chess_set_pieces_black_diff_1k.jpg"),
                  os.path.join(DATA, "ozg_chess_black_co.png"))
    write_picture(os.path.join(textures, "chess_set_pieces_white_nor_gl_1k.jpg"),
                  os.path.join(DATA, "ozg_chess_nohq.png"), normal=True)


main()
