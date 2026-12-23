"""Software version of the original client's 2D interface engine.

Follows EterPythonLib/PythonWindow.cpp, PythonSlotWindow.cpp, PythonGridSlotWindow.cpp and
EterLib/GrpTextInstance.cpp, GrpFontTexture.cpp, GrpExpandedImageInstance.cpp closely enough that the
unmodified ui.py and uiscript files draw the same pixels.
"""

import ctypes
import math
import os
import re
from ctypes import wintypes

import numpy
from PIL import Image

# --- Files ------------------------------------------------------------------------------------------

class Files:
    """Case-insensitive access to the unpacked client data."""

    def __init__(self, root):
        self.root = root
        self.directories = {}
        self.missing = set()

    def _entry(self, directory, name):
        listing = self.directories.get(directory)
        if listing is None:
            try:
                listing = {entry.lower(): entry for entry in os.listdir(directory)}
            except OSError:
                listing = {}
            self.directories[directory] = listing
        return listing.get(name.lower())

    def find(self, name, quiet=False):
        name = name.replace("\\", "/")
        if name[1:3] == ":/":
            name = name[3:]
        candidates = [name]
        if name.lower().startswith("icon/"):
            candidates.append("ymir work/" + name)
        for candidate in candidates:
            path = self.root
            for part in candidate.split("/"):
                if not part or part == ".":
                    continue
                entry = self._entry(path, part)
                if entry is None:
                    path = None
                    break
                path = os.path.join(path, entry)
            if path:
                return path
        if name and not quiet:
            self.missing.add(name)
        return None

    def read(self, name):
        path = self.find(name)
        if path is None:
            raise IOError("No such file: " + name)
        with open(path, "rb") as file:
            return file.read()


class SubImage:
    """A rectangle of a texture (a .sub file, or a whole image)."""

    def __init__(self, pixels, left, top, right, bottom, name, source=""):
        self.pixels, self.source = pixels, source
        self.left, self.top, self.right, self.bottom = left, top, right, bottom
        self.width, self.height = right - left, bottom - top
        self.name = name


class Images:
    def __init__(self, files):
        self.files = files
        self.textures = {}
        self.images = {}

    def texture(self, path):
        if path not in self.textures:
            with Image.open(path) as image:
                self.textures[path] = numpy.asarray(image.convert("RGBA"), dtype=numpy.float32) / 255.0
        return self.textures[path]

    def get(self, name):
        key = name.lower().replace("\\", "/")
        if key not in self.images:
            self.images[key] = self._load(name)
        return self.images[key]

    def _load(self, name):
        path = self.files.find(name)
        if path is None:
            return None
        if not path.lower().endswith(".sub"):
            pixels = self.texture(path)
            return SubImage(pixels, 0, 0, pixels.shape[1], pixels.shape[0], name, path)
        with open(path, "rb") as file:
            text = file.read().decode("latin-1")
        values = {key.lower(): quoted or plain for key, quoted, plain in
                  re.findall(r'^\s*(\w+)\s+(?:"([^"]*)"|(\S+))', text, re.M)}
        if values.get("version") == "2.0":
            directory = name.replace("\\", "/").rpartition("/")[0]
            texture = directory + "/" + values["image"]
        else:
            texture = "d:/ymir work/ui/" + values["image"]
        source = self.files.find(texture)
        if source is None:
            return None
        return SubImage(self.texture(source), *(int(values[key]) for key in ("left", "top", "right", "bottom")), name, source)


# --- Canvas -----------------------------------------------------------------------------------------

NORMAL, SCREEN, COLOR_DODGE, MODULATE = range(4)
TEXT_LEFT, TEXT_CENTER, TEXT_RIGHT = 1, 2, 3
TEXT_TOP, TEXT_MIDDLE, TEXT_BOTTOM = 0x10, 0x20, 0x30


def unpack_color(color):
    color = int(color) & 0xFFFFFFFF
    return ((color >> 16 & 255) / 255.0, (color >> 8 & 255) / 255.0, (color & 255) / 255.0, (color >> 24) / 255.0)


def pack_color(red, green, blue, alpha):
    def channel(value):
        return max(0, min(255, int(value * 255.0 + 0.5)))
    return channel(alpha) << 24 | channel(red) << 16 | channel(green) << 8 | channel(blue)


