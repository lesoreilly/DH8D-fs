#!/usr/bin/env python3
"""Add the tablet show/hide pose animation to the source interior models.

Shown keys restore each tablet node to the pose it had before the hide.
The hidden key moves EFB_SCREEN out of view. The solid tablet and the arm
are hidden by the model XML, then this animation puts them back on the mount.
"""
import json
import struct
from pathlib import Path

ANIM_NAME = "DH8D_EFB_POSE_anim"
ANIM_END = 4.166666666666667
SCREEN_HIDDEN = (8.0, 0.0, 0.0)
MODEL = Path(__file__).resolve().parent / "PackageSources/SimObjects/Airplanes/DH8D-fs/common/model"

LOD_NODES = {
    0: ("EFB_BODY", "DH8D_D_EFB_RIM", "EFB_MOUNT", "SCR_EFB", "EFB_SCREEN"),
    1: ("IL1_DH8D_I_EFB_BODY", "IL1_DH8D_I_EFB_BEZEL", "IL1_DH8D_I_EFB_ANOD", "IL1_DH8D_I_EFB_BALL", "IL1_DH8D_I_EFB_ARM", "EFB_SCREEN"),
    2: ("IL2_DH8D_I_EFB_BODY", "IL2_DH8D_I_EFB_BEZEL", "IL2_DH8D_I_EFB_ANOD", "IL2_DH8D_I_EFB_BALL", "EFB_SCREEN"),
    3: ("IL3_DH8D_I_EFB_BODY", "IL3_DH8D_I_EFB_BEZEL", "IL3_DH8D_I_EFB_ANOD", "IL3_DH8D_I_EFB_BALL", "EFB_SCREEN"),
    4: ("IL4_DH8D_I_EFB_BODY", "IL4_DH8D_I_EFB_BEZEL", "IL4_DH8D_I_EFB_ANOD", "EFB_SCREEN"),
    5: ("IL5_DH8D_I_EFB_BODY",),
}


def align4(blob):
    pad = (4 - (len(blob) % 4)) % 4
    if pad:
        blob.extend(b"\x00" * pad)


def append_view(gltf, blob, payload):
    align4(blob)
    offset = len(blob)
    blob.extend(payload)
    gltf["bufferViews"].append({
        "buffer": 0,
        "byteLength": len(payload),
        "byteOffset": offset,
    })
    return len(gltf["bufferViews"]) - 1


def add_animation(lod):
    gltf_path = MODEL / f"x{lod}_DH8D_interior.gltf"
    gltf = json.loads(gltf_path.read_text())
    animations = gltf.setdefault("animations", [])
    if any(anim.get("name") == ANIM_NAME for anim in animations):
        print(f"x{lod}: {ANIM_NAME} already present")
        return
    names = {node.get("name"): index for index, node in enumerate(gltf["nodes"])}
    targets = [(name, names[name]) for name in LOD_NODES[lod] if name in names]
    if not targets:
        print(f"x{lod}: no tablet nodes")
        return
    bin_path = MODEL / gltf["buffers"][0]["uri"]
    blob = bytearray(bin_path.read_bytes())
    time_view = append_view(gltf, blob, struct.pack("<ff", 0.0, ANIM_END))
    gltf["accessors"].append({
        "bufferView": time_view,
        "componentType": 5126,
        "count": 2,
        "max": [ANIM_END],
        "min": [0.0],
        "type": "SCALAR",
    })
    time_accessor = len(gltf["accessors"]) - 1
    channels = []
    samplers = []
    for name, index in targets:
        rest = tuple(gltf["nodes"][index].get("translation") or (0.0, 0.0, 0.0))
        hidden = SCREEN_HIDDEN if name == "EFB_SCREEN" else rest
        view = append_view(gltf, blob, struct.pack(
            "<ffffff", rest[0], rest[1], rest[2], hidden[0], hidden[1], hidden[2]
        ))
        gltf["accessors"].append({
            "bufferView": view,
            "componentType": 5126,
            "count": 2,
            "type": "VEC3",
        })
        samplers.append({
            "input": time_accessor,
            "interpolation": "LINEAR",
            "output": len(gltf["accessors"]) - 1,
        })
        channels.append({
            "sampler": len(samplers) - 1,
            "target": {"node": index, "path": "translation"},
        })
    animations.append({"name": ANIM_NAME, "channels": channels, "samplers": samplers})
    gltf["buffers"][0]["byteLength"] = len(blob)
    bin_path.write_bytes(blob)
    gltf_path.write_text(json.dumps(gltf, separators=(",", ":")))
    print(f"x{lod}: added {ANIM_NAME} for {', '.join(name for name, _ in targets)}")


def main():
    for lod in range(6):
        add_animation(lod)


if __name__ == "__main__":
    main()
