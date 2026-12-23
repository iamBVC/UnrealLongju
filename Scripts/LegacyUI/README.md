# Original interface renderer

Draws the windows of the original client to PNG files, without the client. It runs the client's own Python 2 scripts
(`ui.py`, `uiscript/*.py`, `uiinventory.py`, ...) over a software copy of its window engine, and reads its own `.sub`, `.dds`
and `.tga` files. The pictures are the reference for the Unreal widgets.

```powershell
python Scripts/LegacyUI/render.py --dump D:/Giochi/Metin2/Development/Dumps/my_dump
```

| Option | Meaning |
| --- | --- |
| `--dump` / `MT2_CLIENT_DUMP` | unpacked client: `ui.py`, `uiscript/`, `locale/`, `ymir work/` |
| `character inventory ...` | only these scenes (default: all) |
| `--scripts [names]` | the bare `uiscript` files instead of the scenes |
| `--dump-tree` | also writes type, position, size and text or image of every element (`.txt`) |
| `--background R,G,B` | opaque background; transparent when omitted |
| `--size 1024x768`, `--out Saved/LegacyUI`, `--item-names file` | screen size, output folder, `item_names.txt` |

- `engine.py`: windows, images, slots, fonts and drawing (`EterPythonLib`, `EterLib`).
- `host.py`: Python 2 to 3 conversion and the C++ modules the scripts import.
- `demo.py`: the example character, items, skills, quests and guild.
- `scenes.py`: opens the real window classes with that data.

Needs Windows (GDI draws the Tahoma text), Python 3.8-3.12 (`lib2to3`), `numpy` and `Pillow`. 3D views (character
selection, minimap terrain) are not drawn. The tool lists elements and texts that the scripts ask for and the client files lack.

## Unreal layouts

`unreal.py` measures the opened original windows and writes positions, atlas regions, colours and texts for the Widget
Blueprints. The commandlet applies them to the existing Blueprints in `Content/UI`; names used by C++ stay.

```powershell
python Scripts/LegacyUI/unreal.py
UnrealEditor-Cmd.exe UnrealLongju.uproject -run=MT2ApplyUILayout -Layout=<project>/Saved/LegacyUI/layout.json
```

- Names after `unreal.py` limit the work: `python Scripts/LegacyUI/unreal.py guild system`.
- `export.py` turns elements of the original into layout entries. Purely decorative ones are called `Legacy_...`.
- Elements that a layout does not list are removed from the canvases it describes. Change `unreal.py`, not only the Blueprint,
  or the next run undoes the change.
- `MT2GenerateUIBlueprints` writes the older layouts. Do not run it over these Blueprints.
- Shop, refinement, quest dialog, tooltips, private shop and dragon soul windows are built in C++ with `FMT2UIStyle`.
- Text uses the Tahoma of Windows (`C:/Windows/Fonts/tahoma.ttf`), which is not part of the project.
