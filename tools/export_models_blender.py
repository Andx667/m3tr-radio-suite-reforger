"""Export the models from the M3TR Radio Suite (Arma 3) Blender sources to FBX for Enfusion.

Run with Blender, not Python:

    blender -b --factory-startup --python tools/export_models_blender.py -- <m3trs assets dir> <addon dir> [names...]

<m3trs assets dir> is the Arma 3 repository's assets/ folder (entities/*.blend, textures/).
Writes every model in MODELS (or only the named ones) to <addon dir>/<folder>/<name>.fbx:

- M3TRS_MR3000P          MR3000P body and battery, as the radio item (no antenna), with a copy of
                         its display for the live display (DISPLAYS)
- M3TRS_MR3000P_Antenna  short antenna, origin at its foot
- M3TRS_M3TR             M3TR manpack: radio on its battery (no antenna), for MR3000U and MR3000H
- M3TRS_M3TR_Antenna     whip; origin beside its foot, where it sits on the M3TR's ANT socket
- M3TRS_M3TR_GpsAntenna  GPS antenna; origin where it sits on the M3TR's GPS socket
- M3TRS_MR3000P_Battery, M3TRS_M3TR_Battery  battery items (the radio models keep their battery)
- M3TRS_Handset, M3TRS_SpeakerMic, M3TRS_Headset, M3TRS_HeadsetStand  accessory props

The antennas are both the antenna item and the antenna model on the radio: the prefab places
them as child entities at the offsets this script prints.

Enfusion conventions (BIKI "FBX Import"): front +Y and up +Z in Blender become Z+ and Y+ in
Enfusion; visual meshes end in _LODx; UBX_ boxes are colliders, their "usage" custom property is
the collision layer preset (BIKI "Collision Layer").
"""

import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

RADIOS = "Assets/Items/Equipment/Radios"
ACCESSORIES = "Assets/Props/Military/Radios/M3TRS_Accessories"

# Source material -> Enfusion material slot (one .emat each, in the model's Data folder)
MATERIALS = {
    "HandheltRadio": "M3TRS_MR3000P",
    "Corpus_high": "M3TRS_M3TR_Body",
    "Radio_2": "M3TRS_M3TR_Panel",
    "Radio_2_ON": "M3TRS_M3TR_Panel",
    "Telephone": "M3TRS_Handset",
    "HandRadio": "M3TRS_SpeakerMic",
    "Headphones": "M3TRS_Headset",
    "HeadphoneHolder": "M3TRS_HeadsetStand",
}

# Part placement from the Arma 3 build script (tools/build_models.py): every entity's origin is
# its own bottom centre; offsets in metres, Blender axes; rotation in degrees about Z, applied
# before the offset.
M3TR_RADIO_ON_BATTERY = 0.1249
# Antennas: the rotation is baked into the antenna model, the offset is where the prefab puts
# the antenna's child entity on the radio.
M3TR_ANTENNA_ROTATION = -96.9
CHILD_OFFSETS = {
    "M3TRS_MR3000P_Antenna": Vector((-0.0353, -0.0081, 0.1848)),
    "M3TRS_M3TR_Antenna": Vector((-0.1361, 0.0187, M3TR_RADIO_ON_BATTERY + 0.3251)),
    "M3TRS_M3TR_GpsAntenna": Vector((-0.1341, 0.0355, M3TR_RADIO_ON_BATTERY + 0.325)),
}

# Live displays: the display faces of a model (faces of the source material whose UVs lie in
# "box", pixels of the "size" texture) are copied in front of the glass ("lift" metres) with
# their own material slot and their UVs stretched over 0..1 (mirroring undone), for a render
# target material (UI drawn onto the model). The original faces keep the printed display, seen
# while the render target is hidden. Only on LOD0. "glass" is the lit area inside the box;
# only faces within "radius" metres of the largest one count (other parts reuse the texture).
DISPLAYS = {
    "M3TRS_MR3000P": {
        "material": "M3TRS_MR3000P",
        "box": (468, 982, 680, 1117),
        "glass": (478, 998, 662, 1100),
        "size": 2048,
        "slot": "M3TRS_MR3000P_Display",
        "lift": 0.0003,
        "radius": 0.04,
    },
}

