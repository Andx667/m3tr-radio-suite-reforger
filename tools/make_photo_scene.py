"""Usage: python tools/make_photo_scene.py dev/Worlds/M3TRS_Photo/M3TRS_Photo_Layers/default.layer
Writes the photo scene layer of dev/Worlds/M3TRS_Photo (an Arland sub-scene).
Scene centre = table centre; table level, long side along x, radio fronts towards -z (camera side).
Ground heights from a plane fitted to terrain samples around the centre."""
import sys

LAYER = sys.argv[1]
CX, CZ = 3000.0, 3000.0
H0, DX, DZ = 24.094, -0.006, -0.0625   # terrain height at centre, slope per metre in x and z
TABLE_TOP = 0.9                         # TableMilitary_US_01 top (vanilla Table_Radio_US_01)

def ground(x, z):
    return H0 + DX * x + DZ * z

# Table on its lower (back) edge: front legs sink a few cm into the grass rather than float
TABLE_Y = min(ground(0, 0.4), ground(0, -0.4))
TOP = TABLE_Y + TABLE_TOP

P = {
    "table": ("GenericEntity", "{7762F50A860DD074}Prefabs/Props/Military/Furniture/TableMilitary_US_01.et"),
    "chair": ("GenericEntity", "{55973C5B0950D4AB}Prefabs/Props/Military/Furniture/ChairMilitary_US_01.et"),
    "tent": ("StaticModelEntity", "{01AE5FD77A9A4C21}Prefabs/Structures/Military/Camps/TentSmallUS_01/TentSmallUS_01.et"),
    "sandbag_long": ("GenericEntity", "{21D83950DF36F250}Prefabs/Props/Military/Sandbags/Sandbag_01_long_burlap.et"),
    "sandbag_round": ("GenericEntity", "{B31A14BC1A0E7776}Prefabs/Props/Military/Sandbags/Sandbag_01_round_burlap.et"),
    "generator": ("GenericEntity", "{4F6BB0502ED3EFBB}Prefabs/Props/Military/Generators/GeneratorPortable_US_01_Off.et"),
    "ammo": ("GenericEntity", "{AFD43C42CFAF65E3}Prefabs/Props/Military/AmmoBoxes/AmmoBox_556x45_840rnd.et"),
    "mre": ("GenericEntity", "{24F9FA667DE0B56E}Prefabs/Props/Military/Camps/BoxMRE_01.et"),
    "lantern": ("GameEntity", "{50E6A3845C9F20FD}Prefabs/Props/Military/Camps/LanternMilitary_US_01.et"),
    "map": ("GenericEntity", "{D60220233693B077}Prefabs/Items/Equipment/Maps/Map_Paper_01/Map_Paper_01_unfolded_table.et"),
    "binoculars": ("GenericEntity", "{0CF54B9A85D8E0D4}Prefabs/Items/Equipment/Binoculars/Binoculars_M22/Binoculars_M22.et"),
    "compass": ("GenericEntity", "{61D4F80E49BF9B12}Prefabs/Items/Equipment/Compass/Compass_SY183.et"),
    # Ours: props (static, battery and antenna fitted) and accessories
    "m3tr": ("GenericEntity", "{5E15CB2122C57976}Prefabs/Props/Military/Radios/M3TRS/M3TRS_M3TR_Prop.et"),
    "mr3000p": ("GenericEntity", "{E805E52C7941EF0A}Prefabs/Props/Military/Radios/M3TRS/M3TRS_MR3000P_Prop.et"),
    "handset": ("GenericEntity", "{AA14C9DE8015A9C6}Prefabs/Props/Military/Radios/M3TRS/M3TRS_Handset.et"),
    "speakermic": ("GenericEntity", "{97F4EB789A3176B1}Prefabs/Props/Military/Radios/M3TRS/M3TRS_SpeakerMic.et"),
    "mr3000p_battery": ("GenericEntity", "{36F81F22DECC662A}Prefabs/Items/Equipment/Radios/M3TRS_MR3000P_Battery.et"),
}

out = []

def put(name, key, x, z, yaw=0.0, y=None, on_table=False):
    cls, prefab = P[key]
    if y is None:
        y = TOP if on_table else ground(x, z)
    angles = f"\n angles 0 {yaw:g} 0" if yaw else ""
    out.append(f'{cls} {name} : "{prefab}" {{\n coords {CX + x:.3f} {y:.3f} {CZ + z:.3f}{angles}\n}}\n')

