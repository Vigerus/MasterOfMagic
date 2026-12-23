"""app.py — the map generator window: the map with its spots marked, and a legend with the settings."""
import random
import tkinter as tk
from tkinter import ttk

from .game_data import GameData
from .grid import ARCANUS, HEIGHT, MYRROR, WIDTH, index
from .world_view import MAP_HEIGHT, MAP_WIDTH, SQUARE_HEIGHT, SQUARE_WIDTH, WorldView
from .worldgen import LARGE, NEUTRAL_PLAYER, NORMAL, World
from .wizards import BANNER_NAMES

LEGEND_WIDTH = 236
MARGIN = 8

BACKGROUND = "#142c2c"
BUTTON = "#1c3a3a"
BUTTON_ACTIVE = "#3a7272"
TEXT = "#d8f0ec"
TITLE = "#f0d080"

SIZE_NAMES = ("Small", "Medium", "Large")
ABUNDANCE_NAMES = ("Weak", "Normal", "Powerful")
PLANE_NAMES = ("Arcanus", "Myrror")
LAIR_NAMES = ("Tower", "Chaos node", "Nature node", "Sorcery node", "Cave", "Dungeon", "Ancient temple", "Keep",
              "Monster lair", "Ruins", "Fallen temple")
MINERAL_NAMES = ("", "Iron", "Coal", "Silver", "Gold", "Gems", "Mithril", "Adamantium", "Quork", "Crysx")

CAPITAL, NEUTRAL_CITY, LAIR, NODE, TOWER = range(5)
MARKERS = (("Wizard capital", "#ffffff"), ("Neutral city", "#ffd030"), ("Lair / dungeon", "#ff5040"), ("Magic node", "#d070ff"),
           ("Tower of Wizardry", "#40e0ff"))
FIRST_WILD_LAIR = 4         # lair types below are towers and nodes


