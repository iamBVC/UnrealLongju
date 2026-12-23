"""
Writes the layout of the original windows for the Unreal widget Blueprints.

    python Scripts/LegacyUI/unreal.py --dump <client> --out Saved/LegacyUI/layout.json
    UnrealEditor-Cmd UnrealLongju.uproject -run=MT2ApplyUILayout -Layout=<...>/layout.json

Every entry names the Blueprint, its canvas panels and which original element each native widget stands for. All other
elements of the original window become plain pictures and texts called Legacy_*.
"""

import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import demo
import host as legacy
from export import Exporter, named

UI = "d:/ymir work/ui/"
# Text made by the programs, and text of the window scripts (ui.py) without a colour of its own.
WHITE = [0.78, 0.78, 0.78, 1.0]
SCRIPT = [0.8549, 0.8549, 0.8549, 1.0]


class Layouts:
    def __init__(self, client):
        self.client = client
        self.export = Exporter(client)
        self.widgets = []

    def show(self, *windows):
        self.client.engine.render([window.hWnd for window in windows])
        return windows[0].hWnd

    def widget(self, name, *canvases, edits=(), defaults=None):
        entry = {"asset": "/Game/UI/%s.%s" % (name, name), "canvases": list(canvases), "edits": list(edits)}
        if defaults:
            entry["defaults"] = defaults
        self.widgets.append(entry)

    @staticmethod
    def canvas(name, items, replace=True):
        result = {"canvas": name, "items": items}
        if replace:
            result["replace"] = 1
        return result

    # Single items
    @staticmethod
    def at(name, x, y, width, height, **more):
        return dict({"name": name, "box": [x, y, width, height]}, **more)

    def picture(self, name, file, x, y, width=None, height=None, tile=(0, 0), **more):
        image = self.client.engine.images.get(file)
        item = {"name": name, "type": "image", "box": [x, y, width or image.width, height or image.height], "visibility": 3}
        item.update(self.export.image(image, tile))
        item.update(more)
        return item

    def button(self, name, files, x, y, label=None, **more):
        image = self.client.engine.images.get(files[0])
        item = {"name": name, "type": "button", "box": [x, y, image.width, image.height], "states": self.export.states(*files)}
        if label is not None:
            item["label"] = {"text": label, "top": image.height // 2 - 5, "px": 10, "color": WHITE}
        item.update(more)
        return item

    @staticmethod
    def public(size):
        return ["%spublic/%s_button_%02d.sub" % (UI, size, index) for index in (1, 2, 3)]

    @staticmethod
    def amount(name):
        """The digits of a slot: 4 pixels from its right side, 10 above the lower one."""
        return {"name": name, "type": "/Script/Metin2.MT2NumberText", "padding": [0, 0, 4, 3], "visibility": 3}

    @staticmethod
    def text(name, x, top, align=0.0, text=None, color=WHITE, px=10, **more):
        item = {"name": name, "type": "text", "box": [x, top, 10, 10], "align": [align, 0], "auto": 1, "visibility": 3, "px": px,
                "color": color, "justify": int(align * 2)}
        if text is not None:
            item["text"] = text
        item.update(more)
        return item


    # Pieces the original builds in ui.py
    def files(self, *names, folder="public/", ending=".sub"):
        return [UI + folder + name + ending for name in names]

    def states(self, pattern, folder="public/", count=3):
        return self.files(*[pattern % index for index in range(1, count + 1)], folder=folder)

    def thin(self, x, y, width, height, name="BoardWidget", **more):
        return self.at(name, x, y, width, height, type="/Script/Metin2.MT2ThinBoard", **more)

    def board(self, width, height, **more):
        return self.at("BoardWidget", 0, 0, width, height, type="/Game/UI/MT2Board.MT2Board_C", **more)

    def title(self, x, y, width, name="TitleBarWidget"):
        return self.at(name, x, y, width, 23, type="/Game/UI/MT2TitleBar.MT2TitleBar_C")

    def fill(self, name, x, y, width, height, color, **more):
        return dict({"name": name, "type": "image", "box": [x, y, width, height], "fill": color, "visibility": 3}, **more)

    def outline(self, name, x, y, width, height, color=(1, 1, 1, 1)):
        """grp.RenderRoundBox: four lines without the corners."""
        return [self.fill("Legacy_%s_%d" % (name, index), *box, list(color)) for index, box in enumerate((
            (x + 1, y, width - 1, 1), (x + 1, y + height, width - 1, 1), (x, y + 1, 1, height - 1), (x + width, y + 1, 1, height - 1)))]

    def gauge(self, name, x, y, width, color="red"):
        """ui.Gauge: its frame and the bar called name."""
        pattern = lambda part: UI + "pattern/gauge_%s.tga" % part
        bar = self.at(name, x + 12, y, width - 24, 7)
        bar.update(self.export.image(pattern(color), (1, 0)))
        return [self.picture("Legacy_%sLeft" % name, pattern("slot_left"), x, y),
                self.picture("Legacy_%sCenter" % name, pattern("slot_center"), x + 16, y, width - 32, tile=(1, 0)),
                self.picture("Legacy_%sRight" % name, pattern("slot_right"), x + width - 16, y), bar]

    def scroll(self, name, target, x, y, height, kind="scrollbar_thin", **more):
        part = lambda which: self.export.image(UI + "public/%s_%s_button_01.sub" % (kind, which))
        width = self.client.engine.images.get(UI + "public/%s_up_button_01.sub" % kind).width
        return self.at(name, x, y, width, height, type="/Script/Metin2.MT2ScrollBar", target=target, up=part("up"), down=part("down"),
                       grip=part("middle"), **more)

    def sunk(self, name, x, y, width, height):
        """ui.Bar3D"""
        return [self.fill("Legacy_%s_%d" % (name, index), *box, [shade] * 3 + [1]) for index, (box, shade) in enumerate((
            ((x, y, width, height), 0), ((x, y, width, 1), 0.2), ((x, y, 1, height), 0.2),
            ((x, y + height, width + 1, 1), 0.7), ((x + width, y, 1, height + 1), 0.7)))]

    def caption(self, name, x, y, width, text, close, title=None, **more):
        """A title bar whose text and close button (names title and close) belong to the window itself."""
        part = lambda which: UI + "pattern/titlebar_%s.tga" % which
        return [self.picture("Legacy_%sLeft" % name, part("left"), x, y), self.picture("Legacy_%sCenter" % name, part("center"), x + 32, y, width - 64, tile=(1, 0)),
                self.picture("Legacy_%sRight" % name, part("right"), x + width - 32, y),
                self.text(title or "%sTitle" % name, x + width // 2, y + 5, 0.5, text, color=SCRIPT),
                self.button(close, self.states("close_button_%02d"), x + width - 18, y + 3, clear_label=1, **more)]

    @staticmethod
    def edit(name, x, top, width, height=14, justify=0, color=WHITE, **more):
        """An editable line. Its text starts one pixel below the box."""
        return dict({"name": name, "box": [x, top - 1, width, height], "px": 10, "color": color, "justify": justify}, **more)


def frames(ui):
    """Board and title bar: the pieces the original repeats instead of stretching."""
    whole = {"anchors": [0, 0, 1, 1]}
    ui.widget("MT2Board", ui.canvas("", [ui.at("BoardBase", 32, 32, 32, 32, **whole)], False))
    center = {"anchors": [0, 0, 1, 0]}
    ui.widget("MT2TitleBar", ui.canvas("", [
        ui.at("TitleLeft", 0, 0, 32, 32), ui.at("TitleCenter", 32, 0, 32, 32, **center),
        ui.at("TitleRight", 0, 0, 32, 32, anchors=[1, 0, 1, 0], align=[1, 0]),
        ui.text("TitleText", 0, 5, 0.5, color=SCRIPT, anchors=[0.5, 0, 0.5, 0]),
        ui.button("CloseButton", [UI + "public/close_button_%02d.sub" % index for index in (1, 2, 3)], -3, 3,
                  anchors=[1, 0, 1, 0], align=[1, 0])]))


def character(ui):
    window = ui.client.load("uiCharacter").CharacterWindow()
    window.Show()
    window.RefreshStatus(); window.RefreshCharacter(); window.RefreshAlignment(); window.RefreshSkill(); window.RefreshQuest()
    window.SetState("STATUS")
    top = ui.show(window)
    origin = top.left, top.top
    page = named(top, "Character_Page")
    values = {"Guild_Name": "GuildNameText", "Character_Name": "CharacterNameText", "Level_Value": "LevelValueText",
              "Exp_Value": "ExperienceValueText", "RestExp_Value": "RequiredExperienceValueText", "Face_Image": "FaceImage",
              "Status_Plus_Value": "StatPointsValueText", "HTH_Value": "ConstitutionValueText", "INT_Value": "IntelligenceValueText",
              "STR_Value": "StrengthValueText", "DEX_Value": "DexterityValueText", "HTH_Plus": "ConstitutionPlusButton",
              "INT_Plus": "IntelligencePlusButton", "STR_Plus": "StrengthPlusButton", "DEX_Plus": "DexterityPlusButton",
              "HP_Value": "HealthValueText", "SP_Value": "ManaValueText", "ATT_Value": "AttackValueText", "DEF_Value": "DefenseValueText",
              "MSPD_Value": "MovementSpeedValueText", "ASPD_Value": "AttackSpeedValueText", "CSPD_Value": "CastingSpeedValueText",
              "MATT_Value": "MagicAttackValueText", "MDEF_Value": "MagicDefenseValueText", "ER_Value": "EvasionValueText"}
    # The tabs are one picture with invisible buttons over it.
    tabs = []
    for index, name in enumerate(("StatsTabButton", "SkillsTabButton", "EmotionsTabButton", "QuestsTabButton"), 1):
        tab = named(top, "Tab_Button_%02d" % index)
        tabs.append(ui.at(name, tab.left - origin[0], tab.top - origin[1], tab.width, tab.height, states=[], clear_label=1))
    background = named(top, "Tab_01")
    ui.widget("MT2CharacterWindow",
              ui.canvas("", [ui.at("BoardWidget", 0, 0, 253, 361), ui.at("StatsPage", 0, 0, 253, 328), ui.at("SkillsPage", 0, 0, 253, 328),
                             ui.at("EmotionsPage", 0, 0, 253, 328), ui.at("QuestsPage", 0, 0, 253, 328), ui.at("TitleBarWidget", 61, 7, 185, 23),
                             dict(ui.export.item(background, origin), name="TabBackground")] + tabs),
              ui.canvas("StatsPage", ui.export.items([page], origin, values)),
              ui.canvas("SkillsPage", [ui.text("SkillPointsValueText", 0, 0, visibility=1)]),
              ui.canvas("QuestsPage", []))


def inventory(ui):
    ui.widget("MT2InventorySlot", edits=[ui.amount("CountText")])
    ui.widget("MT2InventoryGrid", ui.canvas("", [ui.at("Slot%02d" % index, index % 5 * 32, index // 5 * 32, 32, 32) for index in range(45)]))
    # inventorywindow.py with the picture and the two ring slots it has commented out: the port uses them.
    places = {"ArmorSlot": (39, 37, 64), "HeadSlot": (39, 2, 32), "BootsSlot": (39, 145, 32), "WristSlot": (75, 67, 32),
              "WeaponSlot": (3, 3, 96), "EarringSlot": (114, 67, 32), "NecklaceSlot": (114, 35, 32), "BraceletSlot": (2, 145, 32),
              "ShoesSlot": (75, 145, 32), "ArrowSlot": (114, 2, 32), "ShieldSlot": (75, 35, 32), "BeltSlot": (39, 106, 32),
              "ExtraSlot": (2, 106, 32), "GloveSlot": (75, 106, 32)}
    small = [UI + "game/windows/tab_button_small_%02d.sub" % index for index in (1, 2, 3)]
    ui.widget("MT2EquipmentPanel", ui.canvas("", [ui.picture("EquipmentBackground", UI + "equipment_bg_with_ring.tga", 0, 0)]
              + [ui.at(name, x + 3, y + 3, 32, height) for name, (x, y, height) in places.items()]
              + [ui.button("DragonSoulButton", [UI + "dragonsoul/dss_inventory_button_%02d.tga" % index for index in (1, 2, 3)], 114, 107, clear_label=1),
                 ui.button("MallButton", [UI + "game/taskbar/mall_button_%02d.tga" % index for index in (1, 2, 3)], 118, 148, clear_label=1),
                 ui.button("CostumeButton", [UI + "game/costume_button_%02d.tga" % index for index in (1, 2, 3)], 78, 5, clear_label=1),
                 ui.button("EquipmentPageOneButton", small, 86, 161, "I"), ui.button("EquipmentPageTwoButton", small, 118, 161, "II")]))
    slot = [UI + "public/parameter_slot_05.sub"] * 3
    money = ui.button("YangButton", slot, 18, 0)
    money["label"] = {"text": "0", "top": 4, "side": 3, "px": 10, "color": WHITE}
    ui.widget("MT2CurrencyPanel", ui.canvas("", [ui.picture("YangIcon", UI + "game/windows/money_icon.sub", 0, 2), money], False))
    half = [UI + "game/windows/tab_button_large_half_%02d.sub" % index for index in (1, 2, 3)]
    ui.widget("MT2Inventory", ui.canvas("", [
        ui.at("BoardWidget", 0, 0, 176, 565), ui.at("TitleBarWidget", 8, 7, 161, 23), ui.at("EquipmentPanelWidget", 10, 33, 155, 187)]
        + [ui.button("InventoryPage%sButton" % name, half, 10 + 39 * index, 224, label)
           for index, (name, label) in enumerate((("One", "I"), ("Two", "II"), ("Three", "III"), ("Four", "IV")))]
        + [ui.at("InventoryGridWidget", 8, 246, 160, 288), ui.at("CurrencyPanelWidget", 13, 537, 148, 18)]))


def taskbar(ui):
    number = {"type": "/Script/Metin2.MT2NumberText", "visibility": 3}
    ui.widget("MT2QuickSlot", edits=[{"name": "SlotBackground", "place": [0, 0]}, ui.amount("CountText"), dict(number, name="HotkeyText", padding=[3, 3, 0, 0], place=[1, 1])])
    bar = "game/taskbar/"
    ui.widget("MT2QuickSlotBar", ui.canvas("", [
        ui.button("ChatButton", ui.states("chat_button_%02d", bar), 128, 1),
        ui.picture("PageBackground", UI + bar + "quickslot_button_board.sub", 273, 15),
        ui.button("PreviousPageButton", ui.states("quickslot_upbutton_%02d", bar), 273, 9),
        ui.button("NextPageButton", ui.states("quickslot_downbutton_%02d", bar), 273, 24),
        dict(number, name="PageText", box=[275, 15, 5, 7])], False))
    right, middle = {"anchors": [1, 0, 1, 0]}, {"anchors": [0.5, 0, 0.5, 0]}
    ui.widget("MT2TaskBar", ui.canvas("", [
        ui.picture("TaskbarBase", UI + "pattern/taskbar_base.tga", 263, 0, tile=(1, 0), anchors=[0, 0, 1, 0], visibility=0, box=[263, 0, 0, 37]),
        ui.at("ResourceGaugeWidget", 0, -10, 158, 47), ui.at("ExperienceGaugeWidget", 158, 0, 105, 37),
        ui.at("QuickSlotBarWidget", -86, 0, 283, 37, **middle), ui.at("LeftMouseButton", -128, 3, 32, 32, **middle),
        ui.at("RightMouseButton", 205, 3, 32, 32, **middle), ui.at("CharacterButton", -144, 3, 32, 32, **right),
        ui.at("InventoryButton", -110, 3, 32, 32, **right), ui.at("MessengerButton", -76, 3, 32, 32, **right),
        ui.at("SystemButton", -42, 3, 32, 32, **right)], False))


def target(ui):
    """uitarget.py places its pieces for each target, and so does the native widget."""
    ui.widget("MT2TargetInfo",
              ui.canvas("", [ui.thin(0, 0, 298, 40), ui.text("TargetNameText", 23, 14),
                             ui.at("GaugePanel", 123, 17, 130, 7, type="canvas", visibility=4), ui.at("HealthBar", 135, 17, 106, 7),
                             ui.button("CloseButton", ui.states("close_button_%02d"), 268, 13)]),
              ui.canvas("GaugePanel", ui.gauge("HealthBar", 0, 0, 130)))


def minimap(ui):
    folder = "minimap/"
    files = lambda name: ui.files(*[name + state for state in ("_default", "_over", "_down")], folder=folder)
    ui.widget("MT2Minimap",
              ui.canvas("", [ui.at("OpenWindow", 0, 0, 136, 137), ui.at("CloseWindow", 0, 0, 132, 48),
                             ui.text("LocationText", 68, 141, 0.5, color=SCRIPT, outline=1)]),
              ui.canvas("OpenWindow", [
                  ui.at("MapRetainer", 4, 5, 128, 128), ui.picture("MinimapFrame", UI + folder + "minimap.sub", 0, 0),
                  ui.at("PlayerArrow", 58, 59, 20, 20), ui.button("ScaleUpButton", files("minimap_scaleup"), 101, 116, tooltip="Zoom in"),
                  ui.button("ScaleDownButton", files("minimap_scaledown"), 115, 103, tooltip="Zoom out"),
                  ui.button("HideButton", files("minimap_close"), 111, 6, tooltip="Hide map"),
                  ui.button("FullMapButton", files("atlas_open"), 12, 12, tooltip="Show map")]),
              ui.canvas("CloseWindow", [ui.button("ShowButton", ui.files(*["minimap_open_default"] * 3, folder=folder), 100, 4)]))


def party(ui):
    windows = "game/windows/"
    ui.widget("MT2PartyMember", ui.canvas("PartyMemberContent", [
        ui.picture("FaceImage", UI + windows + "party_state_normal_01.sub", 0, 0, visibility=0),
        ui.fill("Legacy_NameSlot", 22, 0, 84, 17, [0, 0, 0, 0.6]), ui.text("NameText", 25, 3)]
        + ui.gauge("HealthBar", 22, 17, 84) + [ui.button("KickButton", ui.states("party_expel_%02d", windows), 110, 0, clear_label=1,
                                                         tooltip="Exclude")]),
        edits=[{"name": "PartyMemberRoot", "size": [132, 38]}])
    ui.widget("MT2PartyPanel",
              ui.canvas("", [ui.at("CanvasPanel_0", 0, 0, 140, 420)]),
              ui.canvas("CanvasPanel_0", [
                  ui.at("MemberList", 0, 0, 132, 320), ui.button("PartyMenuButton", ui.states("party_menu_open_%02d", windows), -2, 76),
                  ui.at("PartyMenu", 0, 98, 106, 62, type="canvas", visibility=1)]),
              ui.canvas("PartyMenu", [ui.thin(0, 0, 106, 62, "PartyMenuBoard"),
                                      ui.button("DisbandButton", ui.states("party_disband_%02d", windows), 37, 15, clear_label=1, tooltip="Disband the group"),
                                      ui.button("LeavePartyButton", ui.states("party_exit_%02d", windows), 37, 15, clear_label=1, tooltip="Leave the group")]))


def messenger(ui):
    button = lambda name, file, x, tip: ui.button(name, ui.states("messenger_%s_%%02d" % file, "game/windows/", 4), x, 280, tooltip=tip)
    whole = {"anchors": [0, 0, 1, 1]}
    ui.widget("MT2Messenger",
              ui.canvas("MessengerRoot", [ui.at("CanvasPanel_71", 0, 0, 0, 0, **whole)]),
              ui.canvas("CanvasPanel_71", [
                  ui.board(170, 310), ui.title(8, 7, 155), ui.at("FriendsBox", 20, 40, 130, 236, no_bar=1),
                  ui.scroll("FriendsScrollBar", "FriendsBox", 143, 40, 236, "scrollbar_thin", hide=1),
                  button("AddFriendButton", "add_friend", 15, "Add friend"), button("WhisperButton", "whisper", 55, "Whisper"),
                  button("RemoveButton", "delete", 95, "Delete friend"), button("GuildButton", "guild", 135, "Open guild window"),
                  ui.at("MobileButton", 0, 280, 21, 18, visibility=1)]),
              defaults={"WindowSize": "(X=170,Y=310)", "LampSize": "(X=15,Y=16)"})


def whisper(ui):
    ui.widget("MT2Whisper",
              ui.canvas("WhisperRoot", [ui.at("CanvasPanel_51", 0, 0, 0, 0, anchors=[0, 0, 1, 1])]),
              ui.canvas("CanvasPanel_51", [
                  ui.thin(0, 0, 300, 200), ui.picture("Legacy_NameSlot", UI + "public/parameter_slot_05.sub", 10, 10),
                  ui.text("TitleNameText", 13, 14, color=SCRIPT), ui.at("GameMasterMark", 206, 6, 48, 24, visibility=1),
                  ui.at("ChatLogBox", 20, 30, 250, 105, no_bar=1), ui.scroll("ChatLogScrollBar", "ChatLogBox", 275, 35, 100),
                  ui.fill("EditBar", 10, 140, 282, 50, [0, 0, 0, 0.4667], type="image"), ui.edit("ChatLine", 15, 146, 210, 40),
                  ui.button("SendButton", ui.states("xlarge_thin_button_%02d"), 230, 150, "Send"),
                  ui.button("MinimizeButton", ui.states("minimize_button_%02d"), 258, 12, clear_label=1, tooltip="Minimize"),
                  ui.button("CloseButton", ui.states("close_button_%02d"), 276, 12, clear_label=1, tooltip="Close")]),
              defaults={"WindowSize": "(X=300,Y=200)"})


def exchange(ui):
    windows = UI + "game/windows/"
    slots = lambda name, left: [ui.at("%sSlot%02d" % (name, index), left + index % 4 * 32, 33 + index // 4 * 32, 32, 32) for index in range(12)]
    money = UI + "public/parameter_slot_02.sub"
    ui.widget("MT2Trade", ui.canvas("", [
        ui.board(282, 167), ui.title(8, 8, 266), ui.picture("Legacy_MiddleBar", windows + "middlebar.sub", 139, 31)]
        + slots("Partner", 10) + slots("Own", 144) + [
            ui.picture("PartnerYangFrame", money, 10, 135), ui.text("PartnerYangText", 69, 138, 1.0, color=SCRIPT),
            ui.picture("PartnerAcceptLight", windows + "accept_button_off.sub", 72, 134),
            ui.picture("OwnYangInputFrame", money, 144, 135), ui.edit("OwnYangInput", 147, 138, 56, justify=2, color=SCRIPT),
            ui.picture("OwnAcceptLight", windows + "accept_button_off.sub", 206, 134),
            ui.button("AcceptButton", ui.public("small"), 229, 134, "Accept")]))


def chat(ui):
    bar = lambda name, part, x, width: ui.picture(name, UI + "pattern/chat_bar_%s.tga" % part, x, 0, width, tile=(int(part == "middle"), 0))
    button = lambda name, file, x, tip: ui.button(name, ui.states(file + "_button_%02d", "game/taskbar/"), x, 2, tooltip=tip)
    ui.widget("MT2Chat",
              ui.canvas("", [ui.at("HistoryPanel", 0, 0, 600, 325), ui.at("InputControls", 0, 300, 600, 25)]),
              ui.canvas("HistoryPanel", [
                  ui.at("ChatBackdrop", 0, 10, 600, 315, type="/Script/Metin2.MT2ChatBackdrop", visibility=3),
                  ui.at("ChatBar", 0, 0, 600, 32, type="canvas", visibility=3), ui.at("HistoryBox", 10, 20, 580, 280),
                  ui.at("RewardHistoryBox", 10, 0, 320, 0, anchors=[1, 0, 1, 1])]),
              ui.canvas("ChatBar", [bar("ChatBarLeft", "left", 0, 18), bar("ChatBarMiddle", "middle", 18, 564), bar("ChatBarRight", "right", 582, 18)]),
              ui.canvas("InputControls", [
                  ui.at("ModeButton", 7, 2, 40, 17, states=[], label={"text": "Normal", "top": 3, "px": 10, "color": [1, 1, 1, 1]})]
                  + ui.outline("Mode", 7, 2, 40, 17) + ui.outline("Line", 53, 2, 464, 17) + [
                  ui.edit("InputBox", 57, 5, 457), button("SendButton", "send_chat", 525, "Send"),
                  button("WhisperButton", "send_whisper", 550, "Send a whisper"), button("HistoryButton", "open_chat_log", 575, "Chat log")]))


WHOLE = {"anchors": [0, 0, 1, 1]}
MIDDLE = {"anchors": [0.5, 0.5, 0.5, 0.5]}


def restart(ui):
    here = ui.button("RespawnHereButton", ui.public("xlarge"), 60, 67, "Restart here")
    town = ui.button("RespawnTownButton", ui.public("xlarge"), 60, 97, "Restart in the City")
    ui.widget("MT2Respawn", ui.canvas("RespawnRoot", [ui.thin(50, 50, 200, 88), here, town]))


def questions(ui):
    """questiondialog.py for everything the port asks, and inputdialog.py for the name of a friend."""
    def parts(yes, no, x=0, y=0, **more):
        return [ui.text("MessageText", x + 170, y + 33, 0.5, "Do you want to drop this item?", color=SCRIPT, wrap=310, **more),
                ui.button(yes, ui.public("middle"), x + 100, y + 63, "Yes", **more), ui.button(no, ui.public("middle"), x + 180, y + 63, "No", **more)]
    blocker = ui.at("InputBlocker", 0, 0, 0, 0, fill=[0, 0, 0, 0], **WHOLE)
    ui.widget("MT2ItemDropDialog", ui.canvas("DropDialogRoot", [blocker, ui.board(340, 105, **MIDDLE)] + parts("ConfirmButton", "CancelButton", -170, -53, **MIDDLE)))
    # The program centres longer messages between the upper side and the buttons.
    ui.widgets[-1]["canvases"][0]["items"][2].update(box=[0, -14, 10, 10], align=[0.5, 0.5])
    ui.widgets[-1]["canvases"][0]["items"][1].update(box=[-170, -53, 340, 105])
    ui.widget("MT2PartyInviteDialog", ui.canvas("PartyInviteRoot", [blocker, ui.board(340, 105)] + parts("AcceptButton", "DeclineButton")))
    ui.widget("MT2FriendRequestDialog", ui.canvas("FriendRequestRoot", [ui.board(340, 105)] + parts("AcceptButton", "DenyButton")))
    ui.widget("MT2GuildInviteDialog", ui.canvas("GuildInviteRoot", [ui.board(340, 105)] + parts("AcceptButton", "DeclineButton")))
    ui.widget("MT2FriendAddDialog", ui.canvas("FriendAddRoot", [ui.board(170, 90)] + ui.caption("Input", 8, 7, 155, "Add Friend", "CloseButton", "TitleText")
              + ui.sunk("Slot", 40, 34, 90, 18) + [ui.edit("NameBox", 43, 38, 86), ui.button("ConfirmButton", ui.public("middle"), 19, 58, "OK"),
                                                    ui.button("CancelButton", ui.public("middle"), 90, 58, "Cancel")]))


def system(ui):
    """systemdialog.py for the menu; the pages of the port follow systemoptiondialog.py."""
    wide = lambda name, y, text, x=10: ui.button(name, ui.public("xlarge"), x, y, text)
    row = lambda name, y, text: ui.text(name, 30, y + 3, 0, text, color=SCRIPT)
    page = lambda name, height: ui.at(name, -153, -(height // 2), 305, height, **MIDDLE)
    board = lambda name, height: ui.at(name + "Frame", 0, 0, 305, height, type="/Game/UI/MT2Board.MT2Board_C")
    combo = lambda name, y, x=120, width=165: ui.at(name, x, y, width, 18, combo=1)
    check = lambda name, y: ui.at(name, 120, y, 24, 18, check=ui.export.image(UI + "public/check_image.sub"))
    slider = lambda name, y: [ui.picture("Legacy_%sBar" % name, UI + "game/windows/sliderbar.sub", 110, y + 3),
                              ui.at(name, 110, y + 3, 175, 12, thumb=ui.export.image(UI + "game/windows/sliderbar_cursor.sub"))]
    audio, controls, settings = 220, 340, 325
    volumes = []
    for index, (name, text) in enumerate((("General", "General"), ("Music", "Music"), ("Voice", "Voice Chat"))):
        y = 45 + index * 23
        volumes += [row("%sVolumeLabel" % name, y, text), ui.text("%sVolumeValueText" % name, 107, y + 3, 1.0, color=SCRIPT)] + slider("%sVolumeSlider" % name, y)
    choices = []
    for index, (name, text) in enumerate((("ShadowQualityCombo", "Shadows"), ("TextureQualityCombo", "Textures"), ("EffectsQualityCombo", "Effects"),
                                          ("AntiAliasingQualityCombo", "Anti-Aliasing"), ("FoliageQualityCombo", "Foliage"), ("MotionBlurCombo", "Motion Blur"),
                                          ("FrameRateLimitCombo", "Frame rate"), ("LanguageCombo", "Language"))):
        choices += [row("%sLabel" % name, 42 + index * 22, text), combo(name, 42 + index * 22)]
    ui.widget("MT2SystemMenu",
              ui.canvas("", [ui.at("MainPanel", -100, -110, 200, 220, **MIDDLE), page("AudioPanel", audio), page("ControlsPanel", controls), page("SettingsPanel", settings)], False),
              ui.canvas("MainPanel", [ui.thin(0, 0, 200, 220, "MainPanelFrame"), wide("AudioButton", 17, "Audio"), wide("ControlsButton", 47, "Controls"),
                                      wide("SettingsButton", 77, "Settings"), wide("DisconnectButton", 107, "Log Out"), wide("ExitButton", 137, "Exit Game"),
                                      wide("CancelButton", 177, "Cancel")]),
              ui.canvas("AudioPanel", [board("AudioPanel", audio)] + ui.caption("Audio", 8, 8, 284, "Audio", "AudioBackButton", tooltip="Back") + volumes + [
                  row("InputDeviceLabel", 116, "Microphone"), combo("InputDeviceCombo", 116), row("OutputDeviceLabel", 140, "Loudspeaker"),
                  combo("OutputDeviceCombo", 140), row("VoiceToggleModeLabel", 164, "Toggle voice"), check("VoiceToggleModeCheckBox", 164)]),
              ui.canvas("ControlsPanel", [board("ControlsPanel", controls)] + ui.caption("Controls", 8, 8, 284, "Controls", "ControlsBackButton", tooltip="Back") + [
                  ui.at("ControlsList", 25, 42, 245, 245, no_bar=1), ui.scroll("ControlsScrollBar", "ControlsList", 277, 42, 245), wide("ResetAllKeysButton", 298, "Reset All", 62)]),
              ui.canvas("SettingsPanel", [board("SettingsPanel", settings)] + ui.caption("Settings", 8, 8, 284, "Settings", "SettingsBackButton", tooltip="Back") + choices + [
                  row("VSyncLabel", 218, "VSync"), check("VSyncCheckBox", 218), dict(wide("AggressiveModeButton", 244, "PvP Mode: Neutral", 62)),
                  row("WindowModeLabel", 281, "Window"), ui.button("WindowedButton", ui.public("large"), 110, 281, "Windowed"),
                  ui.button("FullscreenButton", ui.public("large"), 200, 281, "Fullscreen")]))
    # The program writes the caption of this one.
    for item in ui.widgets[-1]["canvases"][-1]["items"]:
        if item["name"] == "AggressiveModeButton":
            item["label"]["name"] = "AggressiveModeText"


def guild(ui):
    window = ui.client.load("uiGuild").GuildWindow()
    window.Show()
    page_origin, pages = (8, 30), {}
    values = {"GUILD_INFO": {"GuildNameValue": "GuildNameText", "GuildMasterNameValue": "GuildMasterText", "GuildLevelValue": "GuildLevelText",
                             "CurrentExperienceValue": "GuildExperienceText", "GuildMemberCountValue": "MemberCountText", "GuildMemberLevelAverageValue": "AverageLevelText",
                             "GuildMoneyValue": "GuildYangText", "UploadGuildMarkButton": "UploadMarkButton", "OfferButton": "OfferButton", "DeclareWarButton": "DeclareWarButton"},
              "BOARD": {"RefreshButton": "RefreshNoticesButton", "PostCommentButton": "PostNoticeButton"}, "MEMBER": {}, "GRADE": {},
              "SKILL": {"Heal_GSP_Button": "HealPowerButton"}, "BASE_INFO": {"BaseNameValue": "GuildBaseNameText"}}
    skip = {"BOARD": ("CommentValue",), "SKILL": ("Dragon_God_Power_Gauge",)}
    for name in values:
        window.SelectPage(name)
        top = ui.show(window)
        # The page is the child of the window behind its board.
        page = [child for child in top.children if child.shown and (child.width, child.height) == (360, 298)][0]
        pages[name] = ui.export.items([page], page_origin, values[name], skip.get(name, ()))
    for item in pages["GUILD_INFO"]:
        if item.get("text") == "800000":
            item["text"] = "-"  # the port has no levels of guilds yet
    row = lambda item, top: item["box"][1] >= top
    text = lambda item: item["type"] == "text"
    info = pages["GUILD_INFO"] + [ui.at("GuildMarkImage", 194, 35, 48, 36), ui.button("LeaveGuildButton", ui.public("large"), 78, 264, "Leave Guild"),
                                  ui.button("DisbandGuildButton", ui.public("large"), 78, 264, "Disband")]
    board = [item for item in pages["BOARD"] if not (text(item) and row(item, 20))] + [ui.edit("NoticeInput", 17, 275, 312)]
    # The rows of the members are made by the program.
    member = [item for item in pages["MEMBER"] if not row(item, 20)] + [
        ui.at("MemberScroll", 10, 28, 328, 260, no_bar=1), ui.scroll("MemberScrollBar", "MemberScroll", 341, 20, 270, "scrollbar", hide=1)]
    grade = [item for item in pages["GRADE"] if not (row(item, 20) and (text(item) and item["box"][0] > 60 or item["box"][2] == 24))]
    for rank in range(1, 16):
        y = 22 + (rank - 1) * 18
        grade += [ui.text("RankName%d" % rank, 88, y + 4, 0.5)]
        grade += [ui.picture("Rank%dCheck%d" % (rank, index), UI + "public/check_image.sub", 138 + index * 57, y + 1, visibility=1) for index in range(4)]
    land = [item for item in pages["BASE_INFO"] if not (text(item) and row(item, 122))]
    for item in land:
        if item.get("text") == "999":
            item["text"] = "0"
    skills = pages["SKILL"]
    for item in skills:
        item["text"] = {"2": "0", "600 / 1000": "0 / 0"}.get(item.get("text"), item.get("text", ""))
    skills += [ui.picture("Legacy_SkillSlot%d" % (first + index), UI + "public/slot_base.sub", 36 + index % 9 * 32, y + index // 9 * 32)
               for y, first, last in ((46, 0, 9), (113, 9, 18), (184, 18, 36)) for index in range(last - first)]
    tabs = [ui.at(name, x, 333, width, 27, states=[], clear_label=1) for name, x, width in (
        ("InfoTabButton", 6, 53), ("BoardTabButton", 61, 67), ("MemberTabButton", 130, 60), ("BaseInfoTabButton", 192, 60), ("SkillTabButton", 254, 60), ("RankTabButton", 316, 55))]
    page = lambda name: ui.at(name, 0, 0, 360, 298)
    ui.widget("MT2Guild",
              ui.canvas("GuildRoot", [ui.board(376, 356), ui.title(8, 7, 361), ui.at("NoGuildPanel", 8, 30, 360, 298), ui.at("GuildPanel", 8, 30, 360, 298),
                                      ui.at("GuildTabImage", 0, 328, 376, 37)] + tabs),
              ui.canvas("NoGuildPanel", [
                  ui.text("NoGuildTitle", 180, 90, 0.5, "Create Guild", color=SCRIPT), ui.text("NoGuildHint", 180, 112, 0.5, "Enter a guild name", color=SCRIPT)]
                  + ui.sunk("NameSlot", 135, 132, 90, 18) + [ui.edit("GuildNameInput", 138, 136, 86), ui.button("CreateGuildButton", ui.public("middle"), 150, 160, "OK"),
                  ui.text("CreateCostText", 180, 188, 0.5, "Costs: 200.000 Yang", color=SCRIPT)]),
              ui.canvas("GuildPanel", [page(name) for name in ("InfoPage", "BoardPage", "MemberPage", "RankPage", "SkillPage", "BaseInfoPage")]),
              ui.canvas("InfoPage", info), ui.canvas("BoardPage", board), ui.canvas("MemberPage", member), ui.canvas("RankPage", grade),
              ui.canvas("SkillPage", skills), ui.canvas("BaseInfoPage", land))


def map_window(ui):
    """uiMiniMap.AtlasWindow: a board 15 pixels wider and 38 higher than the map."""
    ui.widget("MT2FullMap", ui.canvas("FullMapRoot", [ui.board(395, 493)] + ui.caption("Map", 8, 7, 380, None, "CloseButton", "MapNameText")
                                      + [ui.at("MapClip", 7, 30, 380, 455)]))


def hud(ui):
    """The places of the windows: interfaceModule.py and the scripts of the windows."""
    corner = lambda x, y: {"anchors": [x, y, x, y], "align": [x, y]}
    ui.widget("MT2GameHUD", ui.canvas("", [
        ui.at("TaskbarWidget", 0, 0, 0, 37, anchors=[0, 1, 1, 1], align=[0, 1]), ui.at("InventoryWidget", 0, -37, 176, 565, **corner(1, 1)),
        ui.at("CharacterWindowWidget", 24, -199, 253, 361, anchors=[0, 0.5, 0, 0.5]), ui.at("TargetInfoWidget", 0, 10, 10, 10, auto=1, **corner(0.5, 0)),
        ui.at("MinimapWidget", 0, 0, 136, 165, **corner(1, 0)), ui.at("FullMapWidget", -146, 0, 395, 493, **corner(1, 0)),
        ui.at("MessengerWidget", -30, -140, 170, 310, **corner(1, 1)), ui.at("FriendAddDialogWidget", -85, -45, 170, 90, **MIDDLE),
        ui.at("PartyPanelWidget", 10, 52, 140, 420), ui.at("StatusEffectBarWidget", 10, 10, 10, 10, auto=1),
        ui.at("FriendRequestDialogWidget", -170, -53, 340, 105, **MIDDLE), ui.at("PartyInviteDialogWidget", -170, -53, 340, 105, **MIDDLE),
        ui.at("GuildInviteDialogWidget", -170, -53, 340, 105, **MIDDLE), ui.at("TradeWidget", -141, -84, 282, 167, **MIDDLE),
        ui.at("GuildWidget", -188, -183, 376, 365, **MIDDLE), ui.at("ChatWidget", 0, -37, 600, 325, **corner(0.5, 1))], False))


WINDOWS = [frames, character, inventory, taskbar, target, minimap, party, messenger, whisper, exchange, chat, restart, questions, system, guild, map_window, hud]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--dump", default=os.environ.get("MT2_CLIENT_DUMP", ""))
    parser.add_argument("--out", default="Saved/LegacyUI/layout.json")
    parser.add_argument("windows", nargs="*", help="only these: " + ", ".join(window.__name__ for window in WINDOWS))
    options = parser.parse_args()
    if not options.dump:
        parser.error("--dump or MT2_CLIENT_DUMP is needed")
    client = legacy.Host(options.dump, cache=os.path.join(os.path.dirname(options.out), "cache")).start()
    demo.install(client)
    layouts = Layouts(client)
    for window in WINDOWS:
        if not options.windows or window.__name__ in options.windows:
            window(layouts)
    with open(options.out, "w", encoding="utf-8", newline="\n") as file:
        json.dump({"widgets": layouts.widgets}, file, indent=1)
    print("%d Blueprints, %d elements" % (len(layouts.widgets), sum(len(canvas["items"]) for widget in layouts.widgets for canvas in widget["canvases"])))


if __name__ == "__main__":
    main()