class Canvas:
    """Premultiplied colour and coverage, so the result can be laid over any background."""

    def __init__(self, width, height):
        self.width, self.height = width, height
        self.pixels = numpy.zeros((height, width, 4), dtype=numpy.float32)

    def blend(self, x, y, source, mode=NORMAL):
        """Draws straight-alpha RGBA pixels."""
        left, top = max(0, x), max(0, y)
        right, bottom = min(self.width, x + source.shape[1]), min(self.height, y + source.shape[0])
        if right <= left or bottom <= top:
            return
        source = source[top - y:bottom - y, left - x:right - x]
        target = self.pixels[top:bottom, left:right]
        alpha = source[:, :, 3:4]
        if mode == MODULATE:
            target[:, :, :3] *= source[:, :, :3]
        elif mode in (SCREEN, COLOR_DODGE):
            target[:, :, :3] += source[:, :, :3] * (1.0 - target[:, :, :3])
        else:
            target[:, :, :3] = source[:, :, :3] * alpha + target[:, :, :3] * (1.0 - alpha)
            target[:, :, 3:4] = alpha + target[:, :, 3:4] * (1.0 - alpha)

    def fill(self, left, top, right, bottom, color):
        width, height = int(right) - int(left), int(bottom) - int(top)
        if width > 0 and height > 0:
            self.blend(int(left), int(top), numpy.broadcast_to(
                numpy.array(unpack_color(color), dtype=numpy.float32), (height, width, 4)))

    def gradation(self, left, top, right, bottom, start, end):
        width, height = int(right - left), int(bottom - top)
        if width <= 0 or height <= 0:
            return
        share = (numpy.arange(height, dtype=numpy.float32) / height)[:, None, None]
        colors = numpy.array(unpack_color(start)) * (1 - share) + numpy.array(unpack_color(end)) * share
        self.blend(int(left), int(top), numpy.broadcast_to(colors, (height, width, 4)).astype(numpy.float32))

    def line(self, x0, y0, x1, y1, color):
        """Direct3D leaves out the last pixel of a line."""
        steps = int(max(abs(x1 - x0), abs(y1 - y0)))
        pixel = numpy.array(unpack_color(color), dtype=numpy.float32).reshape(1, 1, 4)
        if x0 == x1 and steps:
            self.blend(int(x0), int(min(y0, y1)), numpy.repeat(pixel, steps, axis=0))
        elif y0 == y1 and steps:
            self.blend(int(min(x0, x1)), int(y0), numpy.repeat(pixel, steps, axis=1))
        else:
            for step in range(steps):
                self.blend(int(round(x0 + (x1 - x0) * step / steps)), int(round(y0 + (y1 - y0) * step / steps)), pixel)

    def box(self, left, top, right, bottom, color):
        self.line(left, top, right, top, color)
        self.line(left, top, left, bottom, color)
        self.line(right, top, right, bottom, color)
        self.line(left, bottom, right + 1, bottom, color)

    def image(self, image, x, y, scale=(1.0, 1.0), rect=(0.0, 0.0, 0.0, 0.0), diffuse=(1, 1, 1, 1), mode=NORMAL,
              rotation=0.0, origin=(0.0, 0.0)):
        """CGraphicExpandedImageInstance::OnRender. rect enlarges the image and repeats the texture."""
        left, top, right, bottom = rect
        if rotation:
            self._rotated(image, x + origin[0], y + origin[1], scale, diffuse, mode, rotation)
            return
        x0, y0 = x - left, y - top
        x1, y1 = x + image.width * scale[0] + right, y + image.height * scale[1] + bottom
        px0, py0 = math.ceil(x0 - 0.5), math.ceil(y0 - 0.5)
        px1, py1 = math.ceil(x1 - 0.5), math.ceil(y1 - 0.5)
        if px1 <= px0 or py1 <= py0 or x1 == x0 or y1 == y0:
            return
        u0, u1 = image.left - left, image.right + right
        v0, v1 = image.top - top, image.bottom + bottom
        # Direct3D 8: the pixel centre lies on the integer, and the quad is moved by half a pixel.
        us = u0 + (numpy.arange(px0, px1) - x0 + 0.5) * (u1 - u0) / (x1 - x0)
        vs = v0 + (numpy.arange(py0, py1) - y0 + 0.5) * (v1 - v0) / (y1 - y0)
        self.blend(px0, py0, self._sample(image.pixels, us[None, :], vs[:, None]) *
                   numpy.array(diffuse, dtype=numpy.float32), mode)

    def _rotated(self, image, x, y, scale, diffuse, mode, rotation):
        half_width, half_height = image.width / 2.0 * scale[0], image.height / 2.0 * scale[1]
        reach = int(math.hypot(half_width, half_height)) + 2
        columns, rows = numpy.meshgrid(numpy.arange(-reach, reach), numpy.arange(-reach, reach))
        angle = math.radians(rotation)
        u = columns * math.cos(angle) + rows * math.sin(angle)
        v = -columns * math.sin(angle) + rows * math.cos(angle)
        source = self._sample(image.pixels, image.left + (u + half_width) / scale[0], image.top + (v + half_height) / scale[1])
        source = source * numpy.array(diffuse, dtype=numpy.float32)
        source[(abs(u) > half_width) | (abs(v) > half_height)] = 0
        self.blend(int(x) - reach, int(y) - reach, source, mode)

    @staticmethod
    def _sample(pixels, u, v):
        """Bilinear, wrapped. Exact for unscaled images."""
        height, width = pixels.shape[:2]
        u, v = numpy.broadcast_arrays(u - 0.5, v - 0.5)
        u0, v0 = numpy.floor(u + 1e-4).astype(int), numpy.floor(v + 1e-4).astype(int)
        fu, fv = numpy.clip(u - u0, 0, 1)[..., None], numpy.clip(v - v0, 0, 1)[..., None]
        fu, fv = numpy.where(fu < 1e-3, 0, fu), numpy.where(fv < 1e-3, 0, fv)
        def at(row, column):
            return pixels[row % height, column % width]
        return ((at(v0, u0) * (1 - fu) + at(v0, u0 + 1) * fu) * (1 - fv) +
                (at(v0 + 1, u0) * (1 - fu) + at(v0 + 1, u0 + 1) * fu) * fv).astype(numpy.float32)

    def picture(self, background=None):
        if background is None:
            alpha = self.pixels[:, :, 3:4]
            color = numpy.divide(self.pixels[:, :, :3], alpha, out=numpy.zeros_like(self.pixels[:, :, :3]), where=alpha > 0)
            result = numpy.concatenate([color, alpha], axis=2)
            return Image.fromarray((result.clip(0, 1) * 255 + 0.5).astype(numpy.uint8), "RGBA")
        back = numpy.array(background, dtype=numpy.float32) / 255.0
        result = self.pixels[:, :, :3] + back * (1.0 - self.pixels[:, :, 3:4])
        return Image.fromarray((result.clip(0, 1) * 255 + 0.5).astype(numpy.uint8), "RGB")


