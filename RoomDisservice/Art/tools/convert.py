"""Turns the downloaded packs into one tidy set: Art/models/<name>.obj, standing on the floor, in centimetres, facing +X, plus one picture per pack.
Run:  python -I convert.py "D:/Projects/Haunted Hotel/Assets" ../models"""
import glob, io, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from glb import Model
import numpy as np
from PIL import Image

SRC, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)
SKIP = re.compile(r"^(wall|floor_|door_|pillar|kitchencabinet_corner|kitchencounter_(inner|outer)|Cafe_Coffee_Bean|Cafe_Tamper|Cafe_Portafilter|Cafe_Chemex_F|Clothes_|PC_|Keyboard|path_|arch$)")
# prefix, files, scale to centimetres, one file holds many objects
PACKS = [("F", "Cute*/**/Separate_Assets_glb/*.glb", 118, False), ("I", "Interiors FREE -*/**/*.glb", 100, True), ("C", "Interiors FREE 2*/**/*.glb", 100, True),
         ("K", "unpacked/restaurant/*.gltf", 52, False), ("H", "unpacked/halloween/*.gltf", 62, False), ("V", "unpacked/cars/%s.glb", 165, False)]
total = 0
for prefix, pattern, scale, many in PACKS:
    if "%s" in pattern:
        files = [os.path.join(SRC, pattern % n) for n in ("delivery", "garbage-truck", "cone", "box", "sedan")]
    else:
        files = sorted(glob.glob(os.path.join(SRC, pattern), recursive=True))
    assert files, pattern
    done_picture = False
    for f in files:
        m = Model(f)
        look = [x.get("pbrMetallicRoughness", {}).get("baseColorTexture") for x in m.j.get("materials", [])]
        if not done_picture:
            pics = []
            for im in m.j.get("images", []):
                if "bufferView" in im:
                    v = m.j["bufferViews"][im["bufferView"]]
                    raw = m.buffers[v["buffer"]][v.get("byteOffset", 0):v.get("byteOffset", 0) + v["byteLength"]]
                else:
                    raw = open(os.path.join(os.path.dirname(f), im["uri"]), "rb").read()
                pics.append(Image.open(io.BytesIO(raw)).convert("RGB"))
            print(prefix, "pictures", [p.size for p in pics], "materials", [(x.get("name"), x.get("pbrMetallicRoughness", {}).get("baseColorTexture", {}).get("index"), x.get("pbrMetallicRoughness", {}).get("baseColorFactor")) for x in m.j.get("materials", [])])
            first = next(t["index"] for t in look if t)
            pic = pics[m.j["textures"][first]["source"]]
            pic.thumbnail((1024, 1024))
            pic.save(os.path.join(OUT, "T_%s.png" % prefix))
            done_picture = True
        obs = m.objects()
        if not many:
            obs = [(os.path.basename(f).rsplit(".", 1)[0], [p for o in obs for p in o[1]])]
        for name, parts in obs:
            if SKIP.match(name):
                continue
            # Glass has no picture of its own, so it would come out in random colours.
            main = next(t["index"] for t in look if t)
            kept = [p for p in parts if p[0] is not None and look[p[0]] and look[p[0]]["index"] == main] or parts
            parts = []
            for mat, p, n, u in kept:
                turn = ((look[mat] or {}).get("extensions", {}) if mat is not None else {}).get("KHR_texture_transform")
                if turn:
                    assert not turn.get("rotation"), f
                    u = u * turn.get("scale", (1, 1)) + turn.get("offset", (0, 0))
                parts.append((mat, p, n, u))
            P, N, U = (np.concatenate([p[k] for p in parts]) for k in (1, 2, 3))
            P = np.stack([P[:, 2], P[:, 0], P[:, 1]], 1) * scale
            N = np.stack([N[:, 2], N[:, 0], N[:, 1]], 1)
            low, high = P.min(0), P.max(0)
            P -= [(low[0] + high[0]) / 2, (low[1] + high[1]) / 2, low[2]]
            clean = "%s_%s" % (prefix, re.sub(r"[^A-Za-z0-9]+", "_", name))
            rows = ["# made by convert.py", "o " + clean]
            V, vi = np.unique(P.round(3), axis=0, return_inverse=True)
            W, wi = np.unique(N.round(3), axis=0, return_inverse=True)
            T, ti = np.unique(np.stack([U[:, 0], 1 - U[:, 1]], 1).round(5), axis=0, return_inverse=True)
            rows += ["v %g %g %g" % tuple(v) for v in V] + ["vt %g %g" % tuple(v) for v in T] + ["vn %g %g %g" % tuple(v) for v in W]
            idx = np.stack([vi.ravel(), ti.ravel(), wi.ravel()], 1) + 1
            # Unreal mirrors Y itself when it reads this.
            for a, b, c in idx.reshape(-1, 3, 3):
                rows.append("f " + " ".join("%d/%d/%d" % tuple(q) for q in (a, b, c)))
            open(os.path.join(OUT, clean + ".obj"), "w").write("\n".join(rows))
            total += 1
open(os.path.join(OUT, "_Test.obj"), "w").write("o _Test\nv 0 0 0\nv 100 0 0\nv 0 200 0\nv 0 0 300\nvt 0 0\nf 1/1 2/1 3/1\nf 1/1 2/1 4/1\nf 1/1 3/1 4/1\nf 2/1 3/1 4/1\n")
print("models", total)
