"""Runs the original client's Python 2 scripts and answers for its native modules."""

import ast
import builtins
import os
import sys
import types
import warnings

import engine as native

with warnings.catch_warnings():
    warnings.simplefilter("ignore")
    from lib2to3 import pygram, pytree, refactor
    from lib2to3.pgen2 import driver

FIXES = ["lib2to3.fixes.fix_" + name for name in (
    "apply", "basestring", "dict", "except", "exec", "execfile", "filter", "funcattrs", "has_key", "idioms", "long", "map",
    "methodattrs", "ne", "next", "nonzero", "numliterals", "print", "raise", "raw_input", "reduce", "repr", "standarderror",
    "tuple_params", "types", "unicode", "xrange", "zip") if name not in ("idioms", "execfile")]

SCRIPT_MODULES = "exceptions", "__builtin__"


def _divide(left, right):
    """Python 2 division: whole numbers stay whole."""
    if isinstance(left, int) and isinstance(right, int):
        return left // right
    return left / right


def _order(operator, left, right):
    """Python 2 could sort None: it is smaller than everything else."""
    if left is None or right is None:
        left, right = left is not None, right is not None
    return {"Lt": left < right, "LtE": left <= right, "Gt": left > right, "GtE": left >= right}[operator]


class _Python2(ast.NodeTransformer):
    def visit_Compare(self, node):
        self.generic_visit(node)
        if len(node.ops) == 1 and isinstance(node.ops[0], (ast.Lt, ast.LtE, ast.Gt, ast.GtE)):
            arguments = [ast.Constant(type(node.ops[0]).__name__), node.left, node.comparators[0]]
            return ast.copy_location(ast.Call(ast.Name("_order", ast.Load()), arguments, []), node)
        return node

    def visit_BinOp(self, node):
        self.generic_visit(node)
        if isinstance(node.op, ast.Div):
            return ast.copy_location(ast.Call(ast.Name("_divide", ast.Load()), [node.left, node.right], []), node)
        return node

    def visit_AugAssign(self, node):
        self.generic_visit(node)
        if isinstance(node.op, ast.Div):
            node.op = ast.FloorDiv()
        return node


class NativeModule(types.ModuleType):
    """A C++ module: known members answer properly, unknown constants get a number and unknown functions return 0."""

    def __init__(self, name, members=None):
        super().__init__(name)
        self.__dict__["_next"] = 1000
        self.__dict__["unknown"] = set()
        self.__dict__.update(members or {})

    def __getattr__(self, name):
        if name.startswith("__"):
            raise AttributeError(name)
        self.unknown.add(name)
        if name.upper() == name:
            self.__dict__["_next"] += 1
            value = self._next
        else:
            def value(*_):
                return 0
        self.__dict__[name] = value
        return value


