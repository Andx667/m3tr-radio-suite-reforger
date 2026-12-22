"""Crops the World Editor overlays (navigation cube top right, axis bottom left) off the photo
scene shots of dev/Scripts/WorkbenchGame/M3TRS_Photo/M3TRS_PhotoShotPlugin.c.
Usage: python tools/crop_photos.py [source folder] [target folder]
Defaults: the Workbench profile's M3TRS_Photos folder, and its cropped/ subfolder."""
import os, sys
from PIL import Image

SOURCE = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~/Documents/My Games/ArmaReforgerWorkbench/profile/M3TRS_Photos")
TARGET = sys.argv[2] if len(sys.argv) > 2 else os.path.join(SOURCE, "cropped")
CUBE = (180, 175)   # navigation cube, from the top right corner (width, height)
AXIS = 100          # axis marker height, from the bottom

os.makedirs(TARGET, exist_ok=True)
for name in sorted(os.listdir(SOURCE)):
    if not name.lower().endswith(".png"):
        continue
    image = Image.open(os.path.join(SOURCE, name))
    w, h = image.size
    # Keep the full width below the cube, or the full height left of it: whichever is larger
    below = (0, CUBE[1], w, h - AXIS)
    left = (0, 0, w - CUBE[0], h - AXIS)
    box = max(below, left, key=lambda b: (b[2] - b[0]) * (b[3] - b[1]))
    out = name.replace(".bmp.png", ".png")
    image.crop(box).save(os.path.join(TARGET, out))
    print(f"{out}: {box[2] - box[0]} x {box[3] - box[1]}")
