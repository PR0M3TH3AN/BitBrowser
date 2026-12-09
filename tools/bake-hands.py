#!/usr/bin/env python3
"""Bake the kit's held hands into models BitBrowser's engine can draw.

The kit (NSWP packages/sdk/assets/hands) draws a hand holding a controller, posed by
glTF animation clips. Wolvic's renderer reads plain OBJ models with no skinning or
animation, so this poses the hand once, as the kit does at rest (`hold`,
`index-rest`, `fingers-open`, `thumb-rest`, each at time 0, blended as three.js
blends equal weights), skins it, and writes one OBJ per side: the hand and the
controller shell, both in WebXR grip space, the space Wolvic draws controllers in.

    python3 tools/bake-hands.py <folder with hand-*.glb and controller-*.glb> <out folder>

Writes bitbrowser_hand_left.obj/.mtl and bitbrowser_hand_right.obj/.mtl.
Wolvic's OBJ reader has no transparency, so the kit's see-through look becomes
solid: its colours, opaque.
"""
import json
import os
import struct
import sys

import numpy as np

REST_CLIPS = ("hold", "index-rest", "fingers-open", "thumb-rest")
HAND_RGB = (0x3F / 255, 0x86 / 255, 0xFF / 255)
SHELL_RGB = (0xC8 / 255, 0xDC / 255, 0xF2 / 255)

COMPONENT = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDTH = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def load_glb(path):
    data = open(path, "rb").read()
    magic, _version, _length = struct.unpack_from("<4sII", data, 0)
    assert magic == b"glTF", path
    at, doc, binary = 12, None, b""
    while at < len(data):
        size, kind = struct.unpack_from("<I4s", data, at)
        chunk = data[at + 8: at + 8 + size]
        if kind == b"JSON":
            doc = json.loads(chunk)
        elif kind == b"BIN\x00":
            binary = chunk
        at += 8 + size
    return doc, binary


def accessor(doc, binary, index):
    acc = doc["accessors"][index]
    view = doc["bufferViews"][acc["bufferView"]]
    dtype = np.dtype(COMPONENT[acc["componentType"]])
    width = WIDTH[acc["type"]]
    start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
    stride = view.get("byteStride", 0) or dtype.itemsize * width
    out = np.empty((acc["count"], width), dtype=np.float64)
    for i in range(acc["count"]):
        out[i] = np.frombuffer(binary, dtype=dtype, count=width, offset=start + i * stride)
    if acc.get("normalized"):
        out /= float(np.iinfo(dtype).max)
    return out


def quat_matrix(q):
    x, y, z, w = q
    return np.array([
        [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
        [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)],
    ])


def trs_matrix(t, r, s):
    m = np.eye(4)
    m[:3, :3] = quat_matrix(r) @ np.diag(s)
    m[:3, 3] = t
    return m


def local_trs(node):
    if "matrix" in node:
        return None
    return {
        "translation": np.array(node.get("translation", [0, 0, 0]), dtype=np.float64),
        "rotation": np.array(node.get("rotation", [0, 0, 0, 1]), dtype=np.float64),
        "scale": np.array(node.get("scale", [1, 1, 1]), dtype=np.float64),
    }


def posed_trs(doc, binary, clips):
    """Each node's TRS with the named clips at time 0, equal weights averaged (three.js normal blending)."""
    trs = [local_trs(n) for n in doc["nodes"]]
    found = {a.get("name") for a in doc.get("animations", [])}
    missing = [c for c in clips if c not in found]
    if missing:
        sys.exit("clips not in the hand file: " + ", ".join(missing))
    values = {}
    for anim in doc.get("animations", []):
        if anim.get("name") not in clips:
            continue
        for ch in anim["channels"]:
            target = ch["target"]
            if "node" not in target or target["path"] not in ("translation", "rotation", "scale"):
                continue
            sampler = anim["samplers"][ch["sampler"]]
            first = accessor(doc, binary, sampler["output"])
            # CUBICSPLINE keys are in-tangent, value, out-tangent: the value is the middle one.
            v = first[1] if sampler.get("interpolation") == "CUBICSPLINE" else first[0]
            values.setdefault((target["node"], target["path"]), []).append(v)
    for (node, path), vs in values.items():
        if trs[node] is None:
            continue
        if path == "rotation":
            ref = vs[0]
            acc = np.zeros(4)
            for q in vs:
                acc += q if np.dot(q, ref) >= 0 else -q
            trs[node][path] = acc / np.linalg.norm(acc)
        else:
            trs[node][path] = np.mean(vs, axis=0)
    return trs


