"""Reads .glb/.gltf models (no outside libraries but numpy) and hands back plain triangles, grouped by material."""
import base64
import json
import os
import struct
import site, sys; sys.path.append(site.getusersitepackages())
import numpy as np

KIND = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDE = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


class Model:
    def __init__(self, path):
        raw = open(path, "rb").read()
        self.path = path
        blob = None
        if raw[:4] == b"glTF":
            size = struct.unpack("<I", raw[12:16])[0]
            self.j = json.loads(raw[20:20 + size])
            rest = 20 + size
            if rest < len(raw):
                n = struct.unpack("<I", raw[rest:rest + 4])[0]
                blob = raw[rest + 8:rest + 8 + n]
        else:
            self.j = json.loads(raw)
        self.buffers = []
        for b in self.j.get("buffers", []):
            uri = b.get("uri")
            if uri is None:
                self.buffers.append(blob)
            elif uri.startswith("data:"):
                self.buffers.append(base64.b64decode(uri.split(",", 1)[1]))
            else:
                assert os.sep not in uri and "/" not in uri and ".." not in uri, uri
                self.buffers.append(open(os.path.join(os.path.dirname(path), uri), "rb").read())

    def read(self, i):
        a = self.j["accessors"][i]
        v = self.j["bufferViews"][a["bufferView"]]
        t, w = KIND[a["componentType"]], WIDE[a["type"]]
        start = v.get("byteOffset", 0) + a.get("byteOffset", 0)
        step = v.get("byteStride") or np.dtype(t).itemsize * w
        buf = np.frombuffer(self.buffers[v["buffer"]], np.uint8)
        rows = np.lib.stride_tricks.as_strided(buf[start:], (a["count"], np.dtype(t).itemsize * w), (step, 1))
        out = np.frombuffer(rows.tobytes(), t).reshape(a["count"], w).astype(np.float64)
        if a.get("normalized"):
            out /= np.iinfo(t).max
        return out

    def matrix(self, n):
        if "matrix" in n:
            return np.array(n["matrix"], float).reshape(4, 4).T
        m = np.eye(4)
        x, y, z, w = n.get("rotation", (0, 0, 0, 1))
        m[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * np.array(n.get("scale", (1, 1, 1)))
        m[:3, 3] = n.get("translation", (0, 0, 0))
        return m

    def objects(self):
        """[(name, [(material, points, normals, uvs)])], every point where it ends up in the scene."""
        nodes, out = self.j.get("nodes", []), []
        kids = {c for n in nodes for c in n.get("children", [])}

        def walk(i, above):
            n = nodes[i]
            m = above @ self.matrix(n)
            if "mesh" in n:
                parts = []
                for p in self.j["meshes"][n["mesh"]]["primitives"]:
                    at = p["attributes"]
                    pos = self.read(at["POSITION"])
                    idx = self.read(p["indices"]).astype(int).ravel() if "indices" in p else np.arange(len(pos))
                    pos = pos @ m[:3, :3].T + m[:3, 3]
                    nor = self.read(at["NORMAL"]) @ np.linalg.inv(m[:3, :3]) if "NORMAL" in at else np.zeros_like(pos)
                    nor /= np.maximum(np.linalg.norm(nor, axis=1, keepdims=True), 1e-9)
                    uv = self.read(at["TEXCOORD_0"]) if "TEXCOORD_0" in at else np.zeros((len(pos), 2))
                    if np.linalg.det(m[:3, :3]) < 0:
                        idx = idx.reshape(-1, 3)[:, ::-1].ravel()
                    parts.append((p.get("material"), pos[idx], nor[idx], uv[idx]))
                out.append((n.get("name", "thing"), parts))
            for c in n.get("children", []):
                walk(c, m)
        for i in range(len(nodes)):
            if i not in kids:
                walk(i, np.eye(4))
        return out