# --- Text -------------------------------------------------------------------------------------------

class _BitmapInfoHeader(ctypes.Structure):
    _fields_ = [("biSize", wintypes.DWORD), ("biWidth", wintypes.LONG), ("biHeight", wintypes.LONG),
                ("biPlanes", wintypes.WORD), ("biBitCount", wintypes.WORD), ("biCompression", wintypes.DWORD),
                ("biSizeImage", wintypes.DWORD), ("biXPelsPerMeter", wintypes.LONG), ("biYPelsPerMeter", wintypes.LONG),
                ("biClrUsed", wintypes.DWORD), ("biClrImportant", wintypes.DWORD)]


class _AbcFloat(ctypes.Structure):
    _fields_ = [("a", ctypes.c_float), ("b", ctypes.c_float), ("c", ctypes.c_float)]


class Font:
    """GDI glyphs reduced to on/off pixels, as CGraphicFontTexture does."""
    SIZE = 128

    def __init__(self, name):
        match = re.match(r"^(.*?)(?::(\d+)(i?))?$", name)
        face, size, italic = match.group(1), int(match.group(2) or 12), bool(match.group(3))
        gdi = self.gdi = ctypes.WinDLL("gdi32")
        for function in ("CreateCompatibleDC", "CreateDIBSection", "CreateFontW", "SelectObject"):
            getattr(gdi, function).restype = ctypes.c_void_p
        gdi.SelectObject.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
        self.dc = ctypes.c_void_p(gdi.CreateCompatibleDC(None))
        header = _BitmapInfoHeader(ctypes.sizeof(_BitmapInfoHeader), self.SIZE, -self.SIZE, 1, 32, 0, 0, 0, 0, 0, 0)
        bits = ctypes.c_void_p()
        bitmap = gdi.CreateDIBSection(self.dc, ctypes.byref(header), 0, ctypes.byref(bits), None, 0)
        gdi.SelectObject(self.dc, bitmap)
        self.pixels = numpy.ctypeslib.as_array(ctypes.cast(bits, ctypes.POINTER(ctypes.c_uint32)), (self.SIZE, self.SIZE))
        font = gdi.CreateFontW(size, 0, 0, 0, 400, italic, False, False, 0, 0, 0, 4, 0, ctypes.c_wchar_p(face))
        gdi.SelectObject(self.dc, font)
        gdi.SetTextColor(self.dc, 0xFFFFFF)
        gdi.SetBkColor(self.dc, 0)
        self.glyphs = {}

    def glyph(self, character):
        """(coverage, width, height, advance)"""
        if character == "\x08":
            character = " "
        if character not in self.glyphs:
            size, abc = wintypes.SIZE(), _AbcFloat()
            text = ctypes.c_wchar_p(character)
            self.gdi.GetTextExtentPoint32W(self.dc, text, 1, ctypes.byref(size))
            self.gdi.GetCharABCWidthsFloatW(self.dc, ord(character), ord(character), ctypes.byref(abc))
            width = int(abc.b) + (math.ceil(abc.a) if abc.a > 0 else 0) + (math.ceil(abc.c) if abc.c > 0 else 0) + 1
            self.pixels[:] = 0
            self.gdi.TextOutW(self.dc, 0, 0, text, 1)
            self.gdi.GdiFlush()
            coverage = (self.pixels[:size.cy, :width] & 0xFF != 0).astype(numpy.float32)
            self.glyphs[character] = (coverage, width, size.cy, math.ceil(abc.a + abc.b + abc.c))
        return self.glyphs[character]


