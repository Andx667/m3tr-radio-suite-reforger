"""Export the MR3000P models from the M3TR Radio Suite (Arma 3) Blender sources to FBX for Enfusion.

Run with Blender, not Python:

    blender -b --factory-startup --python tools/export_models_blender.py -- <m3trs assets dir> <addon dir>

<m3trs assets dir> is the Arma 3 repository's assets/ folder (entities/*.blend, textures/).
Writes, under <addon dir>/Assets/Items/Equipment/Radios/M3TRS_MR3000P/:

- M3TRS_MR3000P.fbx          body and battery, as the radio item (no antenna)
- M3TRS_MR3000P_Antenna.fbx  short antenna, origin at its foot: the antenna item and the
                             antenna model on the radio

Enfusion conventions (BIKI "FBX Import"): front +Y and up +Z in Blender become Z+ and Y+ in
Enfusion; visual meshes end in _LODx; UBX_ boxes are colliders, their "usage" custom property is
the collision layer preset (ItemFireView for inventory items).
"""

import os
import sys

import bpy
from mathutils import Matrix, Vector

# Part placement from the Arma 3 build script (tools/build_models.py, "mr3000p"): every
# entity's origin is its own bottom centre, offsets in metres, Blender axes.
BATTERY_OFFSET = Vector((-0.0053, -0.0004, 0.0))
# Where the antenna's foot sits on the radio (TNC connector, top left seen from the front).
# The prefab places the antenna child entity here, in Enfusion axes (x, z, y).
ANTENNA_OFFSET = Vector((-0.0353, -0.0081, 0.1848))

MATERIAL_NAME = "M3TRS_MR3000P"
# Decimation ratio of LOD1 (LOD0 is the source mesh)
LOD1_RATIO = 0.35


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


def bake_world(objects, offset=Vector()):
    """Unparent, apply the world transform plus an offset to the mesh data."""
    # Appended objects keep the world matrix cached in the file, which can be stale: recompute it
    bpy.context.view_layer.update()
    for obj in objects:
        world = obj.matrix_world.copy()
        obj.parent = None
        obj.data = obj.data.copy()
        obj.data.transform(Matrix.Translation(offset) @ world)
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
    for slot in joined.material_slots:
        if slot.material:
            slot.material.name = MATERIAL_NAME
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


def make_box(name, min_corner, max_corner, usage="ItemFireView"):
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


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    assets_dir, addon_dir = args[0], args[1]
    entities = os.path.join(assets_dir, "entities")
    out_dir = os.path.join(addon_dir, "Assets", "Items", "Equipment", "Radios", "M3TRS_MR3000P")

    clear_scene()

    # Radio: body + battery, one mesh
    body = load_objects(os.path.join(entities, "mr3000p_body.blend"))
    bake_world(body)
    battery = load_objects(os.path.join(entities, "mr3000p_battery.blend"))
    bake_world(battery, BATTERY_OFFSET)
    radio = join(body + battery, "M3TRS_MR3000P_LOD0")
    radio_lod1 = make_lod(radio, "M3TRS_MR3000P_LOD1", LOD1_RATIO)
    low, high = bounds([radio])
    radio_box = make_box("UBX_M3TRS_MR3000P", low, high)
    print(f"[M3TRS] radio bounds {tuple(round(v, 4) for v in low)} .. {tuple(round(v, 4) for v in high)}")
    export([radio, radio_lod1, radio_box], os.path.join(out_dir, "M3TRS_MR3000P.fbx"))

    clear_scene()

    # Antenna: origin at its foot
    antenna_parts = load_objects(os.path.join(entities, "mr3000p_antenna_short.blend"))
    bake_world(antenna_parts)
    antenna = join(antenna_parts, "M3TRS_MR3000P_Antenna_LOD0")
    low, high = bounds([antenna])
    antenna_box = make_box("UBX_M3TRS_MR3000P_Antenna", low, high)
    print(f"[M3TRS] antenna bounds {tuple(round(v, 4) for v in low)} .. {tuple(round(v, 4) for v in high)}")
    export([antenna, antenna_box], os.path.join(out_dir, "M3TRS_MR3000P_Antenna.fbx"))

    # Enfusion axes: x, z (up), y (forward)
    print(f"[M3TRS] antenna child offset (Enfusion): {ANTENNA_OFFSET.x:.4f} {ANTENNA_OFFSET.z:.4f} {ANTENNA_OFFSET.y:.4f}")


main()
