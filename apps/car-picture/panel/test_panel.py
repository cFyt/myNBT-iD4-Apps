# SPDX-License-Identifier: GPL-3.0-only
# offline checks of the Car View XML description and installed F10 M-Sport PNG archive
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(ROOT / "tools/build"), str(ROOT / "platform/sport-page/panel"), str(HERE)]
from idrive_page import IMAGE_LIMIT_BYTES, check_description
from media import MEDIA_CARD_LAYERS, TOOLBAR_SIZE, toolbar_icons
from overlays import LAYERS, showroom_floors, theme_atmosphere


def main():
    payload = ROOT / "build/car-picture/page/payload"
    xml = payload / "CarPicture.xml"
    archive = payload / "CarPicture_ALL_Images.zip"
    check_description(xml)
    assert archive.stat().st_size < IMAGE_LIMIT_BYTES

    root = ET.parse(xml).getroot()
    main = next(state for state in root.findall(".//hmiStates/*") if state.get("id") == "10")
    assert main.tag == "toolbarHmiState"
    images = [node.get("model") for node in main.findall("components/image")]
    assert (
        images.index("224")
        < images.index("215")
        < images.index("201")
        < images.index("203")
        < images.index("202")
        < images.index("200")
        < images.index("216")
        < images.index("213")
        < images.index("208")
        < images.index("207")
        < images.index("210")
        < images.index("225")
        < images.index("218")
    )
    assert main.findall("components/button") == []
    toolbar_btns = [node.get("id") for node in main.findall("toolbarComponents/button")]
    assert toolbar_btns == ["101", "102", "103", "104"]
    labels = [node.get("model") for node in main.findall("components/label")]
    assert labels == ["240", "241", "242", "243"]
    option_btns = [node.get("id") for node in main.findall("optionComponents/button")]
    assert option_btns[:1] == ["850"]
    display = next(state for state in root.findall(".//hmiStates/hmiState") if state.get("id") == "853")
    assert [r.get("id") for r in display.findall("components/radiobutton")] == ["854", "855", "856", "858"]

    with ZipFile(archive) as zf:
        names = set(zf.namelist())
        expected = {f"{i}.png" for i in range(55000, 55090)}
        assert names == expected, f"unexpected image set: {sorted(names ^ expected)}"
        for name in names:
            assert zf.getinfo(name).file_size <= 65536, f"{name} exceeds 64 KB Manager ZIP entry limit"
        with Image.open(zf.open("55000.png")) as base:
            assert base.size == (680, 374) and base.mode == "RGBA"
        with Image.open(zf.open("55052.png")) as mark:
            assert mark.size == (144, 24) and mark.getbbox() is not None
        for idx in range(55053, 55056):
            with Image.open(zf.open(f"{idx}.png")) as floor:
                assert floor.size == (680, 374) and floor.mode == "RGBA"
                assert floor.getpixel((0, 0))[3] == 0 and floor.getpixel((679, 0))[3] == 0
        for _, first_id, make in (*LAYERS, (225, 55056, theme_atmosphere), *MEDIA_CARD_LAYERS):
            box, frames = make()
            for offset in range(len(frames)):
                with Image.open(zf.open(f"{first_id + offset}.png")) as img:
                    assert img.size == (box[2], box[3])
                    if offset == 0:
                        assert img.getbbox() is None
                    else:
                        assert img.getbbox() is not None
        for first_id, frames in toolbar_icons():
            for offset in range(len(frames)):
                with Image.open(zf.open(f"{first_id + offset}.png")) as img:
                    assert img.size == TOOLBAR_SIZE and img.getbbox() is not None
    print("car-picture panel check passed")


if __name__ == "__main__":
    main()
