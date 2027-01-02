#!/usr/bin/env python3
"""Prepare a compiled interior model so the tablet and its arm can hide and return.

The MSFS package compiler merges nodes that the model XML does not name.
RC-12.3 never named EFB_BODY, DH8D_D_EFB_RIM, or EFB_MOUNT, so the compiled
cockpit stores the tablet shell and the mount arm inside static batches with
the map pocket, the ELT lens, and switch steel.

Compiled static nodes are scene roots. Their vertices are already in scene
space, with the DH8D_interior root translation baked in. Named tablet nodes
such as EFB_SCREEN are children of DH8D_interior and keep local vertices.
Copying a static slice onto a child of DH8D_interior applies that root
translation a second time and parks the tablet off the mount.

This script bakes the tablet body, rim, and arm into their own meshes,
converts those vertices back into DH8D_interior local space, and parents the
nodes the same way the screen is parented. The compiled EFB_MOUNT node has
no mesh of its own, so the arm is placed on EFB_ARM. A mesh added onto the
empty compiled mount node does not draw, and the tablet is left floating.
It also writes DH8D_EFB_POSE_anim so the shown key restores every tablet
node, including EFB_SCREEN, to the rest pose it had before the hide. The
screen stays on the tablet. The model XML hides it with the body, rim, and arm.

Usage:
  python3 project/split_compiled_efb_hide.py <compiled DH8D_interior.gltf>
"""
import json
import struct
import sys
from pathlib import Path

BODY_MAT = "DH8D_I_EFB_BODY"
RIM_MAT = "DH8D_I_EFB_BEZEL"
ARM_MATS = {"DH8D_I_EFB_ARM", "DH8D_I_EFB_BALL", "DH8D_I_EFB_ANOD"}
ARM_NODE = "EFB_ARM"
TABLET_MATS = {BODY_MAT, RIM_MAT} | ARM_MATS
ANIM_NAME = "DH8D_EFB_POSE_anim"
ANIM_END = 4.166666666666667

COMPONENT_SIZE = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
TYPE_COUNT = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}


def material_name(gltf, prim):
    index = prim.get("material")
    if index is None:
        return None
    return gltf["materials"][index].get("name")


def node_index(gltf, name):
    for index, node in enumerate(gltf["nodes"]):
        if node.get("name") == name:
            return index
    return None


def parent_map(gltf):
    parents = {}
    for index, node in enumerate(gltf["nodes"]):
        for child in node.get("children", []):
            parents[child] = index
    return parents


def align4(blob):
    pad = (4 - (len(blob) % 4)) % 4
    if pad:
        blob.extend(b"\x00" * pad)
    return blob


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


