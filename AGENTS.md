# Rules for this fork

This branch (`vigermain`) is Viger's own line of ReMoM. It is not sent as pull requests to Jim Balcomb's repo, and his original agent rules do not apply here.

## Working on the code
- The game code may be changed freely. It does not have to match the disassembly.
- Keep changes minimal: edit the line in place. Do not comment out the old code and add a replacement below it; git has the history.
- Do not write `/* CLAUDE */`, `REBUG` or `BEGIN` / `END` markers. Leave the existing ones alone.
- Do not comment on simple code. Comment only when the reason is not clear from the code, and keep it to one short line.
- Match the style of the surrounding code: Allman braces, `lower_snake_case` variables, `Proper_Snake_Case` functions, `UPPER_SNAKE_CASE` macros.

Example, fixing `magic_realm = Random(5);`

Wrong:

```c
// magic_realm = Random(5);
/* CLAUDE */ magic_realm = (Random(5) - 1);  /* Random(5) is 1..5, sbr_* is 0..4 */
```

Right:

```c
magic_realm = Random(5) - 1;
```

## New art
- New graphics go into `assets/REMOMART.LBX` with `tools/remomart.py`; the source PNGs are in `art/remomart/`. Do not edit the original LBX files.

## Terms used in the existing comments
- Dasm: the disassembly of the original game (IDA Pro 5.5)
- DNE: Does Not Exist (in the original)
- NIU: Not In Use
- OGBUG: a bug of the original game
- REBUG: a fixed reconstruction error
- OG-MoM: the original Master of Magic (1994)
- DeMoM: the windowless game used for tests (`src/DeMoM.c`), driven by `.hms` scenarios or `.RMR` replays
