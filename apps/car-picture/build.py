# SPDX-License-Identifier: GPL-3.0-only
# build the Car View page for NBT Classic
import argparse
import os
from pathlib import Path
import shutil
import sys
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build/car-picture"
NAME = "CarPicture"
sys.path.insert(0, str(ROOT / "tools/build"))
sys.path.insert(0, str(ROOT / "platform/sport-page/panel"))
sys.path.insert(0, str(HERE / "panel"))
from layout import OPTION_TEXTS, Panel, TITLE
import qnx_toolchain as qnx
from idrive_page import write_texts, build_images, build_library, write_symbols
from session_log import build_session_log

PROGRAMS = ("nbt_log",)


def page(args, stage):
    shared = ROOT / "platform/sport-page"
    units = ("page.cpp", "visit.cpp", "subscriptions.cpp", "reports.cpp", "tick.cpp", "task.cpp", "popup.cpp", "settings.cpp")
    sources = [HERE / "page/entry.cpp", *(shared / f for f in units)]
    library = stage / f"lib{NAME}.so"
    nm, providers = build_library(args, library, sources)
    write_symbols(library, nm, providers, stage / "symbols.txt")
    build_images(stage / f"{NAME}_ALL_Images.zip", Panel().generate(stage / f"{NAME}.xml"))
    shutil.copyfile(HERE / f"page/{NAME}.manifest", stage / f"{NAME}.manifest")
    write_texts(stage / f"{NAME}_ALL_Texts.zip", (TITLE, TITLE, *OPTION_TEXTS), stage / f"{NAME}.xml")


def package(stage, folder):
    payload = folder / "payload"
    payload.mkdir(exist_ok=True)
    (payload / "nbt_sport").unlink(missing_ok=True)
    with ZipFile(folder / f"{NAME}.zip", "w") as archive:
        for path in sorted(stage.iterdir()):
            if path.name != "symbols.txt":
                info = ZipInfo(f"{NAME}/" + path.name)
                info.create_system = 3
                info.external_attr = (0o100755 if path.name in PROGRAMS else 0o100644) << 16
                archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
            path.replace(payload / path.name)


def main():
    parser = argparse.ArgumentParser()
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--hu", type=Path, help="root of the extracted NBT filesystem")
    source.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs", help="two Classic framework libraries")
    parser.add_argument("--nbt-log", type=Path, help="prebuilt nbt_log binary to package instead of compiling via qcc")
    args = parser.parse_args()
    args.sdp = qnx.sdp_root()
    args.fw = (args.hu / "opt/hmi/lib" if args.hu else args.fw).resolve()
    qnx.use_toolchain()
    folder = OUT / "page"
    folder.mkdir(exist_ok=True, parents=True)
    os.environ["TMP"] = os.environ["TEMP"] = str(folder)
    with tempfile.TemporaryDirectory(dir=folder) as temp:
        stage = Path(temp)
        page(args, stage)
        if args.nbt_log:
            shutil.copyfile(args.nbt_log, stage / "nbt_log")
        else:
            build_session_log(stage / "nbt_log")
        package(stage, folder)
    print(folder / f"{NAME}.zip")


if __name__ == "__main__":
    main()