def read_indices(gltf, blob, prim):
    extras = (prim.get("extras") or {}).get("ASOBO_primitive") or {}
    accessor = gltf["accessors"][prim["indices"]]
    view = gltf["bufferViews"][accessor["bufferView"]]
    component = accessor["componentType"]
    size = COMPONENT_SIZE[component]
    start = extras.get("StartIndex", 0)
    count = extras.get("PrimitiveCount", accessor["count"] // 3) * 3
    if "PrimitiveCount" not in extras:
        count = accessor["count"]
        start = 0
    base = (view.get("byteOffset") or 0) + (accessor.get("byteOffset") or 0)
    fmt = {5121: "<B", 5123: "<H", 5125: "<I"}[component]
    indices = []
    for i in range(count):
        indices.append(struct.unpack_from(fmt, blob, base + (start + i) * size)[0])
    return indices


def read_vertex_bytes(gltf, blob, accessor, vertex):
    view = gltf["bufferViews"][accessor["bufferView"]]
    component = accessor["componentType"]
    count = TYPE_COUNT[accessor["type"]]
    size = COMPONENT_SIZE[component] * count
    stride = view.get("byteStride") or size
    offset = (view.get("byteOffset") or 0) + (accessor.get("byteOffset") or 0) + vertex * stride
    return bytes(blob[offset:offset + size])


def primitive_vertices(gltf, prim):
    extras = (prim.get("extras") or {}).get("ASOBO_primitive") or {}
    # The first slice in a compiled batch omits BaseVertexIndex and StartIndex
    # because both are zero. VertexCount still marks the slice.
    if "VertexCount" in extras:
        return extras.get("BaseVertexIndex", 0), extras["VertexCount"]
    position = gltf["accessors"][prim["attributes"]["POSITION"]]
    return 0, position["count"]


def bake_primitive(gltf, blob, prim, scene_space, root_translation):
    extras = dict((prim.get("extras") or {}).get("ASOBO_primitive") or {})
    base, vertex_count = primitive_vertices(gltf, prim)
    indices = read_indices(gltf, blob, prim)
    used = []
    remap = {}
    for index in indices:
        source = index + base
        if source not in remap:
            remap[source] = len(used)
            used.append(source)
    if vertex_count is not None and not used:
        raise SystemExit("tablet primitive has no indices")

    attributes = {}
    position_min = [1e9, 1e9, 1e9]
    position_max = [-1e9, -1e9, -1e9]
    for name, accessor_index in prim["attributes"].items():
        accessor = gltf["accessors"][accessor_index]
        packed = bytearray()
        for source in used:
            raw = bytearray(read_vertex_bytes(gltf, blob, accessor, source))
            if name == "POSITION" and scene_space:
                x, y, z = struct.unpack_from("<fff", raw, 0)
                x -= root_translation[0]
                y -= root_translation[1]
                z -= root_translation[2]
                struct.pack_into("<fff", raw, 0, x, y, z)
            if name == "POSITION":
                x, y, z = struct.unpack_from("<fff", raw, 0)
                position_min[0] = min(position_min[0], x)
                position_min[1] = min(position_min[1], y)
                position_min[2] = min(position_min[2], z)
                position_max[0] = max(position_max[0], x)
                position_max[1] = max(position_max[1], y)
                position_max[2] = max(position_max[2], z)
            packed.extend(raw)
        view = append_view(gltf, blob, packed)
        component = accessor["componentType"]
        count = TYPE_COUNT[accessor["type"]]
        baked = {
            "bufferView": view,
            "componentType": component,
            "count": len(used),
            "type": accessor["type"],
        }
        if accessor.get("normalized"):
            baked["normalized"] = True
        if name == "POSITION":
            baked["min"] = position_min
            baked["max"] = position_max
        gltf["accessors"].append(baked)
        attributes[name] = len(gltf["accessors"]) - 1

    index_bytes = bytearray()
    wide = len(used) > 65535
    for index in indices:
        source = index + base
        local = remap[source]
        index_bytes.extend(struct.pack("<I" if wide else "<H", local))
    index_view = append_view(gltf, blob, index_bytes)
    gltf["accessors"].append({
        "bufferView": index_view,
        "componentType": 5125 if wide else 5123,
        "count": len(indices),
        "type": "SCALAR",
    })
    baked_extras = {
        "PrimitiveCount": len(indices) // 3,
        "VertexCount": len(used),
        "VertexType": extras.get("VertexType", "VTX"),
        "VertexVersion": extras.get("VertexVersion", 2),
        "BaseVertexIndex": 0,
        "StartIndex": 0,
    }
    if "UVLength" in extras:
        baked_extras["UVLength"] = extras["UVLength"]
    if "UV2Length" in extras:
        baked_extras["UV2Length"] = extras["UV2Length"]
    baked = {
        "attributes": attributes,
        "indices": len(gltf["accessors"]) - 1,
        "material": prim["material"],
        "mode": prim.get("mode", 4),
        "extras": {"ASOBO_primitive": baked_extras},
    }
    return baked


def mesh_needs_bake(gltf, prim):
    extras = (prim.get("extras") or {}).get("ASOBO_primitive") or {}
    position = gltf["accessors"][prim["attributes"]["POSITION"]]
    if "VertexCount" in extras and position["count"] != extras["VertexCount"]:
        return True
    if extras.get("BaseVertexIndex", 0) or extras.get("StartIndex", 0):
        return True
    return False


def position_bounds(gltf, blob, prim):
    accessor = gltf["accessors"][prim["attributes"]["POSITION"]]
    base, count = primitive_vertices(gltf, prim)
    xs, ys, zs = [], [], []
    for vertex in range(base, base + count):
        raw = read_vertex_bytes(gltf, blob, accessor, vertex)
        x, y, z = struct.unpack_from("<fff", raw, 0)
        xs.append(x)
        ys.append(y)
        zs.append(z)
    return [min(xs), min(ys), min(zs)], [max(xs), max(ys), max(zs)]


def scene_space_mesh(gltf, blob, node, root_translation):
    """True when this mesh still stores compiled scene-space vertices."""
    if "mesh" not in node:
        return False
    screen = node_index(gltf, "EFB_SCREEN")
    tablet_prims = []
    for prim in gltf["meshes"][node["mesh"]]["primitives"]:
        if material_name(gltf, prim) in TABLET_MATS or node.get("name") in (
            "EFB_BODY", "DH8D_D_EFB_RIM", "EFB_MOUNT", ARM_NODE
        ):
            tablet_prims.append(prim)
    if not tablet_prims:
        return False
    maximum = [-1e9, -1e9, -1e9]
    for prim in tablet_prims:
        _min, prim_max = position_bounds(gltf, blob, prim)
        maximum = [max(maximum[i], prim_max[i]) for i in range(3)]
    if screen is not None and "mesh" in gltf["nodes"][screen]:
        screen_prim = gltf["meshes"][gltf["nodes"][screen]["mesh"]]["primitives"][0]
        _smin, smax = position_bounds(gltf, blob, screen_prim)
        # Local tablet vertices sit with the screen. Scene-space vertices are
        # lower by the root translation, about 0.08 m in z. The arm ends
        # short of the screen, so it uses its own local/scene split.
        arm_only = all(material_name(gltf, prim) in ARM_MATS for prim in tablet_prims)
        if arm_only:
            return maximum[2] < 12.57
        if maximum[2] < smax[2] - 0.03:
            return True
        if maximum[2] > smax[2] - 0.01:
            return False
    return abs(root_translation[2]) > 0.01 and maximum[2] < 12.64


def collect_groups(gltf):
    groups = {BODY_MAT: [], RIM_MAT: [], "ARM": []}
    for node in gltf["nodes"]:
        if "mesh" not in node:
            continue
        for prim in gltf["meshes"][node["mesh"]]["primitives"]:
            name = material_name(gltf, prim)
            if name == BODY_MAT:
                groups[BODY_MAT].append((node, prim))
            elif name == RIM_MAT:
                groups[RIM_MAT].append((node, prim))
            elif name in ARM_MATS:
                groups["ARM"].append((node, prim))
    return groups


def strip_materials(gltf, materials):
    for node in gltf["nodes"]:
        if "mesh" not in node:
            continue
        mesh = gltf["meshes"][node["mesh"]]
        kept = [prim for prim in mesh["primitives"] if material_name(gltf, prim) not in materials]
        if len(kept) != len(mesh["primitives"]):
            mesh["primitives"] = kept


def ensure_child(gltf, parent, child):
    children = gltf["nodes"][parent].setdefault("children", [])
    if child not in children:
        children.append(child)


def detach_from_scene(gltf, index):
    roots = gltf["scenes"][gltf["scene"]]["nodes"]
    if index in roots:
        roots.remove(index)
    for node in gltf["nodes"]:
        children = node.get("children")
        if children and index in children:
            children.remove(index)


def assign_mesh(gltf, name, unique_id, prims, parent, child_of_body=None):
    index = node_index(gltf, name)
    mesh_index = len(gltf["meshes"])
    gltf["meshes"].append({"name": name, "primitives": prims})
    if index is None:
        index = len(gltf["nodes"])
        gltf["nodes"].append({
            "extensions": {"ASOBO_unique_id": {"id": unique_id}},
            "mesh": mesh_index,
            "name": name,
        })
    else:
        gltf["nodes"][index]["mesh"] = mesh_index
        gltf["nodes"][index].pop("translation", None)
        gltf["nodes"][index].pop("rotation", None)
        gltf["nodes"][index].pop("scale", None)
    detach_from_scene(gltf, index)
    host = child_of_body if child_of_body is not None else parent
    ensure_child(gltf, host, index)
    return index


def rest_pose_payload(node):
    rest = tuple(node.get("translation") or (0.0, 0.0, 0.0))
    return struct.pack("<ffffff", rest[0], rest[1], rest[2], rest[0], rest[1], rest[2])


def hold_pose_animation(gltf, blob):
    """Keep an existing pose animation on the rest pose, including the screen."""
    animations = gltf.get("animations") or []
    anim = next((item for item in animations if item.get("name") == ANIM_NAME), None)
    if anim is None:
        return False
    for channel in anim.get("channels", []):
        node = gltf["nodes"][channel["target"]["node"]]
        sampler = anim["samplers"][channel["sampler"]]
        accessor = gltf["accessors"][sampler["output"]]
        view = gltf["bufferViews"][accessor["bufferView"]]
        offset = (view.get("byteOffset") or 0) + (accessor.get("byteOffset") or 0)
        blob[offset:offset + 24] = rest_pose_payload(node)
    print(f"held {ANIM_NAME} on the rest pose")
    return True


def add_pose_animation(gltf, blob):
    if hold_pose_animation(gltf, blob):
        ensure_pose_target(gltf, blob, ARM_NODE)
        return
    animations = gltf.setdefault("animations", [])
    targets = []
    for name in ("EFB_BODY", "DH8D_D_EFB_RIM", ARM_NODE, "EFB_MOUNT", "SCR_EFB", "EFB_SCREEN"):
        index = node_index(gltf, name)
        if index is not None:
            targets.append((name, index))
    if not targets:
        return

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
        node = gltf["nodes"][index]
        payload = rest_pose_payload(node)
        view = append_view(gltf, blob, payload)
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
    print(f"added {ANIM_NAME} for {', '.join(name for name, _ in targets)}")


def ensure_pose_target(gltf, blob, name):
    index = node_index(gltf, name)
    animations = gltf.get("animations") or []
    anim = next((item for item in animations if item.get("name") == ANIM_NAME), None)
    if index is None or anim is None:
        return
    if any(channel["target"]["node"] == index for channel in anim["channels"]):
        return
    time_accessor = anim["samplers"][0]["input"]
    view = append_view(gltf, blob, rest_pose_payload(gltf["nodes"][index]))
    gltf["accessors"].append({
        "bufferView": view,
        "componentType": 5126,
        "count": 2,
        "type": "VEC3",
    })
    anim["samplers"].append({
        "input": time_accessor,
        "interpolation": "LINEAR",
        "output": len(gltf["accessors"]) - 1,
    })
    anim["channels"].append({
        "sampler": len(anim["samplers"]) - 1,
        "target": {"node": index, "path": "translation"},
    })
    print(f"added {name} to {ANIM_NAME}")


def arm_primitives(gltf):
    found = []
    for node in gltf["nodes"]:
        if "mesh" not in node:
            continue
        for prim in gltf["meshes"][node["mesh"]]["primitives"]:
            if material_name(gltf, prim) in ARM_MATS:
                found.append((node, prim))
    return found


def clear_empty_mesh(gltf, name):
    index = node_index(gltf, name)
    if index is None or "mesh" not in gltf["nodes"][index]:
        return
    mesh = gltf["meshes"][gltf["nodes"][index]["mesh"]]
    if not mesh["primitives"]:
        gltf["nodes"][index].pop("mesh", None)


def place_arm(gltf, blob, path, root, root_translation):
    items = arm_primitives(gltf)
    if not items:
        print("no arm primitives to place")
        return
    arm_index = node_index(gltf, ARM_NODE)
    only_on_arm = arm_index is not None and all(node.get("name") == ARM_NODE for node, _prim in items)
    if only_on_arm and not scene_space_mesh(gltf, blob, gltf["nodes"][arm_index], root_translation):
        needs_bake = any(mesh_needs_bake(gltf, prim) for _node, prim in items)
        if not needs_bake:
            print("arm already on EFB_ARM in local space")
            return
    baked = []
    for node, prim in items:
        scene_space = scene_space_mesh(gltf, blob, node, root_translation)
        if mesh_needs_bake(gltf, prim) or scene_space:
            baked.append(bake_primitive(gltf, blob, prim, scene_space, root_translation))
            print(f"baked {material_name(gltf, prim)} from {node.get('name')} scene_space={scene_space}")
        else:
            baked.append(prim)
            print(f"moved {material_name(gltf, prim)} from {node.get('name')}")
    strip_materials(gltf, ARM_MATS)
    clear_empty_mesh(gltf, "EFB_MOUNT")
    assign_mesh(gltf, ARM_NODE, path.stem + "_EFB_ARM", baked, root)
    mount = node_index(gltf, "EFB_MOUNT")
    shade = node_index(gltf, "SCR_EFB")
    if mount is not None and shade is not None:
        detach_from_scene(gltf, shade)
        ensure_child(gltf, mount, shade)


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: split_compiled_efb_hide.py <compiled DH8D_interior.gltf>")
    path = Path(sys.argv[1])
    gltf = json.loads(path.read_text())
    bin_path = path.with_name(gltf["buffers"][0]["uri"])
    blob = bytearray(bin_path.read_bytes())

    root = node_index(gltf, "DH8D_interior")
    if root is None:
        sys.exit("compiled model has no DH8D_interior root")
    root_translation = list(gltf["nodes"][root].get("translation") or (0.0, 0.0, 0.0))

    groups = collect_groups(gltf)
    body_node = node_index(gltf, "EFB_BODY")
    already_local = False
    if body_node is not None and "mesh" in gltf["nodes"][body_node]:
        already_local = not scene_space_mesh(gltf, blob, gltf["nodes"][body_node], root_translation)
        if already_local and not mesh_needs_bake(gltf, gltf["meshes"][gltf["nodes"][body_node]["mesh"]]["primitives"][0]):
            print("tablet meshes already use local baked vertices")

    if not already_local:
        if not groups[BODY_MAT]:
            sys.exit("compiled model has no tablet body primitive")
        baked = {BODY_MAT: [], RIM_MAT: []}
        for key in (BODY_MAT, RIM_MAT):
            for node, prim in groups[key]:
                scene_space = scene_space_mesh(gltf, blob, node, root_translation)
                # A previous split may already have parented the node under
                # DH8D_interior while leaving the scene-space vertices unchanged.
                if node.get("name") in ("EFB_BODY", "DH8D_D_EFB_RIM") and not scene_space:
                    _min, maximum = position_bounds(gltf, blob, prim)
                    scene_space = maximum[2] < 12.64
                baked[key].append(bake_primitive(gltf, blob, prim, scene_space, root_translation))
                print(f"baked {material_name(gltf, prim)} from {node.get('name')} scene_space={scene_space}")
        strip_materials(gltf, {BODY_MAT, RIM_MAT})
        body_index = assign_mesh(gltf, "EFB_BODY", path.stem + "_EFB_BODY", baked[BODY_MAT], root)
        if baked[RIM_MAT]:
            assign_mesh(
                gltf, "DH8D_D_EFB_RIM", path.stem + "_DH8D_D_EFB_RIM",
                baked[RIM_MAT], root, child_of_body=body_index,
            )

    place_arm(gltf, blob, path, root, root_translation)
    add_pose_animation(gltf, blob)
    gltf["buffers"][0]["byteLength"] = len(blob)
    bin_path.write_bytes(blob)
    path.write_text(json.dumps(gltf, separators=(",", ":")))
    print(f"updated {path}")
    print(f"updated {bin_path} ({len(blob)} bytes)")


if __name__ == "__main__":
    main()
