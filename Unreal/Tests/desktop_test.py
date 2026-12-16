"""Exercise the complete desktop session against baked assets on Linux."""

import os
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
sdk = Path(os.environ["SDL_SDK"]) / "x86_64-w64-mingw32/include/SDL2"
if not (root / "Desktop/data/vehicles.bin").exists():
    raise SystemExit("Build with Desktop/build.sh linux first")
with TemporaryDirectory() as work:
    exe = Path(work) / "session"
    subprocess.run(
        [
            "g++",
            "-std=c++20",
            "-O2",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-I" + str(sdk),
            "-ISource/SeoulPlay",
            "Tests/desktop_session.cpp",
            "-pthread",
            "-l:libSDL2-2.0.so.0",
            "-l:libGL.so.1",
            "-o",
            str(exe),
        ],
        cwd=root,
        check=True,
    )
    env = dict(
        os.environ,
        SDL_VIDEODRIVER="offscreen",
        SDL_AUDIODRIVER="dummy",
        XDG_DATA_HOME=work,
        LIBGL_ALWAYS_SOFTWARE="1",
        MESA_SHADER_CACHE_DIR=work,
    )
    subprocess.run([exe, work], cwd=root, env=env, check=True)
    assert (Path(work) / "quilt.ppm").read_bytes() != (Path(work) / "turn.ppm").read_bytes()
    for left, right in [("firstSong", "secondSong"), ("broadcast", "streetOnly")]:
        assert (Path(work) / f"{left}.ppm").read_bytes() != (Path(work) / f"{right}.ppm").read_bytes()
    # Compare interior pixels of the lower board and the weather strip,
    # excluding the surrounding street, which also responds to the sky.
    def display_patch(name, top, bottom):
        data = (Path(work) / (name + ".ppm")).read_bytes().split(b"\n", 3)[3]
        return b"".join(data[(y*1280+415)*3:(y*1280+875)*3] for y in range(top, bottom))

    assert len({display_patch(f"notice{i}", 290, 510) for i in range(4)}) == 4
    assert len({display_patch(f"weather{i}", 109, 157) for i in range(4)}) == 4
    assert display_patch("notice3", 290, 510) == display_patch("weather1", 290, 510)
    # Overhead view, with both bowl interiors clear of text and the animated guest.
    assert len({display_patch(name, 120, 485) for name in ("emptyBowls", "cook", "noodles")}) == 3
    # Same camera and player, both policies. Compare pavement below the HUD.
    assert display_patch("movingLight", 410, 600) != display_patch("constantLight", 410, 600)
    assert display_patch("satchel", 290, 490) != display_patch("noBag", 290, 490)
    assert display_patch("roomPhoto", 250, 400) != display_patch("roomDefault", 250, 400)
    assert display_patch("railCar", 130, 540) != display_patch("railMoving", 130, 540)
    # Same animal, camera and scene, with and without the new collar.
    assert display_patch("catCare", 370, 490) != display_patch("catTagged", 370, 490)
    assert display_patch("beforePath", 470, 625) != display_patch("afterPath", 470, 625)
    # Same guest, different previous receipts. Only compare the conversation text.
    assert display_patch("paperGuest", 565, 620) != display_patch("autoGuest", 565, 620)
    photos = sorted((Path(work) / "SeoulPlay/SeoulPlay/StreetPhotos").glob("*/Seoul.bmp"))
    assert len(photos) == 29
    assert all(p.stat().st_size == 54+1280*720*3 for p in photos)
    assert display_patch("freeShot", 160, 570) != display_patch("freeShotNative", 160, 570)
    # A hidden viewfinder must export the same RGB image before the save toast.
    from PIL import Image

    with Image.open(photos[1]) as photo, Image.open(Path(work) / "freeShot.ppm") as screen:
        assert photo.size == screen.size == (1280, 720)
        assert photo.crop((0, 120, 1280, 720)).tobytes() == screen.crop((0, 120, 1280, 720)).tobytes()
        assert photo.crop((0, 0, 1280, 120)).tobytes() != screen.crop((0, 0, 1280, 120)).tobytes()
    # The same paused Namsan frame carries a different note for Bora's other choice.
    assert display_patch("boraStandard", 230, 443) == display_patch("boraVoice", 230, 443)
    assert display_patch("boraStandard", 560, 600) != display_patch("boraVoice", 560, 600)
    scenic = list((Path(work) / "Vista/StreetPhotos").glob("*/Seoul.bmp"))
    assert len(scenic) == 1
    with Image.open(scenic[0]) as photo, Image.open(Path(work) / "scenic.ppm") as screen:
        assert photo.size == screen.size == (1280, 720)
        assert photo.crop((0, 120, 1280, 720)).tobytes() == screen.crop((0, 120, 1280, 720)).tobytes()
        assert photo.crop((0, 0, 1280, 120)).tobytes() != screen.crop((0, 0, 1280, 120)).tobytes()
    # Only inspect the rendered model, excluding the option labels.
    def mirror_patch(name):
        data = (Path(work) / (name + ".ppm")).read_bytes().split(b"\n", 3)[3]
        return b"".join(data[(y*1280+125)*3:(y*1280+535)*3] for y in range(80, 610))

    assert len({mirror_patch(f"charm{i}") for i in range(1, 5)}) == 4
    assert len({mirror_patch(f"cut{i}") for i in range(1, 6)}) == 5
    assert mirror_patch("mirrorPreview") != mirror_patch("mirrorBase")
    assert len({mirror_patch(f"equipped{i}") for i in range(4)}) == 4
    prints = list((Path(work) / "SeoulPlay/SeoulPlay/Portraits").glob("*.bmp"))
    assert len(prints) == 25
    assert len({p.read_bytes() for p in prints}) == 25
    assert all(p.stat().st_size == 54+600*400*3 for p in prints)
    def wall_patch(name):
        with Image.open(Path(work) / f"{name}.ppm") as image:
            return image.crop((350, 270, 930, 450)).tobytes()

    assert wall_patch("galleryEmpty") != wall_patch("galleryHung")
    assert wall_patch("celadon") != wall_patch("apricot")
    assert wall_patch("relayAI") != wall_patch("relayPaper")
    for name in ["receiptBook", "inquiry", "relayLedger", "relayOffer", "relayWalk", "relayLocker", "relayReturn", "relayAI", "relayPaper", "galleryPick", "galleryBlue", "galleryWarm", "galleryAuto", "galleryMemory", "streetLens", "streetCredit", "silver", "beforePath", "afterPath", "railCar", "railMoving", "railPassenger", "railChoice", "railReceipt", "catObserve", "catCare", "catTagged", "catLocal", "mirrorPreview", "customWalk", "bondBook", "bondWalk", "bondStory", "bondChoice", "bondReply", "gardenLift", "garden", "valves", "crates", "gardenReceipt", "friendInvite", "friendMap", "friendWalk", "friendMeet", "friendReport", "moaHover", "moaPark", "frequencyBrief", "frequencyField", "frequencyChoice", "frequencyResult", "wave", "approaching", "welcomed", "greetingLens", "room", "roomDesk", "roomPhoto", "roomDefault", "post", "postVote", "postReceipt", "satchel", "noBag", "together", "trial", "vote", "lights", "revisitWalk", "invite", "supper", "cook", "bill", "afterSupper", "lens", "proof", "album", "caption", "window", "firstSong", "secondSong", "rights", "broadcast", "streetOnly", "locked", "guide", "quilt", "turn", "studio", "restoration", "film", "offer", "fee", "publicPrint", "privatePrint", "walkMap", "districtWalk", "resident", "reflection", "interviewNotes", "plaza", "maru", "ledger", "notes", "choice", "guest", "district", "voice", "rewind", "echo", "pit", "funds", "gate", "keys", "nitro", "victory", "board", "story", "route", "request", "skyline"]:
        snap = Path(work) / f"{name}.ppm"
        assert snap.stat().st_size > 1280 * 720 * 3
        assert len(set(snap.read_bytes()[40::499])) > 100, name