# name: folder, parts [(entity, offset, rotation)], LOD1 decimate ratio (None: LOD0 only),
# collider layer preset
MODELS = {
    "M3TRS_MR3000P": (f"{RADIOS}/M3TRS_MR3000P", [
        ("mr3000p_body", (0, 0, 0), 0),
        ("mr3000p_battery", (-0.0053, -0.0004, 0), 0),
    ], 0.35, "ItemFireView"),
    "M3TRS_MR3000P_Antenna": (f"{RADIOS}/M3TRS_MR3000P", [
        ("mr3000p_antenna_short", (0, 0, 0), 0),
    ], None, "ItemFireView"),
    "M3TRS_M3TR": (f"{RADIOS}/M3TRS_M3TR", [
        ("m3tr_battery", (0, 0, 0), 0),
        ("m3tr_radio", (0, 0, M3TR_RADIO_ON_BATTERY), 0),
    ], 0.35, "ItemFireView"),
    "M3TRS_M3TR_Antenna": (f"{RADIOS}/M3TRS_M3TR", [
        ("m3tr_antenna_whip", (0, 0, 0), M3TR_ANTENNA_ROTATION),
    ], None, "ItemFireView"),
    "M3TRS_M3TR_GpsAntenna": (f"{RADIOS}/M3TRS_M3TR", [
        ("gps_antenna", (0, 0, 0), M3TR_ANTENNA_ROTATION),
    ], None, "ItemFireView"),
    "M3TRS_MR3000P_Battery": (f"{RADIOS}/M3TRS_MR3000P", [
        ("mr3000p_battery", (0, 0, 0), 0),
    ], None, "ItemFireView"),
    "M3TRS_M3TR_Battery": (f"{RADIOS}/M3TRS_M3TR", [
        ("m3tr_battery", (0, 0, 0), 0),
    ], 0.35, "ItemFireView"),
    "M3TRS_Handset": (ACCESSORIES, [("handset", (0, 0, 0), 0)], 0.35, "PropFireView"),
    "M3TRS_SpeakerMic": (ACCESSORIES, [("speaker_mic", (0, 0, 0), 0)], 0.35, "PropFireView"),
    "M3TRS_Headset": (ACCESSORIES, [("headset", (0, 0, 0), 0)], 0.35, "PropFireView"),
    "M3TRS_HeadsetStand": (ACCESSORIES, [("headset_stand", (0, 0, 0), 0)], None, "PropFireView"),
}


def load_objects(blend_path):
    """Append all mesh objects of a .blend file and return them."""
    with bpy.data.libraries.load(blend_path, link=False) as (data_from, data_to):
        data_to.objects = list(data_from.objects)
    meshes = []
    for obj in data_to.objects:
        if obj is None:
            continue
        bpy.context.scene.collection.objects.link(obj)
        if obj.type == "MESH":
            meshes.append(obj)
    return meshes


def bake_world(objects, placement):
    """Unparent, apply the world transform and then the placement to the mesh data."""
    # Appended objects keep the world matrix cached in the file, which can be stale: recompute it
    bpy.context.view_layer.update()
    for obj in objects:
        world = obj.matrix_world.copy()
        obj.parent = None
        obj.data = obj.data.copy()
        obj.data.transform(placement @ world)
        obj.matrix_world = Matrix.Identity(4)


def join(objects, name):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.object.join()
    joined = bpy.context.view_layer.objects.active
    joined.name = name
    joined.data.name = name
    # Materials that map to the same slot (Radio_2, Radio_2_ON) become one material
    targets = {}
    for slot in joined.material_slots:
        if not slot.material:
            continue
        target = MATERIALS[slot.material.name.split(".")[0]]
        if target not in targets:
            slot.material.name = target
            targets[target] = slot.material
        slot.material = targets[target]
    return joined


