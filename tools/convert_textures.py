"""Convert the MR3000P's glTF PBR textures to Enfusion's texture layout.

    python tools/convert_textures.py <m3trs assets dir> <addon dir>

Reads <assets>/textures/HandheltRadio_{baseColor,metallicRoughness,normal}.png (from the CC BY 4.0
model "R&S Military radio" by ~D-Try~) and writes to
<addon>/Assets/Items/Equipment/Radios/M3TRS_MR3000P/Data/:

- M3TRS_MR3000P_BCR.png  base colour (RGB) + roughness (A)
- M3TRS_MR3000P_NMO.png  normal (RG) + metallic (B) + ambient occlusion (A, white: none baked)

glTF stores roughness in G and metallic in B of metallicRoughness, and its normal maps are
OpenGL style (green up). Enfusion expects DirectX style (green down), so green is inverted;
pass --no-flip-green if the model looks lit from below in Workbench.
The emissive texture (lit display) is not used: the display looks off, as in the Arma 3 models.
"""

import os
import sys

from PIL import Image, ImageOps

MAX_SIZE = 2048


def load(path, mode):
    image = Image.open(path).convert(mode)
    if max(image.size) > MAX_SIZE:
        image = image.resize((MAX_SIZE, MAX_SIZE), Image.LANCZOS)
    return image


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    flip_green = "--no-flip-green" not in sys.argv
    textures = os.path.join(args[0], "textures")
    out_dir = os.path.join(args[1], "Assets", "Items", "Equipment", "Radios", "M3TRS_MR3000P", "Data")
    os.makedirs(out_dir, exist_ok=True)

    base = load(os.path.join(textures, "HandheltRadio_baseColor.png"), "RGB")
    _, roughness, metallic = load(os.path.join(textures, "HandheltRadio_metallicRoughness.png"), "RGB").split()
    normal_r, normal_g, _ = load(os.path.join(textures, "HandheltRadio_normal.png"), "RGB").split()
    if flip_green:
        normal_g = ImageOps.invert(normal_g)

    size = base.size
    roughness, metallic, normal_r, normal_g = (c.resize(size) for c in (roughness, metallic, normal_r, normal_g))
    occlusion = Image.new("L", size, 255)

    bcr = Image.merge("RGBA", (*base.split(), roughness))
    nmo = Image.merge("RGBA", (normal_r, normal_g, metallic, occlusion))
    bcr.save(os.path.join(out_dir, "M3TRS_MR3000P_BCR.png"))
    nmo.save(os.path.join(out_dir, "M3TRS_MR3000P_NMO.png"))
    print(f"[M3TRS] wrote BCR and NMO ({size[0]}x{size[1]}) to {out_dir}")


main()
