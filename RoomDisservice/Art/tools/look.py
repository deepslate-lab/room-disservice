import site, sys, glob, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import site, sys; sys.path.append(site.getusersitepackages())
import numpy as np
from glb import Model
for pat in sys.argv[1:]:
    for f in sorted(glob.glob(pat, recursive=True)):
        m = Model(f); obs = m.objects(); mats = m.j.get("materials", [])
        single = "Interiors" not in f and "Cute_Furniture_Free.glb" not in f
        if single:
            P = np.concatenate([p[1] for o in obs for p in o[1]]); used = sorted({p[0] for o in obs for p in o[1] if p[0] is not None})
            s = np.ptp(P, axis=0); print("%-26s %5.2f %5.2f %5.2f tris %5d %s" % (os.path.basename(f)[:-4], *s, len(P) // 3, [mats[u].get("name", "?")[:14] + ("*" if "baseColorTexture" in mats[u].get("pbrMetallicRoughness", {}) else "") for u in used]))
        else:
            for n, ps in obs:
                P = np.concatenate([p[1] for p in ps]); s = np.ptp(P, axis=0)
                print("  %-26s %5.2f %5.2f %5.2f tris %5d %s" % (n, *s, len(P) // 3, sorted({mats[p[0]].get("name", "?")[:14] for p in ps if p[0] is not None})))