# --- Windows ----------------------------------------------------------------------------------------

TEXT_TAGS = re.compile(r"\|c([0-9a-fA-F]{8})|\|r|\|H[^|]*\|h|\|h|\|\||.", re.S)


class Window:
    def __init__(self, engine, handler):
        self.engine, self.handler = engine, handler
        self.name = ""
        self.x = self.y = self.width = self.height = 0
        self.left = self.top = 0
        self.shown = False
        self.parent, self.children, self.flags = None, [], set()
        self.horizontal, self.vertical = 0, 0

    # Tree
    def SetName(self, name): self.name = name
    def GetName(self): return self.name
    def GetChildCount(self): return len(self.children)
    def AddFlag(self, flag): self.flags.add(flag)
    def IsRTL(self): return 0
    def IsFocus(self): return self.engine.focus is self
    def SetFocus(self): self.engine.focus = self
    def KillFocus(self): self.engine.focus = None
    def Show(self): self.shown = True
    def Hide(self): self.shown = False
    def IsShow(self): return self.shown
    def IsRendering(self): return self.shown and (self.parent is None or self.parent.IsRendering())

    def SetParent(self, parent):
        if self.parent:
            self.parent.children.remove(self)
        self.parent = parent
        parent.children.append(self)

    def SetTop(self):
        if "float" in self.flags and self.parent:
            self.parent.children.remove(self)
            self.parent.children.append(self)
            self.call("OnTop")

    def Destroy(self):
        if self.parent and self in self.parent.children:
            self.parent.children.remove(self)
        self.parent, self.handler = None, None
        self.children = []

    def call(self, name, *args):
        method = getattr(self.handler, name, None) if self.handler is not None else None
        return method(*args) if method else None

    # Place
    def SetWindowSize(self, width, height): self.width, self.height = int(width), int(height)
    def GetWindowWidth(self): return self.width
    def GetWindowHeight(self): return self.height
    def GetWindowLocalPosition(self): return self.x, self.y
    def GetWindowGlobalPosition(self): return self.left, self.top
    def GetWindowRect(self): return self.left, self.top, self.width, self.height

    def SetWindowPosition(self, x, y):
        self.x, self.y = int(x), int(y)
        self.UpdateRect()

    def SetWindowHorizontalAlign(self, align):
        self.horizontal = align
        self.UpdateRect()

    def SetWindowVerticalAlign(self, align):
        self.vertical = align
        self.UpdateRect()

    def UpdateRect(self):
        self.left, self.top = self.x, self.y
        parent = self.parent
        if parent:
            width, height = parent.GetWindowWidth(), parent.GetWindowHeight()
            if self.vertical == 1:
                self.top = int((height - self.GetWindowHeight()) / 2) + self.y
            elif self.vertical == 2:
                self.top = height - self.y
            if self.horizontal == 1:
                self.left = int(width / 2) - int(self.GetWindowWidth() / 2) + self.x
            elif self.horizontal == 2:
                self.left = abs(width) - self.x
            self.left += parent.left
            self.top += parent.top
        self.moved()
        for child in self.children:
            child.UpdateRect()

    def moved(self): pass

    # Mouse
    def GetMouseLocalPosition(self):
        return self.engine.mouse[0] - self.left, self.engine.mouse[1] - self.top

    def IsIn(self):
        x, y = self.engine.mouse
        return self.left <= x <= self.left + self.width and self.top <= y <= self.top + self.height

    # Drawing
    def update(self):
        if self.shown:
            self.on_update()
            for child in list(self.children):
                child.update()

    def render(self, canvas):
        if self.shown:
            self.draw(canvas)
            for child in list(self.children):
                child.render(canvas)

    def on_update(self): self.call("OnUpdate")
    def draw(self, canvas): self.call("OnRender")


class Colored(Window):
    color = 0xFF000000

    def SetColor(self, *colors):
        self.color = colors[0]


class Box(Colored):
    def draw(self, canvas): canvas.box(self.left, self.top, self.left + self.width, self.top + self.height, self.color)


class Bar(Colored):
    def draw(self, canvas): canvas.fill(self.left, self.top, self.left + self.width, self.top + self.height, self.color)


class Line(Colored):
    def draw(self, canvas): canvas.line(self.left, self.top, self.left + self.width, self.top + self.height, self.color)