def make_lod(source, name, ratio):
    lod = source.copy()
    lod.data = source.data.copy()
    lod.name = name
    lod.data.name = name
    bpy.context.scene.collection.objects.link(lod)
    modifier = lod.modifiers.new("decimate", "DECIMATE")
    modifier.ratio = ratio
    bpy.ops.object.select_all(action="DESELECT")
    lod.select_set(True)
    bpy.context.view_layer.objects.active = lod
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    return lod


def add_display(obj, spec):
    """Copy of the display faces with their own material and 0..1 UVs, see DISPLAYS."""
    size = spec["size"]
    x0, y0, x1, y1 = spec["box"]
    u0, u1, v0, v1 = x0 / size, x1 / size, 1 - y1 / size, 1 - y0 / size
    mesh = obj.data
    source = next(i for i, m in enumerate(mesh.materials) if m and m.name == spec["material"])
    material = bpy.data.materials.new(spec["slot"])
    mesh.materials.append(material)
    slot = len(mesh.materials) - 1

    bm = bmesh.new()
    bm.from_mesh(mesh)
    uv_layer = bm.loops.layers.uv.active
    faces = []
    for face in bm.faces:
        if face.material_index != source:
            continue
        us = [loop[uv_layer].uv.x for loop in face.loops]
        vs = [loop[uv_layer].uv.y for loop in face.loops]
        if u0 <= sum(us) / len(us) <= u1 and v0 <= sum(vs) / len(vs) <= v1:
            faces.append(face)
    if not faces:
        raise RuntimeError(f"No display faces in {spec['box']}")
    # Other parts can reuse that bit of texture: keep the faces around the largest one
    biggest = max(faces, key=lambda f: f.calc_area())
    centre = biggest.calc_center_median()
    faces = [f for f in faces if (f.calc_center_median() - centre).length < spec["radius"]
             and f.normal.dot(biggest.normal) > 0.9]

    # Stretch over the faces' own UV bounds; mirror u if the mapping is mirrored on the model
    us = [loop[uv_layer].uv.x for f in faces for loop in f.loops]
    vs = [loop[uv_layer].uv.y for f in faces for loop in f.loops]
    fu0, fu1, fv0, fv1 = min(us), max(us), min(vs), max(vs)
    face = max(faces, key=lambda f: f.calc_area())
    a, b, c = face.loops[0], face.loops[1], face.loops[2]
    e1, e2 = b.vert.co - a.vert.co, c.vert.co - a.vert.co
    d1, d2 = b[uv_layer].uv - a[uv_layer].uv, c[uv_layer].uv - a[uv_layer].uv
    r = 1.0 / (d1.x * d2.y - d2.x * d1.y)
    tangent_u = (e1 * d2.y - e2 * d1.y) * r
    tangent_v = (e2 * d1.x - e1 * d2.x) * r
    mirrored = tangent_u.cross(tangent_v).dot(face.normal) < 0

    copy = bmesh.ops.duplicate(bm, geom=faces)
    new_faces = [g for g in copy["geom"] if isinstance(g, bmesh.types.BMFace)]
    new_verts = [g for g in copy["geom"] if isinstance(g, bmesh.types.BMVert)]
    normal = sum((f.normal * f.calc_area() for f in faces), Vector()).normalized()
    for vert in new_verts:
        vert.co += normal * spec["lift"]
    for f in new_faces:
        f.material_index = slot
        for loop in f.loops:
            u = (loop[uv_layer].uv.x - fu0) / (fu1 - fu0)
            v = (loop[uv_layer].uv.y - fv0) / (fv1 - fv0)
            loop[uv_layer].uv = (1 - u if mirrored else u, v)
    bm.to_mesh(mesh)
    bm.free()

    # Where the glass lies on the 0..1 display texture (top left origin, as in a UI layout)
    gx0, gy0, gx1, gy1 = spec["glass"]
    left = (gx0 / size - fu0) / (fu1 - fu0)
    right = (gx1 / size - fu0) / (fu1 - fu0)
    if mirrored:
        left, right = 1 - right, 1 - left
    top = 1 - ((1 - gy0 / size) - fv0) / (fv1 - fv0)
    bottom = 1 - ((1 - gy1 / size) - fv0) / (fv1 - fv0)
    pts = [v.co for v in mesh.vertices if any(v.index in p.vertices for p in mesh.polygons if p.material_index == slot)]
    low = Vector(min(p[i] for p in pts) for i in range(3))
    high = Vector(max(p[i] for p in pts) for i in range(3))
    print(f"[M3TRS] display {spec['slot']}: {len(new_faces)} faces, mirrored {mirrored}, normal {tuple(round(c, 3) for c in normal)}")
    print(f"[M3TRS] display texture {round((fu1 - fu0) * size)} x {round((fv1 - fv0) * size)} px, glass at {left:.3f} {top:.3f} .. {right:.3f} {bottom:.3f}")
    print(f"[M3TRS] display bounds (Blender) {tuple(round(c, 4) for c in low)} .. {tuple(round(c, 4) for c in high)}")


