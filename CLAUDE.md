# Magic

- Read `PLAN.md` first: what the plan is, what is done and what is next. Update it when that changes.
- Read `ARCHITECTURE.md` before any change to the structure, and the `CLAUDE.md` in the folder of the module you work in. New and converted code follows them; old code is only changed when it is converted.
- New code uses Unreal naming with STL containers: `F` for structs (`FLair`), `U` for classes (`UBattleSubsystem`), `I` for interfaces, `E` for enums (`ELairType`), `bIsCleared`, `LairCount`. Many older classes still have an `F`.
- When a decision is uncertain, ask the user before doing it.
- When a request might cause a conflict (for example a rename that leaves two files with the same name), stop and grill the user about it first, before changing anything.
- Modules are in `Source/<Module>`: headers that other modules may include in `Public`, `.cpp` files and all other headers in `Private`. Include by file name only (`#include "WorldDefs.h"`), so header names must be unique, also among Windows headers.
- Shared defines and enums go to `Source/Defs/Public`.
- Keep changes minimal: edit the line in place. Do not comment out the old code and add a replacement below it; git has the history.
- **Discuss before building.** For each feature: show Łukasz the class header, explain it, say what is wrong with it, ask, and only then write the code. Agents do not decide the shape of a class or an interface.
- **What counts is the design as a whole:** neat modern C++, code that works, that a person reads easily, and that is easy to extend. An interface for every class is bloat, and so is a workaround only to avoid an interface. So usually a plain class, an interface where it makes the whole simpler, and no rule applied by the letter. When it is not clear, ask Łukasz. Never a name in the plural for an interface or a class. A type that encapsulates an array, where one is needed, ends in `Array` or `Collection`.
- **Few and broad tests.** A test covers a feature as the game uses it (start a game for two, load it, go on), not each method by itself, when nothing calls it out of that context. A fixed bug in the rules of the game (combat, towns, magic) keeps a test of its own. For screens and loading only when Łukasz asks for it.
- Data is given out as a view (`std::span<const FHero>`), changes are verbs of the game (`Hire`, `Kill`), never a `Set` of the whole record.
- Do not write `/* CLAUDE */` markers, including `BEGIN` / `END` blocks.
- Do not comment on simple code. Comment only when the reason is not clear from the code, and keep it to one short line.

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
