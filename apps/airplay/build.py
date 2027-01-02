# SPDX-License-Identifier: GPL-3.0-only
# build the AirPlay Multimedia iDrive plugin, its resources, session logger and receiver payload
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
PAGE_DIR = HERE / "page"
DEFAULT_OUT = ROOT / "build/airplay/page"
DEFAULT_RECEIVER = ROOT.parent / "NBT_MEDIA_PLATFORM/build/m5/nbt_airplay.stripped"

sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(PAGE_DIR))
from art import frames
from idrive_page import build
from page_layout import TEXTS, write
import qnx_toolchain as qnx


def build_nbt_log(sdp, target):
    host = sdp / "host/win32/x86"
    env = os.environ.copy()
    env.update(QNX_HOST=str(host), QNX_TARGET=str(sdp / "target/qnx6"))
    env["PATH"] = str(host / "usr/bin") + os.pathsep + env["PATH"]
    log_dir = ROOT / "platform/session-log"
    sources = [str(log_dir / name) for name in ("nbt_log.c", "lines.c", "disk.c")]
    subprocess.run([
        str(host / "usr/bin/ntox86-gcc.exe"), "-O2", "-Wall", "-D_QNX_SOURCE", "-std=gnu99", "-s",
        "-I" + str(ROOT), *sources, "-o", str(target),
    ], env=env, check=True)


def build_programs(receiver_path):
    def _programs(args, staging):
        build_nbt_log(args.sdp, staging / "nbt_log")
        if not receiver_path.is_file():
            builder = ROOT.parent / "NBT_MEDIA_PLATFORM/scripts/build_airplay.py"
            if builder.is_file():
                subprocess.run([sys.executable, "-B", str(builder)], check=True)
        if not receiver_path.is_file():
            raise FileNotFoundError(f"Missing nbt_airplay binary: {receiver_path}")
        shutil.copyfile(receiver_path, staging / "nbt_airplay")
        return ("nbt_log", "nbt_airplay")
    return _programs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdp", type=Path, default=qnx.sdp_root())
    parser.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs",
                        help="directory with libAppFramework.A.so and libCoreFramework.A.so")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    parser.add_argument("--receiver", type=Path, default=DEFAULT_RECEIVER,
                        help="path to stripped QNX nbt_airplay executable")
    args = parser.parse_args()
    args.fw = args.fw.resolve()
    args.out.mkdir(exist_ok=True, parents=True)
    os.environ["TMP"] = os.environ["TEMP"] = str(args.out)
    qnx.use_toolchain()
    build(PAGE_DIR, "AirPlay",
          ["entry.cpp", "page.cpp", "draw.cpp", "settings.cpp", "service.cpp"],
          TEXTS, frames(), layout=write, programs=build_programs(args.receiver), args=args)
    print(args.out / "AirPlay.zip")


if __name__ == "__main__":
    main()