class Host:
    def __init__(self, dump, width=1024, height=768, locale="locale/en", cache=None, codepage=1252):
        self.files = native.Files(dump)
        self.engine = native.Engine(self.files, width, height)
        self.locale, self.codepage, self.cache = locale, codepage, cache
        self.encoding = "cp%d" % codepage
        self.modules, self.errors, self.printed, self.absent = {}, [], [], set()
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            self.fixer = refactor.RefactoringTool(FIXES)
        builtins._divide, builtins._order = _divide, _order
        builtins.TRUE, builtins.FALSE = True, False
        builtins.pack_open = self.open_text
        builtins.execfile = self.execute_file
        self._install()

    # --- Scripts

    def text(self, name):
        data = self.files.read(name)
        return data.decode(self.encoding, "replace").replace("\r\n", "\n").replace("\r", "\n")

    def open_text(self, name, mode="r"):
        import io
        return io.StringIO(self.text(name))

    def compile(self, name):
        import marshal
        import hashlib
        path = self.files.find(name)
        if path is None:
            raise IOError("No such file: " + name)
        with open(path, "rb") as file:
            data = file.read()
        key = None
        if self.cache:
            os.makedirs(self.cache, exist_ok=True)
            key = os.path.join(self.cache, hashlib.sha1(data + repr((self.encoding, FIXES, 4)).encode()).hexdigest() + ".bin")
            if os.path.exists(key):
                with open(key, "rb") as file:
                    return marshal.load(file)
        text = data.decode(self.encoding, "replace").replace("\r\n", "\n").replace("\r", "\n").replace("\x1a", "")
        # The old parser accepted things lib2to3 does not: "0777"-like text never appears, but tabs mixed with spaces do.
        text = "\n".join(line.expandtabs(8) if line[:1] in " \t" else line for line in text.split("\n")) + "\n"
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            tree = ast.parse(str(self.fixer.refactor_string(text, name)), path)
            code = compile(ast.fix_missing_locations(_Python2().visit(tree)), path, "exec")
        if key:
            with open(key, "wb") as file:
                marshal.dump(code, file)
        return code

    def execute_file(self, name, dictionary):
        dictionary.setdefault("__builtins__", builtins)
        exec(self.compile(name), dictionary)

    def load(self, name):
        """Imports a script of the client, whatever the case of its name."""
        return __import__(name)

    # sys.meta_path protocol
    def find_spec(self, name, path=None, target=None):
        from importlib.machinery import ModuleSpec
        if "." in name:
            return None
        if name in self.modules or name in SCRIPT_MODULES or self.files.find(name + ".py", quiet=True):
            return ModuleSpec(name, self)
        return None

    def create_module(self, spec):
        name = spec.name
        if name in self.modules:
            return self.modules[name]
        module = types.ModuleType(name)
        for loaded in list(sys.modules.values()):
            if getattr(loaded, "__legacy__", None) == name.lower():
                return loaded
        module.__legacy__ = name.lower()
        return module

    def exec_module(self, module):
        name = getattr(module, "__legacy__", None)
        if name is None or module.__dict__.get("__executed__"):
            return
        module.__executed__ = True
        if name in ("exceptions", "__builtin__"):
            module.__dict__.update({key: value for key, value in vars(builtins).items() if not key.startswith("__")})
            return
        module.__dict__["print"] = lambda *args, **_: self.printed.append(" ".join(map(str, args)))
        if name in ("localeinfo", "uiscriptlocale"):
            # Texts that this locale lacks show their own name.
            def missing_text(key):
                if key.startswith("_") or key.upper() != key:
                    raise AttributeError(key)
                self.absent.add("%s.%s" % (name, key))
                return key
            module.__getattr__ = missing_text
        exec(self.compile(name + ".py"), module.__dict__)

    # --- Native modules

    def _install(self):
        for name in ("app grp player item skill net chr chrmgr nonplayer snd ime dbg guild wndMgr grpText grpImage background "
                     "systemSetting chat event quest shop exchange safebox messenger miniMap textTail effect fly pack stat "
                     "renderTarget grpThing ServerStateChecker profiler serverInfo cythonizer psyco sourceWriter "
                     "mark mouse uiTest").split():
            self.modules[name] = NativeModule(name)
        if self.files.find("serverinfo.py"):
            del self.modules["serverInfo"]
        engine, modules = self.engine, self.modules

        class WindowManager(NativeModule):
            def __getattr__(self, name):
                if name in native.Engine.CLASSES:
                    return lambda handler, layer="UI": engine.register(name, handler, layer)
                if name[:1].isupper() and name.upper() != name:
                    def call(window, *args):
                        method = getattr(window, name, None)
                        if method is None:
                            self.unknown.add(type(window).__name__ + "." + name)
                            return 0
                        return method(*args)
                    return call
                return super().__getattr__(name)

        modules["wndMgr"] = manager = WindowManager("wndMgr", dict(
            GetScreenWidth=lambda: engine.width, GetScreenHeight=lambda: engine.height,
            GetMousePosition=lambda: engine.mouse, GetAspect=lambda: engine.width / engine.height,
            Lock=lambda *_: None, Unlock=lambda *_: None, GetHyperlink=lambda: "", AttachIcon=lambda *_: None,
            DeattachIcon=lambda *_: None, SetAttachingFlag=lambda *_: None, SetMouseHandler=lambda *_: None,
            SetScreenSize=lambda *_: None, IsDisable=lambda window: window.enabled,
            SLOT_STYLE_NONE=0, SLOT_STYLE_PICK_UP=1, SLOT_STYLE_SELECT=2, RENDERING_MODE_MODULATE=native.MODULATE,
            TEXT_HORIZONTAL_ALIGN_LEFT=1, TEXT_HORIZONTAL_ALIGN_CENTER=2, TEXT_HORIZONTAL_ALIGN_RIGHT=3,
            TEXT_VERTICAL_ALIGN_TOP=0x10, TEXT_VERTICAL_ALIGN_CENTER=0x20, TEXT_VERTICAL_ALIGN_BOTTOM=0x30,
            HORIZONTAL_ALIGN_LEFT=0, HORIZONTAL_ALIGN_CENTER=1, HORIZONTAL_ALIGN_RIGHT=2,
            VERTICAL_ALIGN_TOP=0, VERTICAL_ALIGN_CENTER=1, VERTICAL_ALIGN_BOTTOM=2))
        manager.__dict__.update(GetWidth=lambda window: getattr(window, "GetWidth", window.GetWindowWidth)(),
                                GetHeight=lambda window: getattr(window, "GetHeight", window.GetWindowHeight)())

        modules["app"].__dict__.update(
            GetLocalePath=lambda: self.locale, GetLocaleServiceName=lambda: "EUROPE", GetLocaleName=lambda: "",
            GetDefaultCodePage=lambda: self.codepage, SetDefaultFontName=lambda *_: None, GetTime=lambda: 100.0,
            GetGlobalTime=lambda: 100000, GetGlobalTimeStamp=lambda: 1766000000, GetRandom=lambda low, high: low,
            GetCurrentClock=lambda: 0, IsPressed=lambda *_: False, IsExistFile=lambda name: bool(self.files.find(name)),
            BL_PARTY_UPDATE=0, Abort=self._abort, Exit=self._abort, GetImageInfo=lambda name: self._image_info(name),
            GetTextFileLoader=lambda *_: 0, IsEnableTestServerFlag=lambda: False, GetFileList=lambda *_: [],
            GetCursorPosition=lambda: engine.mouse, IsDevStage=lambda: False, IsWebPageMode=lambda: False,
            GetRenderFPS=lambda: 60, GetUpdateFPS=lambda: 60)
        engine.locale = self.locale

        canvas = lambda: engine.canvas
        def set_color(*color):
            engine.color = color[0] if len(color) == 1 else native.pack_color(*color)
        modules["grp"].__dict__.update(
            GenerateColor=native.pack_color, SetColor=set_color, SetInterfaceRenderState=lambda: None,
            RenderLine=lambda x, y, w, h: canvas().line(x, y, x + w, y + h, engine.color),
            RenderBox=lambda x, y, w, h: canvas().box(x, y, x + w, y + h, engine.color),
            RenderRoundBox=lambda x, y, w, h: canvas().box(x, y, x + w, y + h, engine.color),
            RenderBar=lambda x, y, w, h: canvas().fill(x, y, x + w, y + h, engine.color),
            RenderGradationBar=lambda x, y, w, h, a, b: canvas().gradation(x, y, x + w, y + h, a, b))

        class ImageHandle:
            def __init__(self, image):
                self.image, self.x, self.y, self.scale, self.color, self.rect, self.rotation = image, 0, 0, (1, 1), (1,) * 4, (0,) * 4, 0
        def handle_call(function):
            return lambda handle, *args: function(handle, *args) if isinstance(handle, ImageHandle) else None
        def set_values(name, count):
            def call(handle, *args):
                setattr(handle, name, args if count > 1 else args[0])
            return handle_call(call)
        def set_position(handle, x, y):
            handle.x, handle.y = x, y
        def render_image(handle):
            if handle.image:
                engine.canvas.image(handle.image, int(handle.x), int(handle.y), handle.scale, diffuse=handle.color, rotation=handle.rotation)
        modules["grpImage"].__dict__.update(
            Generate=lambda name: ImageHandle(engine.images.get(name)), GenerateExpanded=lambda name: ImageHandle(engine.images.get(name)),
            GenerateFromHandle=lambda image: ImageHandle(image), Render=handle_call(render_image), SetPosition=handle_call(set_position),
            SetScale=set_values("scale", 2), SetDiffuseColor=set_values("color", 4), SetRotation=set_values("rotation", 1),
            GetWidth=lambda handle: handle.image.width if handle.image else 0, GetHeight=lambda handle: handle.image.height if handle.image else 0)

        modules["grpText"].__dict__.update(GetSplitingTextLine=self._split_line)
        modules["dbg"].__dict__.update(
            TraceError=self.errors.append, LogBox=lambda text, *_: self.errors.append(text), Trace=lambda *_: None, Tracen=lambda *_: None)
        modules["ime"].__dict__.update(GetText=lambda *_: "", GetReading=lambda: "", GetCodePage=lambda: "")
        modules["textTail"].__dict__.update(GetPosition=lambda *_: (0, 0, 0))

    def _image_info(self, name):
        image = self.engine.images.get(name)
        return (1, image.width, image.height) if image else (0, 0, 0)

    def _abort(self, *args):
        raise RuntimeError("The client stops here: %r %s" % (args, "; ".join(map(str, self.errors[-3:]))))

    @staticmethod
    def _split_line(text, limit, line):
        """PythonGraphicTextModule: '|' starts a new line, and lines break at a space near the limit."""
        lines, current = [], ""
        for word in text.replace("|", " | ").split(" "):
            if word == "|" or (current and len(current) + 1 + len(word) > limit):
                lines.append(current)
                current = "" if word == "|" else word
            else:
                current = (current + " " + word).strip()
        lines.append(current)
        return lines[line] if line < len(lines) else (len(lines) if line < 0 else "")

    def start(self):
        """Loads the shared scripts, as system.py does."""
        sys.meta_path.insert(0, self)
        for name in ("exceptions", "__builtin__"):
            sys.modules.pop(name, None)
        self.item_data()
        # Errors must reach the user of this tool instead of closing the client.
        exception = types.ModuleType("exception")
        def abort(where):
            import traceback
            error = sys.exc_info()[1]
            text = "%s: %s" % (where, "".join(traceback.format_exception(error)) if error else "")
            self.errors.append(text)
            raise RuntimeError(text)
        exception.Abort, exception.GetExceptionString = abort, lambda *_: ""
        self.modules["exception"] = exception
        self._tolerate_missing_children(self.load("ui"))
        return self

    def _tolerate_missing_children(self, ui):
        """Some code asks for elements that the installed uiscript lacks: hand out a hidden button and take note."""
        def get_child(window, name):
            if name not in window.ElementDictionary:
                self.absent.add("%s.%s" % (type(window).__name__, name))
                button = ui.RadioButton()
                button.SetParent(window)
                window.ElementDictionary[name] = button
            return window.ElementDictionary[name]
        ui.ScriptWindow.GetChild = get_child

    # --- Items: item_list.txt has the icons, item_proto the names (see demo.py)

    def item_data(self):
        self.icons = {}
        for line in self.text(self.locale + "/item_list.txt").split("\n"):
            parts = line.split("\t")
            if len(parts) >= 3 and parts[0].isdigit():
                self.icons[int(parts[0])] = parts[2].strip()

    def icon(self, vnum):
        for candidate in (vnum, vnum // 10 * 10):
            if candidate in self.icons:
                image = self.engine.images.get(self.icons[candidate])
                if image:
                    return image
        return None

    def script_window(self, name):
        """Loads a uiscript file into an empty ScriptWindow."""
        ui = self.load("ui")
        window = ui.ScriptWindow()
        ui.PythonScriptLoader().LoadScriptFile(window, name)
        window.Show()
        return window
