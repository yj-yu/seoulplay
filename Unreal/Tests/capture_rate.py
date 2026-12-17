"""Check fixed-step desktop capture at all three supported rates."""

import argparse
import os
import subprocess
import tempfile
from pathlib import Path


def check(executable):
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory() as out:
        env = dict(
            os.environ,
            SDL_VIDEODRIVER="offscreen",
            SDL_AUDIODRIVER="dummy",
            LIBGL_ALWAYS_SOFTWARE="1",
            XDG_DATA_HOME=out,
        )
        result = []
        for fps in (20, 30, 60, 24):
            count = fps // 10
            folder = Path(out) / str(fps)
            args = [executable, "--capture", folder, "2", "3", str(count), "480", "pierCrane", "0"]
            if fps != 20:
                args.append(str(fps))
            capture = subprocess.run(args, env=env, cwd=root, capture_output=True, check=False)
            if fps == 24:
                assert (
                    capture.returncode and b"Capture rate must be" in capture.stderr + capture.stdout
                )
                continue
            if capture.returncode:
                raise RuntimeError(capture.stderr + capture.stdout)
            assert (folder / "audio.f32").stat().st_size == 4800 * 2 * 4
            frames = sorted(folder.glob("*.ppm"))
            assert len(frames) == count
            pixels = frames[-1].read_bytes().split(b"\n", 3)
            assert pixels[:3] == [b"P6", b"480 270", b"255"]
            assert len(pixels[3]) == 480 * 270 * 3
            assert frames[0].read_bytes() != frames[-1].read_bytes()
            result.append(pixels[3])
        # Last frame in each take represents the sixth simulation update.
        assert result[0] == result[1] == result[2]
        print("20, 30 and 60 fps match at tick six with 4,800 stereo samples per take")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("executable", type=Path)
    check(parser.parse_args().executable.resolve(strict=True))
