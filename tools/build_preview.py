"""Renders the Workshop preview image in the look of the Arma 3 radio mods' previews.
Usage: python tools/build_preview.py <m3trs repo> [--draft] [--out file]
<m3trs repo> is the Arma 3 M3TR Radio Suite repository: its promo scene (tools/promo), models and
title style are reused, nothing is written there. Only items this mod has are on the table.
Needs Blender (see the Arma 3 repository's tools/build_models.py) and Pillow.
Default output: docs/images/preview.jpg (1920 x 1080)."""
import argparse, json, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TITLE, SUBTITLE = "M3TR RADIO SUITE", "MR3000P, MR3000U & MR3000H radios for Arma Reforger"

# Item, location, rotation. The camera looks towards -Y, so +X is left in the picture.
PLACE = [
    ["m3tr", [-0.33, -0.18, 0], [0, 0, 24]],
    ["m3tr_noant", [0.33, -0.16, 0], [-90, 180, -12]],
    ["mr3000p", [0.0, 0.17, 0], [0, 0, -14]],
    ["mr3000p_noant", [-0.24, 0.24, 0], [90, 0, 140]],
    ["mr3000p_battery", [0.16, 0.25, 0], [0, 0, -40]],
    ["mr3000p_antenna", [-0.46, 0.2, 0], [0, 0, 28]],
]
SHOT = {
    "camera": {"loc": [0.02, 1.6, 0.46], "target": [0.0, -0.1, 0.075], "lens": 36, "fstop": 5.6,
               "focus": [0.0, 0.15, 0.1]},
    "size": [1920, 1080],
}
TITLE_SPEC = {"x": 960, "y": 860, "size": 104, "anchor": "mt",
              "fade": "bottom", "fade_length": 0.42, "fade_strength": 0.92}

parser = argparse.ArgumentParser()
parser.add_argument("repo", type=Path)
parser.add_argument("--draft", action="store_true", help="few samples, for trying a layout")
parser.add_argument("--out", type=Path, default=ROOT / "docs/images/preview.jpg")
args = parser.parse_args()

promo_dir = args.repo.resolve() / "tools/promo"
sys.dont_write_bytecode = True
sys.path.insert(0, str(promo_dir))
import build_promo as promo  # noqa: E402

promo.TITLE, promo.SUBTITLE = TITLE, SUBTITLE
promo.ITEMS["m3tr"] = promo.bm.MODELS["m3tr"]["parts"]
promo.ITEMS["mr3000p_noant"] = promo.bm.MODELS["mr3000p"]["parts"][:2]
scene = json.loads((promo_dir / "shots.json").read_text())["scene"]
shot = dict(SHOT, place=PLACE)
if args.draft:
    shot["samples"] = 24
with tempfile.TemporaryDirectory() as tmp:
    image = promo.render("preview", scene, shot, tmp)
promo.title(image, TITLE_SPEC)
args.out.parent.mkdir(parents=True, exist_ok=True)
image.convert("RGB").save(args.out, quality=92)
print(args.out, image.size, round(args.out.stat().st_size / 1e6, 2), "MB")
