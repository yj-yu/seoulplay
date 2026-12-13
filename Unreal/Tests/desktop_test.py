"""Exercise the complete desktop session against baked assets on Linux."""

import os
from pathlib import Path
import subprocess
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
    prints = list((Path(work) / "SeoulPlay/SeoulPlay/Portraits").glob("*.bmp"))
    assert len(prints) == 25
    assert len({p.read_bytes() for p in prints}) == 25
    assert all(p.stat().st_size == 54+600*400*3 for p in prints)
    for name in ["lens", "proof", "album", "caption", "window", "firstSong", "secondSong", "rights", "broadcast", "streetOnly", "locked", "guide", "quilt", "turn", "studio", "restoration", "film", "offer", "fee", "publicPrint", "privatePrint", "walkMap", "districtWalk", "resident", "reflection", "interviewNotes", "plaza", "maru", "ledger", "notes", "choice", "guest", "district", "voice", "rewind", "echo", "pit", "funds", "gate", "keys", "nitro", "victory", "board", "story", "route", "request", "skyline"]:
        snap = Path(work) / f"{name}.ppm"
        assert snap.stat().st_size > 1280 * 720 * 3
        assert len(set(snap.read_bytes()[40::499])) > 100, name
