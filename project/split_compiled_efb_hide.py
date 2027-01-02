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

This script moves the tablet body, rim, and arm onto named nodes and
converts those vertices back into DH8D_interior local space. The moved
meshes keep the compiled interleaved vertex buffer, byteStride 36, and the
compiled index buffer. A local-space bake that writes each attribute into
its own buffer with no byteStride leaves the nodes in the file, but the sim
does not draw them. The compiled EFB_MOUNT node has no mesh of its own, so
the arm is placed on EFB_ARM. The script also writes DH8D_EFB_POSE_anim so
the shown key restores every tablet node, including EFB_SCREEN, to the rest
pose it had before the hide. The screen stays on the tablet. The model XML
hides it with the body, rim, and arm.

Usage:
  python3 project/split_compiled_efb_hide.py <compiled DH8D_interior.gltf>
"""
import json
import struct
import sys
from collections import Counter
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


def uses_compiled_layout(gltf, prim):
    accessor = gltf["accessors"][prim["attributes"]["POSITION"]]
    view = gltf["bufferViews"][accessor["bufferView"]]
    return view.get("name") == "BufferViewVertexND" and view.get("byteStride") == 36


def position_accessor(gltf, prim):
    return gltf["accessors"][prim["attributes"]["POSITION"]]


def read_position(gltf, blob, accessor, vertex):
    raw = read_vertex_bytes(gltf, blob, accessor, vertex)
    return struct.unpack_from("<fff", raw, 0)


def write_position(gltf, blob, accessor, vertex, xyz):
    view = gltf["bufferViews"][accessor["bufferView"]]
    stride = view.get("byteStride") or 12
    offset = (view.get("byteOffset") or 0) + (accessor.get("byteOffset") or 0) + vertex * stride
    struct.pack_into("<fff", blob, offset, xyz[0], xyz[1], xyz[2])


def refresh_position_bounds(gltf, blob, accessor):
    xs, ys, zs = [], [], []
    for vertex in range(accessor["count"]):
        x, y, z = read_position(gltf, blob, accessor, vertex)
        xs.append(x)
        ys.append(y)
        zs.append(z)
    accessor["min"] = [min(xs), min(ys), min(zs)]
    accessor["max"] = [max(xs), max(ys), max(zs)]


def primitive_is_scene_space(gltf, blob, prim, root_translation):
    _minimum, maximum = position_bounds(gltf, blob, prim)
    screen = node_index(gltf, "EFB_SCREEN")
    if screen is not None and "mesh" in gltf["nodes"][screen]:
        screen_prim = gltf["meshes"][gltf["nodes"][screen]["mesh"]]["primitives"][0]
        _smin, smax = position_bounds(gltf, blob, screen_prim)
        if material_name(gltf, prim) in ARM_MATS:
            # The arm tube ends short of the screen. Its local z stays
            # within 0.15 m of the screen. Scene-space z is lower by the
            # root translation as well, so it falls past that gap.
            return maximum[2] < smax[2] - 0.15
        if maximum[2] < smax[2] - 0.03:
            return True
        if maximum[2] > smax[2] - 0.01:
            return False
    if material_name(gltf, prim) in ARM_MATS:
        return maximum[2] < 12.51
    return abs(root_translation[2]) > 0.01 and maximum[2] < 12.64


def localize_compiled_primitive(gltf, blob, prim, root_translation, force=False):
    if not uses_compiled_layout(gltf, prim):
        sys.exit("tablet primitive is not on the compiled interleaved buffer")
    if not force and not primitive_is_scene_space(gltf, blob, prim, root_translation):
        return
    accessor = position_accessor(gltf, prim)
    base, count = primitive_vertices(gltf, prim)
    for vertex in range(base, base + count):
        x, y, z = read_position(gltf, blob, accessor, vertex)
        write_position(gltf, blob, accessor, vertex, (
            x - root_translation[0],
            y - root_translation[1],
            z - root_translation[2],
        ))
    refresh_position_bounds(gltf, blob, accessor)
    print(f"localized {material_name(gltf, prim)} in the compiled vertex buffer")


def compiled_batches(gltf):
    batches = []
    seen = set()
    for node in gltf["nodes"]:
        if "mesh" not in node:
            continue
        for prim in gltf["meshes"][node["mesh"]]["primitives"]:
            if not uses_compiled_layout(gltf, prim):
                continue
            key = (prim["attributes"]["POSITION"], prim["indices"])
            if key in seen:
                continue
            extras = (prim.get("extras") or {}).get("ASOBO_primitive") or {}
            position = gltf["accessors"][prim["attributes"]["POSITION"]]
            # A named screen mesh owns its vertices. A static batch shares one
            # accessor across several primitives, so its count is larger than
            # any one tablet slice.
            if position["count"] == extras.get("VertexCount", position["count"]) and extras.get("BaseVertexIndex", 0) == 0:
                if material_name(gltf, prim) not in TABLET_MATS:
                    continue
            seen.add(key)
            batches.append(prim)
    return batches


def index_values(gltf, blob, prim):
    accessor = gltf["accessors"][prim["indices"]]
    view = gltf["bufferViews"][accessor["bufferView"]]
    component = accessor["componentType"]
    size = COMPONENT_SIZE[component]
    fmt = {5121: "<B", 5123: "<H", 5125: "<I"}[component]
    base = (view.get("byteOffset") or 0) + (accessor.get("byteOffset") or 0)
    values = []
    for i in range(accessor["count"]):
        values.append(struct.unpack_from(fmt, blob, base + i * size)[0])
    return values


def window_matches(keys, vertex_count, target):
    matches = []
    window = Counter()
    for index, key in enumerate(keys):
        window[key] += 1
        if index >= vertex_count:
            old = keys[index - vertex_count]
            window[old] -= 1
            if window[old] == 0:
                del window[old]
        if index >= vertex_count - 1 and window == target:
            matches.append(index - vertex_count + 1)
    return matches


def find_vertex_slice(gltf, blob, prim, batch, vertex_count):
    accessor = position_accessor(gltf, batch)
    if accessor["count"] < vertex_count:
        return None
    baked = Counter(attribute_signature(gltf, blob, prim, vertex) for vertex in range(vertex_count))
    shared = [attribute_signature(gltf, blob, batch, vertex) for vertex in range(accessor["count"])]
    matches = window_matches(shared, vertex_count, baked)
    if len(matches) == 1:
        return matches[0]
    return None


def attribute_signature(gltf, blob, prim, vertex):
    parts = []
    for name in sorted(prim["attributes"]):
        if name == "POSITION":
            continue
        accessor = gltf["accessors"][prim["attributes"][name]]
        parts.append(read_vertex_bytes(gltf, blob, accessor, vertex))
    return b"".join(parts)


def triangle_signature(indices, signatures, offset):
    return tuple(sorted((
        signatures[indices[offset]],
        signatures[indices[offset + 1]],
        signatures[indices[offset + 2]],
    )))


def triangle_sequence(indices, signatures):
    return [triangle_signature(indices, signatures, offset) for offset in range(0, len(indices), 3)]


def find_index_window(indices, vertex_count, index_count, signatures, baked_triangles):
    if index_count <= 0 or index_count > len(indices) or index_count % 3:
        return None
    matches = []
    bad = sum(1 for value in indices[:index_count] if value >= vertex_count)
    start = 0
    while start + index_count <= len(indices):
        if bad == 0:
            window = indices[start:start + index_count]
            if triangle_sequence(window, signatures) == baked_triangles:
                matches.append(start)
        if start + index_count < len(indices):
            for offset in range(3):
                if indices[start + offset] >= vertex_count:
                    bad -= 1
                if indices[start + index_count + offset] >= vertex_count:
                    bad += 1
        start += 3
    if not matches:
        return None
    # A window shifted by one triangle can repeat the same triangle set
    # after it reads past the compiled slice. The bake kept the triangles
    # in compiled order, so the original StartIndex is the earliest match.
    return min(matches)


def recover_baked_primitive(gltf, blob, prim, root_translation):
    extras = (prim.get("extras") or {}).get("ASOBO_primitive") or {}
    vertex_count = extras.get("VertexCount", gltf["accessors"][prim["attributes"]["POSITION"]]["count"])
    primitive_count = extras.get("PrimitiveCount")
    if primitive_count is None:
        sys.exit(f"baked {material_name(gltf, prim)} has no PrimitiveCount")
    recovered = []
    baked_indices = read_indices(gltf, blob, prim)
    for batch in compiled_batches(gltf):
        if gltf["accessors"][batch["indices"]]["count"] < len(baked_indices):
            continue
        base = find_vertex_slice(gltf, blob, prim, batch, vertex_count)
        if base is None:
            continue
        if any(index < 0 or index >= vertex_count for index in baked_indices):
            continue
        baked_signatures = [attribute_signature(gltf, blob, prim, vertex) for vertex in range(vertex_count)]
        shared_signatures = [
            attribute_signature(gltf, blob, batch, base + vertex)
            for vertex in range(vertex_count)
        ]
        start = find_index_window(
            index_values(gltf, blob, batch),
            vertex_count,
            len(baked_indices),
            shared_signatures,
            triangle_sequence(baked_indices, baked_signatures),
        )
        if start is None:
            continue
        recovered.append((batch, base, start))
    if len(recovered) != 1:
        sys.exit(f"could not restore baked {material_name(gltf, prim)} to the compiled buffer")
    batch, base, start = recovered[0]
    restored_extras = {
        "PrimitiveCount": primitive_count,
        "VertexCount": vertex_count,
        "VertexType": extras.get("VertexType", "VTX"),
        "VertexVersion": extras.get("VertexVersion", 2),
    }
    if base:
        restored_extras["BaseVertexIndex"] = base
    if start:
        restored_extras["StartIndex"] = start
    if "UVLength" in extras:
        restored_extras["UVLength"] = extras["UVLength"]
    if "UV2Length" in extras:
        restored_extras["UV2Length"] = extras["UV2Length"]
    restored = {
        "attributes": dict(batch["attributes"]),
        "indices": batch["indices"],
        "material": prim["material"],
        "mode": prim.get("mode", 4),
        "extras": {"ASOBO_primitive": restored_extras},
    }
    print(
        f"restored {material_name(gltf, prim)} to the compiled interleaved buffer "
        f"base={base} start={start}"
    )
    return restored


def node_is_scene_root(gltf, node):
    index = next(i for i, item in enumerate(gltf["nodes"]) if item is node)
    return index in gltf["scenes"][gltf["scene"]]["nodes"]


def prepare_tablet_primitive(gltf, blob, node, prim, root_translation):
    recovered = not uses_compiled_layout(gltf, prim)
    if recovered:
        # The bake left the original compiled vertices in scene space.
        prim = recover_baked_primitive(gltf, blob, prim, root_translation)
    if recovered or node_is_scene_root(gltf, node) or primitive_is_scene_space(gltf, blob, prim, root_translation):
        localize_compiled_primitive(gltf, blob, prim, root_translation, force=True)
    return prim


def material_primitives(gltf, materials):
    found = []
    for node in gltf["nodes"]:
        if "mesh" not in node:
            continue
        for prim in gltf["meshes"][node["mesh"]]["primitives"]:
            if material_name(gltf, prim) in materials:
                found.append((node, prim))
    return found


def clear_empty_mesh(gltf, name):
    index = node_index(gltf, name)
    if index is None or "mesh" not in gltf["nodes"][index]:
        return
    mesh = gltf["meshes"][gltf["nodes"][index]["mesh"]]
    if not mesh["primitives"]:
        gltf["nodes"][index].pop("mesh", None)


def place_materials(gltf, blob, path, root, root_translation, materials, node_name, child_of_body=None):
    items = material_primitives(gltf, materials)
    if not items:
        print(f"no {node_name} primitives to place")
        return None
    prepared = []
    for node, prim in items:
        prepared.append(prepare_tablet_primitive(gltf, blob, node, prim, root_translation))
        print(f"kept {material_name(gltf, prim)} from {node.get('name')} on the compiled buffer")
    strip_materials(gltf, materials)
    clear_empty_mesh(gltf, "EFB_MOUNT")
    return assign_mesh(
        gltf, node_name, path.stem + "_" + node_name, prepared, root, child_of_body=child_of_body,
    )


def place_arm(gltf, blob, path, root, root_translation):
    place_materials(gltf, blob, path, root, root_translation, ARM_MATS, ARM_NODE)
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
    if not groups[BODY_MAT] and not groups[RIM_MAT] and not groups["ARM"]:
        print("no tablet primitives in this model")
        return

    body_index = place_materials(
        gltf, blob, path, root, root_translation, {BODY_MAT}, "EFB_BODY",
    )
    if groups[RIM_MAT]:
        place_materials(
            gltf, blob, path, root, root_translation, {RIM_MAT}, "DH8D_D_EFB_RIM",
            child_of_body=body_index,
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
