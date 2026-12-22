"""Convert the glTF PBR textures of the M3TR Radio Suite sources to Enfusion's texture layout.

    python tools/convert_textures.py <m3trs assets dir> <addon dir> [--no-flip-green] [names...]

Reads <assets>/textures/<Source>_{baseColor,metallicRoughness,normal}.png (from the CC BY 4.0 model
"R&S Military radio" by ~D-Try~) and writes, for every set in TEXTURES (or only the named ones),
into <addon>/<folder>/:

- <Name>_BCR.png  base colour (RGB) + roughness (A)
- <Name>_NMO.png  normal (RG) + metallic (B) + ambient occlusion (A, white: none baked)

glTF stores roughness in G and metallic in B of metallicRoughness, and its normal maps are
OpenGL style (green up). Enfusion expects DirectX style (green down), so green is inverted;
pass --no-flip-green if the models look lit from below in Workbench.
The emissive textures (lit displays) are not used: the displays look off, as in the Arma 3 models.
"""

import os
import sys

from PIL import Image, ImageOps

RADIOS = "Assets/Items/Equipment/Radios"
ACCESSORIES = "Assets/Props/Military/Radios/M3TRS_Accessories"

# Output name: (source texture prefix, folder in the addon, largest size)
TEXTURES = {
    "M3TRS_MR3000P": ("HandheltRadio", f"{RADIOS}/M3TRS_MR3000P/Data", 2048),
    "M3TRS_M3TR_Body": ("Corpus_high", f"{RADIOS}/M3TRS_M3TR/Data", 2048),
    "M3TRS_M3TR_Panel": ("Radio_2", f"{RADIOS}/M3TRS_M3TR/Data", 2048),
    # Small props: 1024 is plenty, the sources are 4096
    "M3TRS_Handset": ("Telephone", f"{ACCESSORIES}/Data", 1024),
    "M3TRS_SpeakerMic": ("HandRadio", f"{ACCESSORIES}/Data", 1024),
    "M3TRS_Headset": ("Headphones", f"{ACCESSORIES}/Data", 1024),
    "M3TRS_HeadsetStand": ("HeadphoneHolder", f"{ACCESSORIES}/Data", 1024),
}


def load(path, mode, size):
    image = Image.open(path).convert(mode)
    if max(image.size) > size:
        image = image.resize((size, size), Image.LANCZOS)
    return image


def convert(textures, addon_dir, name, flip_green):
    source, folder, max_size = TEXTURES[name]
    out_dir = os.path.join(addon_dir, *folder.split("/"))
    os.makedirs(out_dir, exist_ok=True)

    base = load(os.path.join(textures, f"{source}_baseColor.png"), "RGB", max_size)
    size = base.size
    _, roughness, metallic = load(os.path.join(textures, f"{source}_metallicRoughness.png"), "RGB", max_size).split()
    normal_r, normal_g, _ = load(os.path.join(textures, f"{source}_normal.png"), "RGB", max_size).split()
    if flip_green:
        normal_g = ImageOps.invert(normal_g)

    roughness, metallic, normal_r, normal_g = (c.resize(size) for c in (roughness, metallic, normal_r, normal_g))
    occlusion = Image.new("L", size, 255)

    Image.merge("RGBA", (*base.split(), roughness)).save(os.path.join(out_dir, f"{name}_BCR.png"))
    Image.merge("RGBA", (normal_r, normal_g, metallic, occlusion)).save(os.path.join(out_dir, f"{name}_NMO.png"))
    print(f"[M3TRS] {name}: BCR and NMO ({size[0]}x{size[1]}) in {folder}")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    flip_green = "--no-flip-green" not in sys.argv
    textures, addon_dir, names = os.path.join(args[0], "textures"), args[1], args[2:] or list(TEXTURES)
    for name in names:
        convert(textures, addon_dir, name, flip_green)


main()