class Bar3D(Window):
    colors = pack_color(.2, .2, .2, 1), pack_color(.7, .7, .7, 1), 0xFF000000

    def SetColor(self, *colors): self.colors = colors

    def draw(self, canvas):
        right, bottom = self.left + self.width, self.top + self.height
        canvas.fill(self.left, self.top, right, bottom, self.colors[2])
        canvas.line(self.left, self.top, right, self.top, self.colors[0])
        canvas.line(self.left, self.top, self.left, bottom, self.colors[0])
        canvas.line(self.left, bottom, right, bottom, self.colors[1])
        canvas.line(right, self.top, right, bottom, self.colors[1])


class TextLine(Window):
    def __init__(self, engine, handler):
        super().__init__(engine, handler)
        self.text, self.font, self.font_name, self.color = "", None, "", pack_color(.78, .78, .78, 1)
        self.align, self.valign, self.limit = TEXT_LEFT, TEXT_TOP, 1600.0
        self.secret = self.outline = self.multiline = False
        self.outline_color = 0xFF000000
        self.maximum = 0

    def SetMax(self, maximum): self.maximum = maximum
    def SetHorizontalAlign(self, align): self.align = align
    def SetVerticalAlign(self, align): self.valign = align
    def SetSecret(self, value): self.secret = bool(value)
    def SetOutline(self, value): self.outline = bool(value)
    def SetFeather(self, value): pass
    def SetMultiLine(self, value): self.multiline = bool(value)
    def SetFontName(self, name): self.font, self.font_name = self.engine.font(name), name
    def SetLimitWidth(self, width): self.limit = float(width)
    def SetText(self, text): self.text = str(text)
    def GetText(self): return self.text
    def ShowCursor(self): pass
    def HideCursor(self): pass
    def GetCursorPosition(self): return 0

    def SetFontColor(self, *color):
        self.color = color[0] if len(color) == 1 else pack_color(*(tuple(color) + (1.0,))[:4])

    def characters(self):
        color, hidden = self.color, False
        for match in TEXT_TAGS.finditer(self.text):
            token = match.group(0)
            if self.secret:
                for _ in token:
                    yield "*", self.color
            elif match.group(1):
                color = int(match.group(1), 16)
            elif token == "|r":
                color = self.color
            elif token == "|h" or token.startswith("|H"):
                pass
            else:
                yield ("|" if token == "||" else token), color

    def layout(self):
        if self.font is None:
            return [], 0, 0
        glyphs = [(self.font.glyph(character), color) for character, color in self.characters()]
        height = max([self.font.glyph(" ")[2]] + [glyph[2] for glyph, _ in glyphs])
        return glyphs, sum(glyph[3] for glyph, _ in glyphs), height

    def GetTextSize(self): return self.layout()[1:]

    def draw(self, canvas):
        glyphs, width, height = self.layout()
        x, y = self.left, self.top + 1.0
        if self.align == TEXT_RIGHT:
            x -= width
        elif self.align == TEXT_CENTER:
            x -= width // 2
        if self.valign == TEXT_BOTTOM:
            y -= height
        elif self.valign == TEXT_MIDDLE:
            y -= height / 2.0
        placed, cx, cy = [], x, y
        for (coverage, glyph_width, glyph_height, advance), color in glyphs:
            if cx + glyph_width - self.left > self.limit:
                if not self.multiline:
                    break
                cx, cy = x, cy + glyph_height
            placed.append((math.ceil(cx - 0.5), math.ceil(cy - 0.5), coverage, color))
            cx += advance
        def stamp(px, py, coverage, color):
            red, green, blue, alpha = unpack_color(color)
            source = numpy.empty(coverage.shape + (4,), dtype=numpy.float32)
            source[:, :, 0], source[:, :, 1], source[:, :, 2] = red, green, blue
            source[:, :, 3] = coverage * alpha
            canvas.blend(px, py, source)
        if self.outline:
            for px, py, coverage, _ in placed:
                for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                    stamp(px + dx, py + dy, coverage, self.outline_color)
        for glyph in placed:
            stamp(*glyph)


