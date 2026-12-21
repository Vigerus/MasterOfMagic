"""app.py — the Mompedia window: unit list, unit panel, ability descriptions."""
import tkinter as tk
from tkinter import ttk

from .lbx_art import Archives
from .unit_data import RANDOM_PICK_KINDS, SUPER_MARK, UnitDatabase
from .unit_panel import PANEL_WIDTH, UnitPanel

LIST_WIDTH = 310
INFO_WIDTH = 340
MARGIN = 12

BACKGROUND = "#142c2c"
LIST_BACKGROUND = "#1c3a3a"
SELECTED = "#3a7272"
TEXT = "#d8f0ec"
TITLE = "#f0d080"


class Mompedia:
    def __init__(self, window, root_dir, assets_dir):
        self.window = window
        archives = Archives(assets_dir)
        self.database = UnitDatabase(root_dir, archives)
        self.panel = UnitPanel(archives, self.database)
        self.panel_height = self.panel.max_height()
        self.unit = self.database.units[0]
        self.image = None
        self.zoom = 0
        self.thumbnails = [self._photo(self.panel.draw_figure(unit)) for unit in self.database.units]

        self._build_window()
        self._fill_list()

    @staticmethod
    def _photo(canvas, zoom=1):
        image = tk.PhotoImage(data=canvas.to_ppm(), format="PPM")
        return image.zoom(zoom) if zoom > 1 else image

    def _build_window(self):
        window = self.window
        window.title("Mompedia")
        window.configure(background=BACKGROUND)

        zoom = max(1, min(4, (window.winfo_screenheight() - 120) // self.panel_height))
        width = LIST_WIDTH + INFO_WIDTH + PANEL_WIDTH * zoom + 4 * MARGIN
        window.geometry(f"{width}x{self.panel_height * zoom + 2 * MARGIN}")
        window.minsize(LIST_WIDTH + INFO_WIDTH + PANEL_WIDTH + 4 * MARGIN, self.panel_height + 2 * MARGIN)

        style = ttk.Style(window)
        style.theme_use("clam")
        style.configure("Treeview", background=LIST_BACKGROUND, fieldbackground=LIST_BACKGROUND, foreground=TEXT,
                        rowheight=34, borderwidth=0)
        style.map("Treeview", background=[("selected", SELECTED)], foreground=[("selected", "white")])

        left = tk.Frame(window, background=BACKGROUND, width=LIST_WIDTH)
        left.pack(side="left", fill="y", padx=MARGIN, pady=MARGIN)
        left.pack_propagate(False)
        tk.Label(left, text="Search by name, race or ability", background=BACKGROUND, foreground=TEXT, anchor="w").pack(fill="x")
        self.search = tk.StringVar()
        self.search.trace_add("write", lambda *_: self._fill_list())
        self.search_box = tk.Entry(left, textvariable=self.search, background=LIST_BACKGROUND, foreground=TEXT,
                                   insertbackground=TEXT, relief="flat", font=("TkDefaultFont", 11))
        self.search_box.pack(fill="x", pady=(0, 6), ipady=5)
        scrollbar = ttk.Scrollbar(left)
        scrollbar.pack(side="right", fill="y")
        self.tree = ttk.Treeview(left, show="tree", selectmode="browse", yscrollcommand=scrollbar.set)
        self.tree.pack(side="left", fill="both", expand=True)
        scrollbar.configure(command=self.tree.yview)
        self.tree.bind("<<TreeviewSelect>>", self._on_select)

        self.info = tk.Text(window, width=1, wrap="word", background=BACKGROUND, foreground=TEXT, relief="flat",
                            highlightthickness=0, cursor="arrow", font=("TkDefaultFont", 10), spacing3=2)
        self.info.place(relx=1.0, x=-MARGIN, y=MARGIN, anchor="ne", width=INFO_WIDTH, relheight=1.0, height=-2 * MARGIN)
        self.info.tag_configure("title", foreground=TITLE, font=("TkDefaultFont", 11, "bold"), spacing1=8)

        self.view = tk.Canvas(window, background=BACKGROUND, highlightthickness=0)
        self.view.pack(side="left", fill="both", expand=True, pady=MARGIN, padx=(0, INFO_WIDTH + 2 * MARGIN))
        self.view.bind("<Configure>", self._on_resize)

        window.bind("<Control-f>", lambda _: self.search_box.focus_set())
        window.bind("<Escape>", lambda _: self.search.set(""))
        self.search_box.bind("<Down>", lambda _: self.tree.focus_set())

    def _label(self, unit):
        return f"{unit.hero_name} the {unit.name}" if unit.is_hero else unit.name

    def _matches(self, unit, group, words):
        abilities = " ".join(special.name for special in unit.specials)
        text = f"{self._label(unit)} {group} {abilities}".lower()
        return all(word in text for word in words)

    def _fill_list(self):
        """Groups follow the unit table: heroes, ships and siege, the races, then the realms."""
        words = self.search.get().lower().split()
        self.tree.delete(*self.tree.get_children())
        shown = []
        for unit in self.database.units:
            group = self.database.group_name(unit)
            if not self._matches(unit, group, words):
                continue
            if not self.tree.exists(group):
                self.tree.insert("", "end", iid=group, text=group, open=bool(words) or unit.is_hero)
            self.tree.insert(group, "end", iid=str(unit.index), text=" " + self._label(unit), image=self.thumbnails[unit.index])
            shown.append(unit)
        if shown:
            unit = self.unit if self.unit in shown else shown[0]
            self.tree.selection_set(str(unit.index))
            self.tree.focus(str(unit.index))
            self.tree.see(self.database.group_name(unit))
            self.tree.see(str(unit.index))

    def _on_select(self, _event):
        selection = self.tree.selection()
        if selection and selection[0].isdigit():
            self.unit = self.database.units[int(selection[0])]
            self._show_unit()

    def _on_resize(self, event):
        zoom = max(1, min(event.width // PANEL_WIDTH, event.height // self.panel_height))
        if zoom != self.zoom:
            self.zoom = zoom
            self._show_unit()

    def _show_unit(self):
        if self.zoom == 0:
            return
        self.image = self._photo(self.panel.draw(self.unit), self.zoom)
        self.view.delete("all")
        self.view.create_image(0, 0, anchor="nw", image=self.image)
        self._show_info()

    def _show_info(self):
        unit = self.unit
        self.info.configure(state="normal")
        self.info.delete("1.0", "end")
        if unit.is_hero:
            self._add_info("Hero", self._hero_note(unit))
        for special in unit.specials:
            self._add_info(special.name.replace(SUPER_MARK, "*"), self.database.help(special.help_index)[1])
        self.info.configure(state="disabled")

    def _add_info(self, title, text):
        self.info.insert("end", title + "\n", "title")
        self.info.insert("end", text + "\n")

    @staticmethod
    def _hero_note(unit):
        note = "Base stats at level 1, before ability bonuses."
        if unit.random_picks:
            plural = "s" if unit.random_picks > 1 else ""
            kind = RANDOM_PICK_KINDS[unit.random_pick_kind]
            note += f" Each new game adds {unit.random_picks} random {kind} pick{plural}."
        return note
