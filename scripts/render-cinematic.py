#!/usr/bin/env python3
"""Build motion companions. Requires g++ with OpenMP, FFmpeg and ImageMagick."""
import argparse
import os
import subprocess as sp
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "backgrounds"
SIZE = "1672x942"


def render(number):
    name = f"carbon-black-wallpapers-{number}"
    plate = sp.check_output(["magick", ROOT / f"{name}.png", "-alpha", "off",
                             "-depth", "8", "rgb:-"])
    assert len(plate) == 1672 * 941 * 3
    for kind in (["intros", "loops"] if args.kind == "all" else [args.kind + "s"]):
        dest = ROOT / kind / f"{name}.mp4"
        dest.parent.mkdir(exist_ok=True)
        preview = args.preview
        output = (preview / f"{kind}-{number}-%02d.png" if preview
                  else dest.with_suffix(".partial.mp4"))
        codec = [] if preview else [
            "-an", "-c:v", "libx264", "-threads", "4", "-preset", "slow",
            "-tune", "film", "-aq-mode", "3", "-crf", "18", "-pix_fmt",
            "yuv420p", "-movflags", "+faststart"]
        with sp.Popen([exe, str(number), kind, "preview" if preview else "all"],
                      stdin=sp.PIPE, stdout=sp.PIPE,
                      env=dict(os.environ, OMP_NUM_THREADS=str(threads))) as proc:
            proc.stdin.write(plate)
            proc.stdin.close()
            sp.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "rawvideo",
                    "-pix_fmt", "rgb24", "-s", SIZE, "-r", "24", "-i", "-",
                    *codec, output], stdin=proc.stdout, check=True)
            if proc.wait():
                raise RuntimeError(name)
        if not preview:
            output.replace(dest)
            print(dest, dest.stat().st_size, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--number", type=int, choices=range(1, 5), action="append")
    parser.add_argument("--kind", choices=["intro", "loop", "all"], default="all")
    parser.add_argument("--preview", type=Path, help="Write sampled PNGs here instead")
    args = parser.parse_args()
    if args.preview:
        args.preview.mkdir(exist_ok=True, parents=True)
    numbers = args.number or range(1, 5)
    workers = min(len(numbers), max(1, os.cpu_count() // 6))
    threads = max(1, min(12, os.cpu_count() // workers - 3))
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "fog"
        sp.run(["g++", "-std=c++17", "-O3", "-march=native", "-ffast-math",
                "-fopenmp", Path(__file__).with_name("fog.cpp"), "-o", exe], check=True)
        with ThreadPoolExecutor(workers) as pool:
            list(pool.map(render, numbers))