class NumberLine(Window):
    SPECIAL = {":": "colon", "?": "questionmark", "/": "slash", "%": "percent", "+": "plus", "m": "m", "g": "g", "p": "p"}

    def __init__(self, engine, handler=None):
        super().__init__(engine, handler)
        self.path, self.align, self.images = "d:/ymir work/ui/game/taskbar/", 0, []

    def SetPath(self, path): self.path = path
    def SetNumberHorizontalAlignCenter(self): self.align = 1
    def SetNumberHorizontalAlignRight(self): self.align = 2

    def SetNumber(self, number):
        names = [self.SPECIAL.get(c, c if c.isdigit() else None) for c in str(number)]
        images = [self.engine.images.get(self.path + name + ".sub") for name in names if name]
        self.images = [image for image in images if image]

    def draw(self, canvas):
        x, total = self.left, sum(image.width for image in self.images)
        x -= (0, total // 2, total)[self.align]
        for image in self.images:
            canvas.image(image, x, self.top)
            x += image.width


class ImageBox(Window):
    image = None

    def __init__(self, engine, handler):
        super().__init__(engine, handler)
        self.reset()

    def reset(self):
        self.scale, self.rect, self.diffuse = (1.0, 1.0), (0.0,) * 4, (1.0,) * 4
        self.mode, self.rotation, self.origin = NORMAL, 0.0, (0.0, 0.0)

    def LoadImage(self, name):
        self.reset()
        self.image = self.engine.images.get(name) if name else None
        if self.image is None:
            return False
        self.width, self.height = self.image.width, self.image.height
        self.UpdateRect()
        return True

    # The image box answers with the size of its picture, whatever its window size is.
    def GetWidth(self): return self.image.width if self.image else 0
    def GetHeight(self): return self.image.height if self.image else 0
    GetWindowWidth, GetWindowHeight = GetWidth, GetHeight
    def SetDiffuseColor(self, *color): self.diffuse = tuple(color)
    def SetScale(self, x, y):
        self.scale = (x, y)
        self.width, self.height = int(self.GetWidth() * x), int(self.GetHeight() * y)
    def SetOrigin(self, x, y): self.origin = (x, y)
    def SetRotation(self, rotation): self.rotation = rotation
    def SetRenderingRect(self, *rect):
        # The engine stores whole pixels.
        self.rect = tuple(float(int(numpy.float32(size) * numpy.float32(value))) for value, size in
                          zip(rect, (self.GetWidth(), self.GetHeight()) * 2))
    def SetRenderingMode(self, mode): self.mode = mode
    def SetDelay(self, delay): pass

    def draw(self, canvas):
        if self.image:
            canvas.image(self.image, self.left, self.top, self.scale, self.rect, self.diffuse, self.mode, self.rotation, self.origin)


class ExpandedImageBox(ImageBox):
    pass


class AniImageBox(ImageBox):
    def __init__(self, engine, handler):
        super().__init__(engine, handler)
        self.frames = []

    def AppendImage(self, name):
        image = self.engine.images.get(name)
        if image:
            self.frames.append(image)
            self.image = self.frames[self.engine.frame % len(self.frames)]

    GetWindowWidth, GetWindowHeight = Window.GetWindowWidth, Window.GetWindowHeight


class Button(Window):
    toggles = False

    def __init__(self, engine, handler):
        super().__init__(engine, handler)
        self.visuals, self.state, self.enabled = {}, "up", True

    def _visual(self, state, name):
        image = self.engine.images.get(name) if name else None
        if image is None:
            return False
        self.visuals[state] = image
        self.width, self.height = image.width, image.height
        if state == "up":
            self.state = "up"
        return True

    def SetUpVisual(self, name): return self._visual("up", name)
    def SetOverVisual(self, name): return self._visual("over", name)
    def SetDownVisual(self, name): return self._visual("down", name)
    def SetDisableVisual(self, name): return self._visual("disable", name)
    def _file(self, state): return self.visuals[state].name if state in self.visuals else ""
    def GetUpVisualFileName(self): return self._file("up")
    def GetOverVisualFileName(self): return self._file("over")
    def GetDownVisualFileName(self): return self._file("down")
    def Flash(self): pass
    def Enable(self): self.enabled, self.state = True, "up"
    def Disable(self):
        self.enabled = False
        if "disable" in self.visuals:
            self.state = "disable"
    def SetUp(self): self.state = "up"
    def Down(self): self.state = "down"
    def Over(self): self.state = "over"
    def IsDown(self): return self.state == "down"
    def SetRestrictMovementArea(self, x, y, width, height): self.area = (x, y, width, height)

    def draw(self, canvas):
        image = self.visuals.get(self.state)
        if image:
            canvas.image(image, self.left, self.top)
        self.call("OnRender")


class DragButton(Button):
    area = None

    def moved(self):
        x, y, width, height = self.area or (0, 0, self.engine.width, self.engine.height)
        self.x = min(max(self.x, x), max(0, x + width - self.width))
        self.y = min(max(self.y, y), max(0, y + height - self.height))
        self.left, self.top = self.x, self.y
        if self.parent:
            self.left += self.parent.left
            self.top += self.parent.top


class Slot:
    def __init__(self, index, x, y, width, height):
        self.index, self.x, self.y, self.width, self.height = index, x, y, width, height
        self.base, self.states = True, set()
        self.button = self.sign = self.cover = None
        self.clear()

    def clear(self):
        self.item, self.image, self.number, self.placed = None, None, None, (1, 1)
        self.diffuse, self.cooldown, self.active = (1.0,) * 4, None, False
        self.states = self.states & {"always_cover"}


class SlotWindow(Window):
    def __init__(self, engine, handler):
        super().__init__(engine, handler)
        self.slots, self.base, self.base_color, self.style, self.selected = [], None, (1.0,) * 4, 0, []

    def slot(self, index):
        return next((slot for slot in self.slots if slot.index == index), None)

    def SetSlotStyle(self, style): self.style = style
    def AppendSlot(self, index, x, y, width, height): self.slots.append(Slot(index, int(x), int(y), int(width), int(height)))
    def HasSlot(self, index): return self.slot(index) is not None
    def GetSlotCount(self): return len(self.slots)

    def SetSlotBaseImage(self, name, *color):
        self.base, self.base_color = self.engine.images.get(name), tuple(color)

    def SetSlot(self, index, item, width, height, image, color=(1.0,) * 4):
        slot = self.slot(index)
        if slot is None:
            return
        slot.clear()
        slot.item, slot.placed, slot.diffuse = item, (width, height), tuple(color)
        slot.image = image if isinstance(image, SubImage) else None

    def SetSlotCount(self, index, count): self._count(index, str(count) if count > 0 else "")
    def SetSlotCountNew(self, index, grade, count):
        self._count(index, ("%d" % count, "m%d" % count, "g%d" % count, "p")[min(grade, 3)] if count > 0 else "")

    def _count(self, index, text):
        slot = self.slot(index)
        if slot:
            slot.number = None
            if text:
                slot.number = NumberLine(self.engine)
                slot.number.SetNumberHorizontalAlignRight()
                slot.number.SetNumber(text)

    def SetSlotCoolTime(self, index, duration, elapsed=0.0):
        slot = self.slot(index)
        if slot:
            slot.cooldown = elapsed / duration if duration else None

    def _state(self, index, state, value):
        slot = self.slot(index)
        if slot:
            (slot.states.add if value else slot.states.discard)(state)

    def LockSlot(self, index): self._state(index, "lock", True)
    def UnlockSlot(self, index): self._state(index, "lock", False)
    def DisableSlot(self, index): self._state(index, "disable", True)
    def EnableSlot(self, index): self._state(index, "disable", False)
    def ActivateSlot(self, index, *color):
        slot = self.slot(index)
        if slot: slot.active = True
    def DeactivateSlot(self, index):
        slot = self.slot(index)
        if slot: slot.active = False
    def ClearSlot(self, index):
        slot = self.slot(index)
        if slot: slot.clear()
    def ClearAllSlot(self):
        self.slots = []
    def RefreshSlot(self): pass
    def SetUseMode(self, value): pass
    def SetUsableItem(self, value): pass
    def SelectSlot(self, index):
        if index in self.selected: self.selected.remove(index)
        else: self.selected.append(index)
    def ClearSelected(self): self.selected = []
    def ShowSlotBaseImage(self, index):
        slot = self.slot(index)
        if slot: slot.base = True
    def HideSlotBaseImage(self, index):
        slot = self.slot(index)
        if slot: slot.base = False

    def _child_button(self, names):
        button = Button(self.engine, None)
        for state, name in zip(("up", "over", "down", "disable"), names):
            button._visual(state, name)
        return button

    def AppendSlotButton(self, *names):
        for slot in self.slots:
            slot.button = self._child_button(names)
    def ShowSlotButton(self, index):
        slot = self.slot(index)
        if slot and slot.button: slot.button.Show()
    def HideAllSlotButton(self):
        for slot in self.slots:
            if slot.button: slot.button.Hide()
    def AppendRequirementSignImage(self, name):
        for slot in self.slots:
            slot.sign = ImageBox(self.engine, None)
            slot.sign.LoadImage(name)
    def ShowRequirementSign(self, index):
        slot = self.slot(index)
        if slot and slot.sign: slot.sign.Show()
    def HideRequirementSign(self, index):
        slot = self.slot(index)
        if slot and slot.sign: slot.sign.Hide()
    def SetCoverButton(self, index, up, over, down, disable, left=1, right=1):
        slot = self.slot(index)
        if slot:
            slot.cover = self._child_button((up, over, down, disable))
            slot.cover.Show()
    def EnableCoverButton(self, index):
        slot = self.slot(index)
        if slot and slot.cover: slot.cover.Enable()
    def DisableCoverButton(self, index):
        slot = self.slot(index)
        if slot and slot.cover: slot.cover.Disable()
    def IsDisableCoverButton(self, index):
        slot = self.slot(index)
        return bool(slot and slot.cover and not slot.cover.enabled)
    def SetAlwaysRenderCoverButton(self, index, value=True): self._state(index, "always_cover", value)

    def _at(self, canvas, window, x, y):
        window.left, window.top = self.left + x, self.top + y
        window.render(canvas)

    def draw(self, canvas):
        self.call("OnRender")
        if self.base:
            for slot in self.slots:
                if slot.base:
                    canvas.image(self.base, self.left + slot.x, self.top + slot.y, diffuse=self.base_color)
        for index in self.selected:
            slot = self.slot(index)
            if slot:
                self._cover(canvas, slot, pack_color(1, 1, 1, .5))
        for slot in self.slots:
            if slot.image:
                canvas.image(slot.image, self.left + slot.x, self.top + slot.y, diffuse=slot.diffuse)
            if slot.item is None:
                if "always_cover" in slot.states and slot.cover:
                    self._at(canvas, slot.cover, slot.x, slot.y)
                continue
            if "disable" in slot.states:
                self._cover(canvas, slot, pack_color(1, 0, 0, .3))
            if slot.cooldown is not None and slot.cooldown < 1.0:
                self._cooldown(canvas, slot)
            if slot.cover:
                self._at(canvas, slot.cover, slot.x, slot.y)
            if slot.number:
                slot.number.left = self.left + slot.placed[0] * 32 + slot.x - 4
                slot.number.top = self.top + slot.y + slot.placed[1] * 32 - 10
                slot.number.draw(canvas)
            if slot.active:
                effect = self.engine.images.get("d:/ymir work/ui/public/slotactiveeffect/%02d.sub" % (self.engine.frame % 13))
                if effect:
                    canvas.image(effect, self.left + slot.x, self.top + slot.y, mode=SCREEN)
        for slot in self.slots:
            if slot.item is not None and "lock" in slot.states:
                self._cover(canvas, slot, pack_color(0, 0, 0, .5))
            if slot.button:
                self._at(canvas, slot.button, slot.x + 1, slot.y + 19)
            if slot.sign:
                self._at(canvas, slot.sign, slot.x - 7, slot.y + 10)

    def _cover(self, canvas, slot, color):
        canvas.fill(self.left + slot.x, self.top + slot.y, self.left + slot.x + slot.width, self.top + slot.y + slot.height, color)

    def _cooldown(self, canvas, slot):
        """The part of the clock that is still to come stays dark."""
        rows, columns = numpy.mgrid[0:32, 0:32]
        angle = numpy.degrees(numpy.arctan2(columns - 15.5, 15.5 - rows)) % 360
        source = numpy.zeros((32, 32, 4), dtype=numpy.float32)
        source[:, :, 3] = (angle >= slot.cooldown * 360) * 0.5
        canvas.blend(self.left + slot.x, self.top + slot.y, source)


class GridSlotWindow(SlotWindow):
    def ArrangeSlot(self, start, columns, rows, width, height, gap_x, gap_y):
        self.slots = []
        for x in range(columns):
            for y in range(rows):
                self.AppendSlot(start + x + y * columns, x * (width + gap_x), y * (height + gap_y), width, height)
        self.width, self.height = columns * (width + gap_x), rows * (height + gap_y)


class MarkBox(Window):
    """Guild emblem: a plain placeholder, because marks are uploaded by players."""
    def MarkBox_Load(self): self.width, self.height = 16, 12
    def MarkBox_SetImageFilename(self, name): pass
    def MarkBox_SetIndex(self, index): pass
    def MarkBox_SetScale(self, scale): self.width, self.height = int(16 * scale), int(12 * scale)
    def MarkBox_SetDiffuseColor(self, *color): pass


class Engine:
    LAYERS = "GAME", "UI_BOTTOM", "UI", "TOP_MOST", "CURTAIN"
    CLASSES = {
        "Register": Window, "RegisterSlotWindow": SlotWindow, "RegisterGridSlotWindow": GridSlotWindow,
        "RegisterTextLine": TextLine, "RegisterMarkBox": MarkBox, "RegisterImageBox": ImageBox,
        "RegisterExpandedImageBox": ExpandedImageBox, "RegisterAniImageBox": AniImageBox, "RegisterButton": Button,
        "RegisterRadioButton": Button, "RegisterToggleButton": Button, "RegisterDragButton": DragButton,
        "RegisterBox": Box, "RegisterBar": Bar, "RegisterLine": Line, "RegisterBar3D": Bar3D,
        "RegisterNumberLine": NumberLine, "RegisterRenderTarget": Window,
    }

    def __init__(self, files, width, height):
        self.files, self.images = files, Images(files)
        self.width, self.height = width, height
        self.fonts, self.focus, self.mouse, self.frame = {}, None, (-1, -1), 4
        self.canvas = None
        self.color = 0xFFFFFFFF
        self.layers = {}
        for name in self.LAYERS:
            layer = Window(self, None)
            layer.name, layer.width, layer.height, layer.shown = name, width, height, True
            self.layers[name] = layer

    def font(self, name):
        if name not in self.fonts:
            self.fonts[name] = Font(name)
        return self.fonts[name]

    def register(self, kind, handler, layer):
        window = self.CLASSES[kind](self, handler)
        # Handlers own their windows; keep no reference that would hide a destroyed one.
        window.SetParent(self.layers.get(layer, self.layers["UI"]))
        return window

    def render(self, windows=None):
        """Draws all layers, or only the given windows with everything inside them."""
        self.canvas = Canvas(self.width, self.height)
        for window in windows if windows is not None else self.layers.values():
            window.update()
            window.render(self.canvas)
        return self.canvas