def world_matrices(doc, trs):
    world = [None] * len(doc["nodes"])
    parents = {}
    for i, n in enumerate(doc["nodes"]):
        for c in n.get("children", []):
            parents[c] = i

    def get(i):
        if world[i] is None:
            n = doc["nodes"][i]
            local = (np.array(n["matrix"], dtype=np.float64).reshape(4, 4).T if trs[i] is None
                     else trs_matrix(trs[i]["translation"], trs[i]["rotation"], trs[i]["scale"]))
            world[i] = (get(parents[i]) @ local) if i in parents else local
        return world[i]

    for i in range(len(doc["nodes"])):
        get(i)
    return world


def scene_nodes(doc):
    roots = doc["scenes"][doc.get("scene", 0)]["nodes"]
    out, todo = [], list(roots)
    while todo:
        i = todo.pop()
        out.append(i)
        todo.extend(doc["nodes"][i].get("children", []))
    return out


def meshes(doc, binary, clips):
    """(positions, normals, triangles) for every mesh in the scene, posed and skinned, in scene space."""
    trs = posed_trs(doc, binary, clips) if clips else [local_trs(n) for n in doc["nodes"]]
    world = world_matrices(doc, trs)
    parts = []
    for i in scene_nodes(doc):
        node = doc["nodes"][i]
        if "mesh" not in node:
            continue
        for prim in doc["meshes"][node["mesh"]]["primitives"]:
            if prim.get("mode", 4) != 4:
                continue
            attrs = prim["attributes"]
            pos = accessor(doc, binary, attrs["POSITION"])
            nrm = accessor(doc, binary, attrs["NORMAL"]) if "NORMAL" in attrs else np.zeros_like(pos)
            idx = (accessor(doc, binary, prim["indices"]).astype(np.int64).reshape(-1, 3)
                   if "indices" in prim else np.arange(len(pos)).reshape(-1, 3))
            hp = np.c_[pos, np.ones(len(pos))]
            if "skin" in node and "JOINTS_0" in attrs:
                skin = doc["skins"][node["skin"]]
                ibm = accessor(doc, binary, skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1)
                joint = np.array([world[j] @ ibm[k] for k, j in enumerate(skin["joints"])])
                js = accessor(doc, binary, attrs["JOINTS_0"]).astype(np.int64)
                ws = accessor(doc, binary, attrs["WEIGHTS_0"])
                ws = ws / np.maximum(ws.sum(axis=1, keepdims=True), 1e-9)
                mats = np.einsum("vk,vkij->vij", ws, joint[js])
            else:
                mats = np.broadcast_to(world[i], (len(pos), 4, 4))
            p = np.einsum("vij,vj->vi", mats, hp)[:, :3]
            n = np.einsum("vij,vj->vi", mats[:, :3, :3], nrm)
            n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
            parts.append((p, n, idx))
    return parts


def write_obj(out_dir, name, groups):
    with open(os.path.join(out_dir, name + ".mtl"), "w") as m:
        m.write("# BitBrowser: baked by tools/bake-hands.py from the kit's held hands\n")
        for material, rgb, _parts in groups:
            m.write(f"newmtl {material}\nKa 1.000000 1.000000 1.000000\n"
                    f"Kd {rgb[0]:.6f} {rgb[1]:.6f} {rgb[2]:.6f}\nKs 0.200000 0.200000 0.200000\nNs 60.000000\nillum 2\n\n")
    base = 1
    with open(os.path.join(out_dir, name + ".obj"), "w") as o:
        o.write("# BitBrowser: the kit's hand holding its controller, at rest, in WebXR grip space.\n")
        o.write("# Baked by tools/bake-hands.py; see THIRD-PARTY-NOTICES for the models' licence.\n")
        o.write(f"mtllib {name}.mtl\no {name}\n")
        for material, _rgb, parts in groups:
            o.write(f"g {name}_{material}\nusemtl {material}\n")
            for p, n, idx in parts:
                o.write("".join(f"v {x:.6f} {y:.6f} {z:.6f}\n" for x, y, z in p))
                o.write("".join(f"vn {x:.6f} {y:.6f} {z:.6f}\n" for x, y, z in n))
                o.write("".join(f"f {a + base}//{a + base} {b + base}//{b + base} {c + base}//{c + base}\n"
                                for a, b, c in idx))
                base += len(p)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    src, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    for side in ("left", "right"):
        hand = meshes(*load_glb(os.path.join(src, f"hand-{side}.glb")), REST_CLIPS)
        shell = meshes(*load_glb(os.path.join(src, f"controller-{side}.glb")), None)
        write_obj(out, f"bitbrowser_hand_{side}", [("shell", SHELL_RGB, shell), ("hand", HAND_RGB, hand)])
        pts = np.vstack([p for p, _n, _i in hand + shell])
        print(side, "vertices", len(pts), "bounds", pts.min(axis=0).round(3), pts.max(axis=0).round(3))


if __name__ == "__main__":
    main()
