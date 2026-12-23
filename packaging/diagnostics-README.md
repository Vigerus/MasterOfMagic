# ReMoM — Linux diagnostics

This is **not** the game. It's a small toolkit for tracking down a graphics or crash
problem on your machine, so we can fix it. One program:

| Program | What it's for |
|---------|---------------|
| `ReMoM_diagnostic`  | The game, built to write **verbose logs** and readable crash traces (unoptimized, so a little slower — that's expected). |

You only need these if something's wrong with the normal download. When you're done, send
us the output (see the bottom).

## First: you need SDL3

If you don't have it:

```sh
sudo apt install libsdl3-0      # Debian 13+, Ubuntu 25.04+
```

(`ReMoM_diagnostic` also needs your Master of Magic v1.31 data files, same as the normal
game — see the main `PLAYING.md`.)

Make them executable if your download didn't keep the bit:

```sh
chmod +x ReMoM_diagnostic
```

## `ReMoM_diagnostic` — the verbose game build

Runs the game exactly like normal, but logs everything. Useful env knobs (set them before
the command, same line):

```sh
./ReMoM_diagnostic                                  # normal, verbose logging
SDL_RENDER_DRIVER=software ./ReMoM_diagnostic       # skip OpenGL (fixes many "won't start")
REMOM_SDL_LOG=1            ./ReMoM_diagnostic        # also capture SDL's own internal log
REMOM_DATA_DIR="/path/to/MoM" ./ReMoM_diagnostic    # point at your game data explicitly
```

Logs are written to (honoring `$XDG_STATE_HOME` if you've set it):

```
~/.local/state/ReMoM/
```

- `remom_log_current.txt` — this run's log (**the one we usually need**)
- `remom_log_previous.txt` — the run before it

Reproduce the problem, quit, then send `remom_log_current.txt`. If it crashed, the stack
trace (lines starting with `[stu-brak]`) is already in that log — just send the log.

## What to send us

1. **`~/.local/state/ReMoM/remom_log_current.txt`**.
2. What you did, and your distro + desktop (e.g. "Kubuntu 26.04, Wayland").

If you have Python 3, this bundles the logs + system info into one zip for you:

```sh
python3 collect_report.py      # writes remom_report_<timestamp>.zip
```

## Where to reach us

- Issues: https://github.com/jbalcomb/ReMoM/issues
- Discord: [#mom-reverse-engineering](https://discord.gg/kSNA8bE6Wt) on the "Master of Magic - Fans" server
