"""Exercise native PC stories in temporary profiles with a virtual pad."""

import os
import subprocess
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sdk = Path(os.environ["SDL_SDK"]) / "x86_64-w64-mingw32/include/SDL2"
if not (root / "Desktop/data/vehicles.bin").exists():
    raise SystemExit("Build with Desktop/build.sh linux first")
with tempfile.TemporaryDirectory() as work:
    for story in ("flight_story", "hand_story", "night_ride"):
        exe = Path(work) / story
        subprocess.run(
            [
                "g++",
                "-std=c++20",
                "-O1",
                "-Wall",
                "-Wextra",
                "-Werror",
                f"-I{sdk}",
                "-ISource/SeoulPlay",
                f"Tests/{story}.cpp",
                "-pthread",
                "-l:libSDL2-2.0.so.0",
                "-l:libGL.so.1",
                "-o",
                exe,
            ],
            cwd=root,
            check=True,
        )
        env = dict(
            os.environ,
            SDL_VIDEODRIVER="offscreen",
            SDL_AUDIODRIVER="dummy",
            XDG_DATA_HOME=str(Path(work) / (story + "-profile")),
            LIBGL_ALWAYS_SOFTWARE="1",
            MESA_SHADER_CACHE_DIR=work,
        )
        subprocess.run([exe], cwd=root, env=env, check=True)
