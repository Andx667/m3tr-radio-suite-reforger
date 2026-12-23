"""Takes the promo pictures: starts the game on the dev project's photo scene, which shoots them by
itself (dev/Scripts/Game/M3TRS_Test/M3TRS_PhotoMode.c), and saves them as PNG.
Usage: python tools/take_photos.py [target folder]
Default target: docs/images/promo. Needs port 2001 free (no other game server running)."""
import os, subprocess, sys, tempfile, time
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
TARGET = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "docs/images/promo"
GAME = Path(os.environ.get("REFORGER_DIR", "E:/SteamLibrary/steamapps/common/Arma Reforger"))
SHOT = (2560, 1440)   # window, the screen's resolution
SIZE = (1920, 1080)   # saved picture
TIMEOUT = 90          # seconds

profile = Path(tempfile.mkdtemp(prefix="m3trs_photos_"))
game = subprocess.Popen([
    str(GAME / "ArmaReforgerSteamDiag.exe"), "-server", "Worlds/M3TRS_Photo/M3TRS_Photo.ent",
    "-gproj", (ROOT / "dev/dev.gproj").as_posix(),
    "-addonsDir", f"{(ROOT / 'addon').as_posix()},{(GAME / 'addons').as_posix()}", "-addons", "1662F4601C8915EA",
    "-profile", profile.as_posix(), "-logsDir", (profile / "logs").as_posix(),
    # -fullscreen stops drawing without focus: a window of the screen's size with -forceUpdate doesn't
    "-window", "-forceUpdate", "-screenWidth", str(SHOT[0]), "-screenHeight", str(SHOT[1]),
    "-noSound", "-maxFPS", "60", "-noThrow", "-m3trsPhotos"], cwd=GAME)
done = False
end = time.time() + TIMEOUT
while not done and time.time() < end and game.poll() is None:
    time.sleep(1)
    done = any("[M3TRS photo] DONE" in log.read_text("utf-8", "ignore") for log in profile.glob("logs/**/console.log"))
if game.poll() is None:
    game.kill()
    game.wait()
if not done:
    sys.exit(f"Not finished, see the logs in {profile}")

TARGET.mkdir(parents=True, exist_ok=True)
for shot in sorted(profile.glob("**/M3TRS_Photos/*.bmp*")):
    out = TARGET / (shot.name.split(".")[0] + ".png")
    Image.open(shot).convert("RGB").resize(SIZE, Image.LANCZOS).save(out, optimize=True)
    print(out)
