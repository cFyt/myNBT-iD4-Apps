# SPDX-License-Identifier: GPL-3.0-only
# generate AirPlay.xml: native BMW NBT Multimedia entry, Home screen and Settings screen
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "build"))
from first_start_notice import add_notice
import split_screen
from art import ICON_ID

TITLE = "AirPlay"
HOME, SETTINGS = 100, 110
TEXT_BASE = 30
TEXTS = [TITLE, "Settings"]

ACT_TOGGLE = 410
ACT_TRANSPORT = 420
ACT_AUDIO = 421
ACT_VIDEO = 422
ACT_FIT = 423
ACT_PIN = 424
ACT_RESTORE = 425
ACT_RESET = 426

ENABLED, SELECTABLE, VISIBLE, WIDTH, HEIGHT, X, Y, LAYER = 1, 2, 3, 9, 10, 20, 21, 39
WIDE_STATE = 24
LEFT_WIDTH = 470
ICON_MODEL = 890
ICON_POS = (520, 68)
ICON_SIZE = (200, 200)


def element(parent, tag, **attrs):
    return ET.SubElement(parent, tag, {k: str(v) for k, v in attrs.items()})


def properties(node, values):
    props = element(node, "properties")
    for key, value in values.items():
        element(props, "property", id=key, value=str(value).lower())
    return props


def target(state):
    return 500 + state


class Layout:
    def __init__(self):
        self.root = ET.Element("pluginApps")
        app = element(self.root, "pluginApp", applicationType="Multimedia", applicationWeight=205, text=TITLE)
        element(app, "entryButton", id=1, action=target(HOME), model=TEXT_BASE)
        self.actions = element(app, "actions")
        self.models = element(app, "models")
        for index in range(len(TEXTS)):
            element(self.models, "textIdModel", id=index + TEXT_BASE, textId=index + 1, preinst="false")
        for action in (ACT_TOGGLE, ACT_TRANSPORT, ACT_AUDIO, ACT_VIDEO, ACT_FIT, ACT_PIN, ACT_RESTORE, ACT_RESET):
            element(self.actions, "raAction", id=action)
        self.events = element(app, "events")
        self.states = element(app, "hmiStates")

    def state(self, state, title, parent=None):
        element(self.actions, "hmiAction", id=target(state), target=state)
        element(self.events, "focusEvent", id=9000 + state, target=state)
        node = element(self.states, "hmiState", id=state, textModel=TEXTS.index(title) + TEXT_BASE, text=title)
        if parent is not None:
            node.set("parentId", str(parent))
        properties(node, {WIDE_STATE: 3})
        return state, element(node, "components")

    def row(self, screen, slot, text="", action=None, width=None):
        state, rows = screen
        component = 1000 + state * 24 + slot
        model = TEXTS.index(text) + TEXT_BASE if text else component + 10000
        if not text:
            element(self.models, "raDataModel", id=model)
        tag = "label" if action is None else "button"
        widget = element(rows, tag, id=component, model=model, text=text)
        values = {} if action is not None else {SELECTABLE: False}
        if action is not None:
            widget.set("action", str(action))
        props = properties(widget, values)
        if width is not None:
            split_screen.position(props, WIDTH, width, 640)

    def icon(self, screen):
        element(self.models, "imageIdModel", id=ICON_MODEL, imageId=ICON_ID, preinst="false")
        widget = element(screen[1], "image", id=ICON_MODEL + 100, model=ICON_MODEL)
        props = properties(widget, {ENABLED: True, SELECTABLE: False, VISIBLE: True, LAYER: 0,
                                    WIDTH: ICON_SIZE[0], HEIGHT: ICON_SIZE[1], Y: ICON_POS[1]})
        split_screen.position(props, X, ICON_POS[0], split_screen.HIDDEN)

    def home(self):
        screen = self.state(HOME, TITLE)
        self.row(screen, 0, width=LEFT_WIDTH)  # live status
        self.row(screen, 1, width=LEFT_WIDTH)  # Wi-Fi SSID / network hint
        self.row(screen, 2, action=ACT_TOGGLE, width=LEFT_WIDTH)  # Start / Stop AirPlay
        self.row(screen, 3, text="Settings", action=target(SETTINGS), width=LEFT_WIDTH)
        self.row(screen, 4, width=LEFT_WIDTH)  # active audio/video summary
        self.icon(screen)

    def settings(self):
        screen = self.state(SETTINGS, "Settings", HOME)
        self.row(screen, 0, action=ACT_TRANSPORT)
        self.row(screen, 1, action=ACT_AUDIO)
        self.row(screen, 2, action=ACT_VIDEO)
        self.row(screen, 3, action=ACT_FIT)
        self.row(screen, 4, action=ACT_PIN)
        self.row(screen, 5, action=ACT_RESTORE)
        self.row(screen, 6, action=ACT_RESET)
        self.row(screen, 7)  # save feedback


def write(output):
    layout = Layout()
    layout.home()
    layout.settings()
    add_notice(layout.root)
    header = '<?xml version="1.0" encoding="UTF-8"?>\n<!-- SPDX-License-Identifier: GPL-3.0-only -->\n'
    header += "<!-- native AirPlay screens in BMW NBT Multimedia -->\n"
    body = ET.tostring(layout.root, encoding="unicode").replace(" />", "/>")
    output.write_bytes((header + body + "\n").encode("utf-8"))


if __name__ == "__main__":
    write(Path(sys.argv[1]))
