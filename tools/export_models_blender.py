"""Export the models from the M3TR Radio Suite (Arma 3) Blender sources to FBX for Enfusion.

Run with Blender, not Python:

    blender -b --factory-startup --python tools/export_models_blender.py -- <m3trs assets dir> <addon dir> [names...]

<m3trs assets dir> is the Arma 3 repository's assets/ folder (entities/*.blend, textures/).
Writes every model in MODELS (or only the named ones) to <addon dir>/<folder>/<name>.fbx:

- M3TRS_MR3000P          MR3000P body and battery, as the radio item (no antenna)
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
