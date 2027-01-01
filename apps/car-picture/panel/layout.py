# SPDX-License-Identifier: GPL-3.0-only
# photorealistic Alpine White BMW F10 M-Sport car view with themes, top-left info, left-toolbar media controls and OPTION menu
import io
from pathlib import Path
import xml.etree.ElementTree as ET

from PIL import Image

from first_start_notice import with_notice
from media import MEDIA_CARD_LAYERS, toolbar_icons
from overlays import LAYERS, compact, corner_mark, showroom_floors, theme_atmosphere
import split_screen
from sport_panel import Panel as SportPanel
from unit_settings import add_settings
import wording

HERE = Path(__file__).resolve().parent
BASE_IMAGE = HERE.parent / "art/f10-msport.png"
TITLE = "Car View"
OPTION_TEXTS = ("Display", "Dark Studio", "Winter", "Summer", "Show Media")
CAR_FULL = (64, 0)
CAR_SPLIT = (5, 0)
# strict back-to-front z-order: rear doors before front doors on both sides of the car
BEHIND_ORDER = (215, 201, 204, 203, 202)
UNDER_DOORS_ORDER = (216, 217, 213, 214)
OVER_CAR_ORDER = (206, 205, 208, 207, 209, 210, 211, 212)
LEFT, RIGHT = 3, 5
FIRST_ACTION, FIRST_TICK = 40, 230
# OPTION > Display submenu ids (well clear of main page 10..350 and unit_settings 900..917)
OPT_BTN, OPT_OPEN, OPT_BTN_TEXT, OPT_STATE, OPT_FOCUS = 850, 851, 852, 853, 865
OPT_RADIOS, OPT_SEP, OPT_MEDIA = (854, 855, 856), 857, 858
OPT_TEXT_MODELS = (860, 861, 862, 863)

# dynamic native labels: media title/artist/queue (full screen) and top-left clock/day/exterior temp (clear of left toolbar)
NATIVE_LABELS = (
    (240, (762, 174), None, 228, 46, True, LEFT),
    (241, (762, 220), None, 228, 46, False, LEFT),
    (242, (916, 110), None, 74, 42, False, RIGHT),
    (243, (76, 8), (68, 8), 360, 44, True, LEFT),
)


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {key: str(value) for key, value in attrs.items()})


def add_display_options(root, page="10"):
    app = root.find("pluginApp")
    shown = next(state for state in app.find("hmiStates") if state.get("id") == page)
    options = shown.find("optionComponents")
    if options is None:
        options = element(shown, "optionComponents")
    btn = ET.Element("button", id=str(OPT_BTN), action=str(OPT_OPEN), model=str(OPT_BTN_TEXT), text=OPTION_TEXTS[0])
    options.insert(0, btn)

    actions, models = app.find("actions"), app.find("models")
    element(actions, "hmiAction", id=OPT_OPEN, target=OPT_STATE)
    for i in range(4):
        element(actions, "raAction", id=FIRST_ACTION + 3 + i)
        element(models, "raBoolModel", id=FIRST_TICK + i)
    element(models, "textIdModel", id=OPT_BTN_TEXT, textId=3, preinst="false")
    for idx, model in enumerate(OPT_TEXT_MODELS):
        element(models, "textIdModel", id=model, textId=4 + idx, preinst="false")
    element(app.find("events"), "focusEvent", id=OPT_FOCUS, target=OPT_STATE)

    state = element(app.find("hmiStates"), "hmiState", id=OPT_STATE, parentId=page, textModel=OPT_BTN_TEXT,
                    text=OPTION_TEXTS[0])
    components = element(state, "components")
    for idx, radio in enumerate(OPT_RADIOS):
        element(components, "radiobutton", id=radio, action=FIRST_ACTION + 3 + idx, model=FIRST_TICK + idx,
                textModel=OPT_TEXT_MODELS[idx], text=OPTION_TEXTS[1 + idx])
    element(components, "separator", id=OPT_SEP)
    element(components, "radiobutton", id=OPT_MEDIA, action=FIRST_ACTION + 6, model=FIRST_TICK + 3,
            textModel=OPT_TEXT_MODELS[3], text=OPTION_TEXTS[4])


class Panel(SportPanel):
    def __init__(self):
        super().__init__(HERE.parent / "page/template.xml")

    def place_both(self, model, image, x, y):
        self.place(model, image, CAR_FULL[0] + x, CAR_FULL[1] + y)
        self.split = True
        self.place(model, image, CAR_SPLIT[0] + x, CAR_SPLIT[1] + y)
        self.split = False

    def generate(self, target):
        base = compact(Image.open(BASE_IMAGE).convert("RGBA"))
        self.add(55000, [base])
        built = {}
        for model, first_id, make in LAYERS:
            box, frames = make()
            self.add(first_id, frames)
            built[model] = (first_id, box)
        self.add(55052, [corner_mark()])
        floor_box, floor_frames = showroom_floors()
        self.add(55053, floor_frames)
        atmo_box, atmo_frames = theme_atmosphere()
        self.add(55056, atmo_frames)

        # strict back-to-front z-order: floor -> far doors (rear before front) -> car -> wheels/windows -> near doors (rear before front) -> lamps -> atmosphere
        self.place_both(224, 55053, floor_box[0], floor_box[1])
        self.place(199, 55052, 76, 344)
        for model in BEHIND_ORDER:
            first_id, box = built[model]
            self.place_both(model, first_id, box[0], box[1])
        self.place_both(200, 55000, 0, 0)
        for model in UNDER_DOORS_ORDER:
            first_id, box = built[model]
            self.place_both(model, first_id, box[0], box[1])
        for model in OVER_CAR_ORDER:
            first_id, box = built[model]
            self.place_both(model, first_id, box[0], box[1])
        self.place_both(225, 55056, atmo_box[0], atmo_box[1])

        # right-side rounded AACP media card (full screen only, hidden in split screen)
        for model, first_id, make in MEDIA_CARD_LAYERS:
            box, frames = make()
            self.add(first_id, frames)
            self.place(model, first_id, box[0], box[1])
        # left-toolbar 52x52 Prev / Pause-Play / Next icons (imageIdModels 221..223 live in template.xml)
        for first_id, frames in toolbar_icons():
            self.add(first_id, frames)
        return self.save(target)

    def widgets(self):
        super().widgets()
        models = self.tree.find(".//models")
        for model, full, split_pos, width, height, bright, align in NATIVE_LABELS:
            element(models, "raDataModel", id=model)
            props = element(element(self.items, "label", id=100 + model, model=model, text=""), "properties")
            for key, value in ((1, str(bright).lower()), (2, "false"), (3, "true"), (9, width), (10, height), (17, align)):
                element(props, "property", id=key, value=value)
            split_screen.position(props, 20, full[0] + 4, split_screen.HIDDEN if split_pos is None else split_pos[0] + 4)
            split_screen.position(props, 21, full[1] + 8, full[1] + 8 if split_pos is None else split_pos[1] + 8)

    def save(self, target):
        self.widgets()
        root = self.tree.getroot()
        add_settings(root)
        add_display_options(root)
        target.write_bytes(with_notice(root))
        for index, image in self.images.items():
            if wording.language and wording.language.same(index, image):
                continue
            stream = io.BytesIO()
            image.save(stream, "PNG", optimize=True)
            yield index, stream.getvalue()
