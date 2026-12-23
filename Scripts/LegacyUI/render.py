"""Renders the interface of the original client to PNG files. See README.md."""

import argparse
import os
import sys
import traceback

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import host as legacy


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dump", default=os.environ.get("MT2_CLIENT_DUMP", ""), help="folder with ui.py, uiscript and 'ymir work'")
    parser.add_argument("--out", default="Saved/LegacyUI", help="output folder")
    parser.add_argument("--size", default="1024x768", help="screen size")
    parser.add_argument("--locale", default="locale/en")
    parser.add_argument("--background", help="R,G,B; transparent when omitted")
    parser.add_argument("--scripts", nargs="*", help="raw uiscript files (all when empty)")
    parser.add_argument("--item-names", help="item_names.txt of the server (item_proto is encrypted in the client)")
    parser.add_argument("--dump-tree", action="store_true", help="also write the place of every element")
    parser.add_argument("scenes", nargs="*", help="scene names from scenes.py (all when nothing is given)")
    options = parser.parse_args()
    if not options.dump:
        parser.error("--dump or MT2_CLIENT_DUMP is needed")
    width, height = map(int, options.size.split("x"))
    client = legacy.Host(options.dump, width, height, options.locale, os.path.join(options.out, "cache")).start()
    client.item_names = options.item_names
    background = tuple(map(int, options.background.split(","))) if options.background else None
    failures = 0

    def save(name, windows, crop=True):
        handles = [window.hWnd for window in windows]
        canvas = client.engine.render(handles)
        picture = canvas.picture(background)
        if crop:
            area = canvas.pixels[:, :, 3].any(axis=1).nonzero()[0], canvas.pixels[:, :, 3].any(axis=0).nonzero()[0]
            if len(area[0]):
                picture = picture.crop((int(area[1][0]), int(area[0][0]), int(area[1][-1]) + 1, int(area[0][-1]) + 1))
        path = os.path.join(options.out, name + ".png")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        picture.save(path)
        if options.dump_tree:
            with open(path[:-4] + ".txt", "w", encoding="utf-8") as file:
                for handle in handles:
                    tree(handle, file)
        print("%s %dx%d" % (name, *picture.size))

    def tree(window, file, depth=0):
        if window.shown:
            detail = getattr(window, "text", "") or getattr(getattr(window, "image", None), "name", "") or \
                (window.visuals["up"].name if getattr(window, "visuals", {}).get("up") else "")
            file.write("%s%s %s (%d,%d) %dx%d %s\n" % ("  " * depth, type(window).__name__, window.name, window.left, window.top,
                                                   window.GetWindowWidth(), window.GetWindowHeight(), detail))
            for child in window.children:
                tree(child, file, depth + 1)

    if options.scripts is not None:
        folder = os.path.join(options.dump, "uiscript")
        names = options.scripts or sorted(name[:-3] for name in os.listdir(folder) if name.lower().endswith(".py"))
        for name in names:
            try:
                save("scripts/" + name, [client.script_window("uiscript/" + name + ".py")])
            except Exception as error:
                failures += 1
                print("%s FAILED %s" % (name, str(error).strip().split("\n")[-1]))
    if options.scenes or options.scripts is None:
        import scenes
        for name in options.scenes or scenes.names():
            try:
                scenes.run(client, name, save)
            except Exception:
                failures += 1
                print("%s FAILED" % name)
                traceback.print_exc()
    missing = sorted(client.files.missing)
    if missing:
        print("Missing files:", len(missing), missing[:8])
    if client.absent:
        print("Missing elements and texts:", ", ".join(sorted(client.absent)))
    return failures


if __name__ == "__main__":
    sys.exit(main())