class MapGenerator:
    def __init__(self, window, root_dir, assets_dir, seed=None):
        self.window = window
        self.data = GameData(root_dir, assets_dir)
        self.view = WorldView(self.data)
        self.seed = self._new_seed() if seed is None else seed
        self.player_count = 5
        self.land_size = LARGE
        self.abundance = NORMAL
        self.plane = ARCANUS
        self.world = None
        self.image = None

        self._build_window()
        self._generate()

    @staticmethod
    def _new_seed():
        return random.randint(1, 0x7FFFFFFF)

    def _build_window(self):
        window = self.window
        window.title("Map Generator")
        window.configure(background=BACKGROUND)
        room_x = window.winfo_screenwidth() - 40
        room_y = window.winfo_screenheight() - 100
        frame_width, frame_height = LEGEND_WIDTH + 3 * MARGIN, 2 * MARGIN
        self.half_zoom = max(2, min(2 * (room_x - frame_width) // MAP_WIDTH, 2 * (room_y - frame_height) // MAP_HEIGHT))
        self.square_width = SQUARE_WIDTH * self.half_zoom // 2
        self.square_height = SQUARE_HEIGHT * self.half_zoom // 2
        map_width, map_height = WIDTH * self.square_width, HEIGHT * self.square_height
        width = min(room_x, map_width + frame_width)
        height = min(room_y, map_height + frame_height)
        window.geometry(f"{width}x{height}+10+10")

        legend = tk.Frame(window, background=BACKGROUND, width=LEGEND_WIDTH)
        legend.pack(side="right", fill="y", padx=MARGIN, pady=MARGIN)
        legend.pack_propagate(False)
        self._build_legend(legend)

        frame = tk.Frame(window, background=BACKGROUND)
        frame.pack(side="left", fill="both", expand=True, padx=(MARGIN, 0), pady=MARGIN)
        frame.rowconfigure(0, weight=1)
        frame.columnconfigure(0, weight=1)
        self.map = tk.Canvas(frame, background=BACKGROUND, highlightthickness=0, scrollregion=(0, 0, map_width, map_height))
        self.map.grid(row=0, column=0, sticky="nsew")
        across = ttk.Scrollbar(frame, orient="horizontal", command=self.map.xview)
        down = ttk.Scrollbar(frame, orient="vertical", command=self.map.yview)
        self.map.configure(xscrollcommand=across.set, yscrollcommand=down.set)

        def show_scrollbars(event):
            if event.width < map_width or event.height < map_height:
                across.grid(row=1, column=0, sticky="ew")
                down.grid(row=0, column=1, sticky="ns")
            else:
                across.grid_remove()
                down.grid_remove()

        frame.bind("<Configure>", show_scrollbars)
        self.map.bind("<Motion>", self._on_motion)
        self.map.bind("<Leave>", lambda _: self.info.configure(text=""))

    def _build_legend(self, legend):
        self._button(legend, self._on_generate).configure(text="Generate", font=("TkDefaultFont", 11, "bold"), foreground=TITLE)
        self.players_button = self._button(legend, self._on_players)
        self.size_button = self._button(legend, self._on_size)
        self.abundance_button = self._button(legend, self._on_abundance)
        self.plane_button = self._button(legend, self._on_plane)

        seed_row = tk.Frame(legend, background=BACKGROUND)
        seed_row.pack(fill="x", pady=(6, 10))
        tk.Label(seed_row, text="Seed", background=BACKGROUND, foreground=TEXT).pack(side="left")
        self.seed_text = tk.StringVar()
        seed_box = tk.Entry(seed_row, textvariable=self.seed_text, background=BUTTON, foreground=TEXT, insertbackground=TEXT,
                            relief="flat")
        seed_box.pack(side="right", fill="x", expand=True, padx=(8, 0), ipady=3)
        seed_box.bind("<Return>", self._on_seed)

        self.counts = []
        for name, color in MARKERS:
            row = tk.Frame(legend, background=BACKGROUND)
            row.pack(fill="x", pady=1)
            tk.Frame(row, background=BACKGROUND, highlightbackground=color, highlightthickness=2, width=18, height=16).pack(side="left")
            tk.Label(row, text=name, background=BACKGROUND, foreground=TEXT).pack(side="left", padx=6)
            count = tk.Label(row, background=BACKGROUND, foreground=TITLE)
            count.pack(side="right")
            self.counts.append(count)

        self.info = tk.Label(legend, background=BACKGROUND, foreground=TEXT, justify="left", anchor="nw",
                             wraplength=LEGEND_WIDTH - 4)
        self.info.pack(fill="both", expand=True, pady=(12, 0))

    @staticmethod
    def _button(parent, command):
        button = tk.Button(parent, command=command, background=BUTTON, foreground=TEXT, activebackground=BUTTON_ACTIVE,
                           activeforeground="white", relief="flat", cursor="hand2")
        button.pack(fill="x", pady=2, ipady=3)
        return button

    # --- settings ---

    def _on_generate(self):
        self.seed = self._new_seed()
        self._generate()

    def _on_seed(self, _event):
        try:
            self.seed = int(self.seed_text.get(), 0) & 0xFFFFFFFF
        except ValueError:
            pass
        self._generate()

    def _on_players(self):
        self.player_count = self.player_count + 1 if self.player_count < 5 else 2
        self._generate()

    def _on_size(self):
        self.land_size = (self.land_size + 1) % len(SIZE_NAMES)
        self._generate()

    def _on_abundance(self):
        self.abundance = (self.abundance + 1) % len(ABUNDANCE_NAMES)
        self._generate()

    def _on_plane(self):
        self.plane = MYRROR if self.plane == ARCANUS else ARCANUS
        self._show()

    # --- map ---

    def _generate(self):
        self.world = World(self.data, self.seed, self.land_size, self.abundance, self.player_count)
        self._show()

    def _show(self):
        self.players_button.configure(text=f"Players: {self.player_count}")
        self.size_button.configure(text=f"Size: {SIZE_NAMES[self.land_size]}")
        self.abundance_button.configure(text=f"Abundance: {ABUNDANCE_NAMES[self.abundance]}")
        self.plane_button.configure(text=f"Plane: {PLANE_NAMES[self.plane]}")
        self.seed_text.set(str(self.seed))

        image = tk.PhotoImage(data=self.view.draw(self.world, self.plane).to_ppm(), format="PPM")
        if self.half_zoom > 2:
            image = image.zoom(self.half_zoom // 2) if self.half_zoom % 2 == 0 else image.zoom(self.half_zoom).subsample(2)
        self.image = image
        self.map.delete("all")
        self.map.create_image(0, 0, image=self.image, anchor="nw")
        spots = self._spots()
        for kind, site in spots:
            x, y = site.wx * self.square_width, site.wy * self.square_height
            self.map.create_rectangle(x - 1, y - 1, x + self.square_width, y + self.square_height,
                                      outline=MARKERS[kind][1], width=2)
        for kind, label in enumerate(self.counts):
            label.configure(text=str(sum(spot_kind == kind for spot_kind, _ in spots)))
        self.info.configure(text="")

    def _spots(self):
        world = self.world
        spots = [(TOWER, tower) for tower in world.towers]
        spots += [(NODE, node) for node in world.nodes if node.wp == self.plane]
        spots += [(LAIR, lair) for lair in world.lairs if lair.wp == self.plane and lair.type >= FIRST_WILD_LAIR]
        spots += [(NEUTRAL_CITY if city.owner == NEUTRAL_PLAYER else CAPITAL, city) for city in world.cities
                  if city.wp == self.plane]
        return spots

    # --- the square under the mouse ---

    def _on_motion(self, event):
        wx = int(self.map.canvasx(event.x)) // self.square_width
        wy = int(self.map.canvasy(event.y)) // self.square_height
        inside = 0 <= wx < WIDTH and 0 <= wy < HEIGHT
        self.info.configure(text=self.describe(wx, wy) if inside else "")

    def describe(self, wx, wy):
        world = self.world
        square = index(wx, wy, self.plane)
        lines = [f"({wx}, {wy})  {world.kinds.name(world.terrain[square])}"]
        special = world.specials[square]
        if special & 0x0F:
            lines.append(MINERAL_NAMES[special & 0x0F])
        elif special:
            lines.append("Wild game" if special & 0x40 else "Nightshade")

        for city in world.cities:
            if (city.wx, city.wy, city.wp) == (wx, wy, self.plane):
                lines += ["", city.name, f"{self.data.race_names[city.race]}, population {city.population}"]
                if city.owner == NEUTRAL_PLAYER:
                    lines.append("Neutral city")
                else:
                    wizard = world.wizards[city.owner]
                    lines.append(f"Capital of {wizard.name} ({BANNER_NAMES[wizard.banner]})")
        for node in world.nodes:
            if (node.wx, node.wy, node.wp) == (wx, wy, self.plane):
                lines += ["", f"Node power {node.power}"]
        for lair in world.lairs:
            if (lair.wx, lair.wy, lair.wp) == (wx, wy, self.plane):
                lines += ["", LAIR_NAMES[lair.type]] + self._lair_lines(lair)
        return "\n".join(lines)

    def _lair_lines(self, lair):
        lines = [f"{count} x {self.data.units[unit].name}" for unit, count in lair.guards] or ["No guards"]
        treasure = [f"{lair.gold} gold"] if lair.gold else []
        treasure += [f"{lair.mana} mana"] if lair.mana else []
        treasure += [f"{len(lair.items)} item(s)"] if lair.items else []
        treasure += ["prisoner"] if lair.prisoner else []
        if lair.special:
            treasure.append(("", "common spell", "uncommon spell", "rare spell", "very rare spell", "spellbook",
                             "special ability")[lair.special])
        return lines + (["Treasure: " + ", ".join(treasure)] if treasure else [])
