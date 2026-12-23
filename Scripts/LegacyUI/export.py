"""Reads the windows of a scene and describes them as Unreal canvas items (see unreal.py)."""

import os
import re

import engine as native


def asset(source, root, content="Content"):
    """The texture asset of an original file: /Game/<same folders>/T_<name>."""
    path = os.path.relpath(source, root).replace("\\", "/").replace(" ", "_")
    folder, _, name = path.rpartition("/")
    name = "T_" + name.rpartition(".")[0]
    package = "%s/%s" % (folder, name)
    if not os.path.exists(os.path.join(content, package + ".uasset")):
        raise LookupError("No Unreal texture for %s (%s)" % (source, package))
    return "/Game/%s.%s" % (package, name)


class Exporter:
    def __init__(self, client):
        self.client, self.root = client, client.files.root
        self.count = 0

    # Pictures
    def image(self, image, tile=(0, 0), tint=None):
        if isinstance(image, str):
            name, image = image, self.client.engine.images.get(image)
            if image is None:
                raise LookupError("No image " + name)
        result = {"texture": asset(image.source, self.root)}
        full = image.left == image.top == 0 and (image.right, image.bottom) == (image.pixels.shape[1], image.pixels.shape[0])
        if not full:
            result["region"] = [image.left, image.top, image.width, image.height]
        if any(tile):
            if not full:
                raise ValueError("A part of a texture cannot repeat: " + image.name)
            result["tile"] = list(tile)
        if tint and tuple(tint) != (1.0,) * 4:
            result["tint"] = list(tint)
        return result

    def states(self, *names):
        return [self.image(name) for name in names]

    def button_states(self, button):
        up = button.visuals.get("up")
        if not up:
            return []
        return [self.image(button.visuals.get(state, up)) for state in ("up", "over", "down", "disable")]

    # Text
    @staticmethod
    def text_style(text):
        size = int(text.font_name.rpartition(":")[2] or 12)
        color = native.unpack_color(text.color)
        return {"px": {9: 7, 12: 10, 14: 12}.get(size, size), "color": [round(float(value), 4) for value in color]}

    @staticmethod
    def text_top(text):
        """Upper side of the character cells, relative to the text line."""
        height = text.layout()[2] or 12
        return 1 - {native.TEXT_TOP: 0, native.TEXT_MIDDLE: height // 2, native.TEXT_BOTTOM: height}[text.valign]

    def text(self, text, origin):
        align = {native.TEXT_LEFT: 0.0, native.TEXT_CENTER: 0.5, native.TEXT_RIGHT: 1.0}[text.align]
        item = {"type": "text", "text": text.text, "box": [text.left - origin[0], text.top - origin[1] + self.text_top(text), 10, 10],
                "align": [align, 0], "auto": 1, "visibility": 3, "justify": int(align * 2)}
        item.update(self.text_style(text))
        return item

    def label(self, button):
        """The caption of a button, when it has one."""
        for child in button.children:
            if isinstance(child, native.TextLine) and child.shown:
                label = self.text_style(child)
                label.update(text=child.text, top=child.y + self.text_top(child))
                return label
        return None

    # Windows
    def item(self, window, origin):
        x, y = window.left - origin[0], window.top - origin[1]
        if isinstance(window, native.TextLine):
            return self.text(window, origin) if window.text else None
        if isinstance(window, native.Button):
            item = {"type": "button", "box": [x, y, window.width, window.height], "states": self.button_states(window)}
            label = self.label(window)
            if label:
                item["label"] = label
            return item
        if isinstance(window, native.ImageBox):
            if not window.image:
                return None
            left, top, right, bottom = window.rect
            width = window.image.width * window.scale[0] + left + right
            height = window.image.height * window.scale[1] + top + bottom
            if width <= 0 or height <= 0:
                return None
            item = {"type": "image", "box": [x - left, y - top, width, height], "visibility": 3}
            item.update(self.image(window.image, (int(left + right != 0), int(top + bottom != 0)), window.diffuse))
            return item
        if isinstance(window, (native.Bar, native.Line)):
            color = [round(float(value), 4) for value in native.unpack_color(window.color)]
            return {"type": "image", "box": [x, y, max(1, window.width), max(1, window.height)], "fill": color, "visibility": 3}
        if isinstance(window, native.Bar3D):
            raise TypeError("Bar3D")
        return None

    def items(self, windows, origin, names=None, skip=(), prefix="Legacy_"):
        """
        Everything the windows draw, in drawing order. names: original element name -> widget of the Blueprint;
        skip: names of elements (with their contents) to leave out; boards and title bars have widgets of their own.
        """
        names, result, found = names or {}, [], set()
        def visit(window):
            if not window.shown or window.name in skip:
                return
            kind = type(window.handler).__name__
            if kind in ("Board", "BoardWithTitleBar", "TitleBar", "ThinBoard") and window.name not in names:
                for child in window.children:
                    # Contents of a board are children of it; its own frame has no name.
                    if child.name:
                        visit(child)
                return
            bars = [window]
            if isinstance(window, native.Bar3D):
                bars = self.bar3d(window, origin)
            else:
                bars = [self.item(window, origin)]
            for index, item in enumerate(bars):
                if item is None:
                    continue
                target = names.get(window.name)
                if target:
                    found.add(window.name)
                    item = dict(item, name=target)
                    if item["type"] == "text":
                        # The program writes it.
                        del item["text"]
                else:
                    self.count += 1
                    readable = re.sub(r"\W", "", window.name or kind)
                    item["name"] = "%s%s_%d" % (prefix, readable, self.count)
                    if item["type"] == "button":
                        item["type"] = "image"
                        item.update(item.pop("states")[0] if item.get("states") else {})
                result.append(item)
            for child in window.children:
                if not (isinstance(window, native.Button) and isinstance(child, native.TextLine)):
                    visit(child)
        for window in windows:
            visit(window)
        lost = set(names) - found
        if lost:
            raise LookupError("Not in the original window: " + ", ".join(sorted(lost)))
        return result

    def bar3d(self, window, origin):
        x, y, width, height = window.left - origin[0], window.top - origin[1], window.width, window.height
        dark, light, middle = ([round(float(value), 4) for value in native.unpack_color(color)] for color in window.colors)
        return [{"type": "image", "box": box, "fill": color, "visibility": 3} for box, color in (
            ([x, y, width, height], middle), ([x, y, width, 1], dark), ([x, y, 1, height], dark),
            ([x, y + height, width + 1, 1], light), ([x + width, y, 1, height + 1], light))]


def named(window, name):
    """The visible element with a name."""
    if window.name == name:
        return window
    for child in window.children:
        found = named(child, name)
        if found:
            return found
    return None
