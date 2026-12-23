"""
mapgen — make and view a new game's world, exactly as the C code does. Nothing is saved.

    python3 -m tools.mapgen            (from the repo root)
    python3 tools/mapgen               (from anywhere, with the path)
    Mapgen.pyw                         (double-click on Windows)
"""
import argparse
import os
import sys
import traceback

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
if REPO_ROOT not in sys.path:
    sys.path.insert(0, REPO_ROOT)

from tools.mompedia.__main__ import _use_real_pixels


def main():
    parser = argparse.ArgumentParser(prog="mapgen", description="Make and view a new game's world.")
    parser.add_argument("--root", default=REPO_ROOT, help="ReMoM source tree to read the tables from")
    parser.add_argument("--assets", help="folder with the game's .LBX files (default: <root>/assets)")
    parser.add_argument("--seed", type=lambda text: int(text, 0), help="first world's seed (default: random)")
    args = parser.parse_args()

    import tkinter as tk
    from tkinter import messagebox

    from tools.mapgen.app import MapGenerator

    _use_real_pixels()
    window = tk.Tk()
    try:
        MapGenerator(window, args.root, args.assets or os.path.join(args.root, "assets"), args.seed)
    except Exception as error:
        traceback.print_exc()
        window.withdraw()
        messagebox.showerror("Map Generator", f"Could not make the map.\n\n{type(error).__name__}: {error}")
        return 1
    window.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