def make_box(name, min_corner, max_corner, usage):
    """UBX_ box collider spanning two corners."""
    size = Vector(max_corner) - Vector(min_corner)
    centre = (Vector(max_corner) + Vector(min_corner)) / 2
    bpy.ops.mesh.primitive_cube_add(size=1.0)
    box = bpy.context.view_layer.objects.active
    box.name = name
    box.data.name = name
    box.data.transform(Matrix.Translation(centre) @ Matrix.Diagonal(size.to_4d()))
    box["usage"] = usage
    return box


def bounds(objects):
    corners = [obj.matrix_world @ Vector(c) for obj in objects for c in obj.bound_box]
    return (Vector(min(c[i] for c in corners) for i in range(3)),
            Vector(max(c[i] for c in corners) for i in range(3)))


def export(objects, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        object_types={"MESH"},
        apply_scale_options="FBX_SCALE_ALL",
        mesh_smooth_type="FACE",
        use_custom_props=True,
        add_leaf_bones=False,
        bake_anim=False,
        path_mode="STRIP",
    )
    print(f"[M3TRS] wrote {path}")


def clear_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()
    for mesh in list(bpy.data.meshes):
        bpy.data.meshes.remove(mesh)
    for material in list(bpy.data.materials):
        bpy.data.materials.remove(material)


def build(entities, addon_dir, name):
    folder, parts, lod1_ratio, usage = MODELS[name]
    clear_scene()
    meshes = []
    for entity, offset, rotation in parts:
        objects = load_objects(os.path.join(entities, f"{entity}.blend"))
        bake_world(objects, Matrix.Translation(offset) @ Matrix.Rotation(math.radians(rotation), 4, "Z"))
        meshes += objects
    lod0 = join(meshes, f"{name}_LOD0")
    objects = [lod0]
    if lod1_ratio:
        objects.append(make_lod(lod0, f"{name}_LOD1", lod1_ratio))
    low, high = bounds([lod0])
    if name in DISPLAYS:
        add_display(lod0, DISPLAYS[name])
    objects.append(make_box(f"UBX_{name}", low, high, usage))
    print(f"[M3TRS] {name} bounds {tuple(round(v, 4) for v in low)} .. {tuple(round(v, 4) for v in high)}")
    export(objects, os.path.join(addon_dir, *folder.split("/"), f"{name}.fbx"))


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    assets_dir, addon_dir, names = args[0], args[1], args[2:] or list(MODELS)
    entities = os.path.join(assets_dir, "entities")
    for name in names:
        build(entities, addon_dir, name)
    # Enfusion axes: x, z (up), y (forward)
    for name, offset in CHILD_OFFSETS.items():
        print(f"[M3TRS] {name} child offset (Enfusion): {offset.x:.4f} {offset.z:.4f} {offset.y:.4f}")


main()
