"""
Mompedia — browse every Master of Magic unit and hero.

    python3 -m tools.mompedia          (from the repo root)
    python3 tools/mompedia             (from anywhere, with the path)
    Mompedia.pyw                       (double-click on Windows)
"""
import argparse
import os
import sys
import traceback

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
if REPO_ROOT not in sys.path:
    sys.path.insert(0, REPO_ROOT)


def _use_real_pixels():
    """Stops Windows from blurring the window on a scaled display."""
    if sys.platform == "win32":
        import ctypes
        try:
            ctypes.windll.shcore.SetProcessDpiAwareness(1)
        except (AttributeError, OSError):
            pass


def main():
    parser = argparse.ArgumentParser(prog="mompedia", description="Browse every Master of Magic unit and hero.")
    parser.add_argument("--root", default=REPO_ROOT, help="ReMoM source tree to read the unit tables from")
    parser.add_argument("--assets", help="folder with the game's .LBX files (default: <root>/assets)")
    args = parser.parse_args()

    import tkinter as tk
    from tkinter import messagebox

    from tools.mompedia.app import Mompedia

    _use_real_pixels()
    window = tk.Tk()
    try:
        Mompedia(window, args.root, args.assets or os.path.join(args.root, "assets"))
    except Exception as error:
        traceback.print_exc()
        window.withdraw()
        messagebox.showerror("Mompedia", f"Could not load the game data.\n\n{type(error).__name__}: {error}")
        return 1
    window.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