# Table and what's on it (table-local x, z; fronts towards -z)
put("M3TRS_Photo_Table", "table", 0, 0, y=TABLE_Y)
put("M3TRS_Photo_Map", "map", 0.28, 0.08, yaw=6, on_table=True)
put("M3TRS_Photo_M3TR", "m3tr", -0.32, 0.06, yaw=192, on_table=True)  # model front is +z
# Handset and speaker mic left out: their models are about twice too big (cables included)
put("M3TRS_Photo_MR3000P", "mr3000p", 0.16, -0.12, yaw=-18, y=TOP + 0.002)
put("M3TRS_Photo_MR3000P_Battery", "mr3000p_battery", 0.30, -0.27, yaw=70, y=TOP + 0.002)
put("M3TRS_Photo_Compass", "compass", 0.50, -0.22, yaw=20, y=TOP + 0.002)
put("M3TRS_Photo_Binoculars", "binoculars", 0.50, 0.24, yaw=60, on_table=True)
# Lantern left out: the World Editor draws a red box around its light, which shows in the shots

# Around the table
put("M3TRS_Photo_Chair", "chair", 0.10, 0.80, yaw=180)
put("M3TRS_Photo_M3TR_Ground", "m3tr", -1.05, -0.35, yaw=208)
put("M3TRS_Photo_AmmoBox", "ammo", -1.45, 0.55, yaw=8)
put("M3TRS_Photo_MRE", "mre", -1.55, 1.15, yaw=-12)
put("M3TRS_Photo_Generator", "generator", 2.30, 1.20, yaw=-30)
put("M3TRS_Photo_Sandbag_1", "sandbag_long", -2.60, -0.40, yaw=80)
put("M3TRS_Photo_Sandbag_2", "sandbag_round", 2.90, -1.00, yaw=-20)
put("M3TRS_Photo_Tent", "tent", 0.40, 4.80)

# Play mode: managers, spawn point, the test loadout (MR3000P in pocket, MR3000U in backpack)
L = f'''SCR_AIWorld AIWorld1 : "{{E0A05C76552E7F58}}Prefabs/AI/SCR_AIWorld.et" {{
 coords {CX - 20:.3f} {ground(-20, -20):.3f} {CZ - 20:.3f}
}}
PerceptionManager PerceptionManager1 : "{{028DAEAD63E056BE}}Prefabs/World/Game/PerceptionManager.et" {{
 coords {CX - 21:.3f} {ground(-21, -20):.3f} {CZ - 20:.3f}
}}
RadioManagerEntity RadioManager1 : "{{B8E09FAB91C4ECCD}}Prefabs/Systems/Radio/RadioManager.et" {{
 coords {CX - 22:.3f} {ground(-22, -20):.3f} {CZ - 20:.3f}
}}
SCR_BaseGameMode GameMode_Plain1 : "{{1B76F75A3175E85C}}Prefabs/MP/Modes/Plain/GameMode_Plain.et" {{
 coords {CX - 23:.3f} {ground(-23, -20):.3f} {CZ - 20:.3f}
}}
SCR_FactionManager FactionManager_USxUSSR1 : "{{589540B35EBA8CDC}}Prefabs/MP/Managers/Factions/FactionManager_USxUSSR.et" {{
 coords {CX - 24:.3f} {ground(-24, -20):.3f} {CZ - 20:.3f}
}}
SCR_LoadoutManager LoadoutManager_M3TRS_Photo : "{{AA4E7419A1FF65B0}}Prefabs/MP/Managers/Loadouts/LoadoutManager_Base.et" {{
 m_aPlayerLoadouts {{
  SCR_FactionPlayerLoadout "{{6A0F3E81C2D94B57}}" : "{{CD2D7DE9699701DB}}Configs/Loadouts/US/Regular/Loadout_US_Base.conf" {{
   m_sLoadoutName "M3TRS tester"
   m_sLoadoutResource "{{FC920F616B14F7C5}}Prefabs/Characters/M3TRS_Test_Character.et"
   m_sLoadoutImage "{{2B0877799B9B6C66}}UI/Textures/EditorPreviews/Characters/BLUFOR/US_Army/Character_US_Rifleman.edds"
  }}
 }}
 coords {CX - 25:.3f} {ground(-25, -20):.3f} {CZ - 20:.3f}
}}
SCR_SpawnPoint SpawnPoint_US1 : "{{5A2220DD0C16958B}}Prefabs/MP/Spawning/SpawnPoint_US.et" {{
 coords {CX + 0.5:.3f} {ground(0.5, -3.0):.3f} {CZ - 3.0:.3f}
}}
'''
open(LAYER, "w", newline="\n").write(L + "".join(out))
print(f"table at y {TABLE_Y:.3f}, top {TOP:.3f}; {len(out)} scene entities")
