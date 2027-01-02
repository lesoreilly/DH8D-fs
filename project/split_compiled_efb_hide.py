#!/usr/bin/env python3
"""Split the tablet body and rim out of a compiled interior model.

The MSFS package compiler merges nodes that the model XML does not name.
RC-12.3 never named EFB_BODY or DH8D_D_EFB_RIM, so the compiled cockpit
model stores the tablet shell inside DH8D_STATIC_1_0_3 together with the
mount arm, the map pocket, the ELT lens, and switch steel. Hiding that
whole batch would remove those other parts. This script moves only the
tablet body and bezel primitives onto EFB_BODY and DH8D_D_EFB_RIM, which
DH8D_interior.xml already hides with L:DH8D_EFB_HIDDEN.

Usage:
  python3 project/split_compiled_efb_hide.py <compiled x0_DH8D_interior.gltf>
"""
import json
import sys
from pathlib import Path

BODY_MAT = "DH8D_I_EFB_BODY"
RIM_MAT = "DH8D_I_EFB_BEZEL"
STATIC_PREFIX = "DH8D_STATIC_"


def material_name(gltf, prim):
    index = prim.get("material")
    if index is None:
        return None
    return gltf["materials"][index].get("name")


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: split_compiled_efb_hide.py <x0_DH8D_interior.gltf>")
    path = Path(sys.argv[1])
    gltf = json.loads(path.read_text())
    names = {node.get("name") for node in gltf["nodes"]}
    if "EFB_BODY" in names and "DH8D_D_EFB_RIM" in names:
        print("EFB_BODY and DH8D_D_EFB_RIM already exist; nothing to split")
        return

    static_index = None
    for index, node in enumerate(gltf["nodes"]):
        name = node.get("name") or ""
        if not name.startswith(STATIC_PREFIX) or "mesh" not in node:
            continue
        mats = {material_name(gltf, prim) for prim in gltf["meshes"][node["mesh"]]["primitives"]}
        if BODY_MAT in mats or RIM_MAT in mats:
            if static_index is not None:
                sys.exit("tablet body materials appear in more than one static node")
            static_index = index
    if static_index is None:
        sys.exit("no compiled static node contains the tablet body or rim")

    static_node = gltf["nodes"][static_index]
    static_mesh = gltf["meshes"][static_node["mesh"]]
    body_prims = []
    rim_prims = []
    kept = []
    for prim in static_mesh["primitives"]:
        name = material_name(gltf, prim)
        if name == BODY_MAT:
            body_prims.append(prim)
        elif name == RIM_MAT:
            rim_prims.append(prim)
        else:
            kept.append(prim)
    if not body_prims or not rim_prims:
        sys.exit("compiled static node is missing the tablet body or rim primitive")
    static_mesh["primitives"] = kept

    root = gltf["nodes"][gltf["scenes"][gltf["scene"]]["nodes"][0]]
    children = root.setdefault("children", [])

    def add_node(node_name, unique_id, prims):
        mesh_index = len(gltf["meshes"])
        gltf["meshes"].append({"name": node_name, "primitives": prims})
        node_index = len(gltf["nodes"])
        gltf["nodes"].append({
            "extensions": {"ASOBO_unique_id": {"id": unique_id}},
            "mesh": mesh_index,
            "name": node_name,
        })
        children.append(node_index)
        print(f"added {node_name} with {len(prims)} primitive(s)")

    if "EFB_BODY" not in names:
        add_node("EFB_BODY", "x0_EFB_BODY", body_prims)
    if "DH8D_D_EFB_RIM" not in names:
        add_node("DH8D_D_EFB_RIM", "x0_DH8D_D_EFB_RIM", rim_prims)

    path.write_text(json.dumps(gltf, separators=(",", ":")))
    print(f"updated {path}")
    print(f"left {static_node.get('name')} with {len(kept)} primitive(s)")


if __name__ == "__main__":
    main()
