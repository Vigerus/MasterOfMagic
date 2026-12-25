# Battle

A battle from `FBattleSetup` to `FBattleResult`.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

The module is built in parts, because the old code for it is the largest of all.

| Part | What | State |
|---|---|---|
| 1 | `IBattleRules`: the values of a unit, damage, attacks | interface complete, `FBattleRules` is a skeleton. **The task below** |
| 2 | Movement, turns, spells in battle, the battlefield | not prepared |
| 3 | `FBattleSetup`, `FBattleResult`, `IBattlePlayer`, and real battles in `UBattleSubsystem` | `UBattleSubsystem` is a plain class with a public header, no interface. For now it only passes the fight against the guards of a lair to the old code (`OldGameBridge::FightGuards`) |

**May use:** The rules group. That is Defs, Core, GameApi and the `Public` headers of World, Pathfinding, Units, Towns, Wizards, Spells, Battle, Diplomacy and Session.

## Rules

- **Runs without a UI and changes nothing outside itself.** The session applies the result.
- Everything it needs is in the setup. It never asks another module about the current world.
- Same setup and same seed, same result.
- Each side is an `IBattlePlayer`.
- Can run thousands of times: no file access, no waiting, as little allocating as possible.
- One set of rules. No separate formula for quick battles.
- The setup for a chance to win is built from a player's view, never from the real world.
- No drawing, no input, no waiting for anything except an answer from `IPlayerDecisions`.
- `Public` has plain data and the header of `UBattleSubsystem`. Helper classes are in `Private`.
- Data is private. It is saved and loaded with `Serialize(FArchive &)`, which works both ways.

## Comes from the old code

`Combat` (rules), `COMBINIT`, `CMBMAGIC` (rules), combat parts of `Spells131` and `Spells133`. `CMBTAI` goes to AI.

## Task: part 1, the rules

`FBattleRules`, all of `IBattleRules.h`. The data is in `BattleState.h`.
**Working on it:** write only in `Source/Battle/Private` and `Source/Tests/Private/Battle`. Something is missing in `Public`, GameApi, CMake or the bridge? Ask the architect, do not work around it. How to compare with the old code is in [Tests](../Tests/CLAUDE.md). `FOldBattle` in `Tests/Private/Support` is an old battle without a screen, `OldGameBridge::ReadBattle()` reads it. Fakes are in a namespace of their own (`BattleFakes`). Bugs of the original are kept, noted in one short comment `// Original bug: ...`, and reported. The old code marks most of them with `OGBUG`; check each one in the code before you believe it.

Not here: drawing, sounds, messages, `Strategic_Combat` and its helpers, the AI (`AITP_...`, `AI_...`, `CMBTAI`), spells other than their damage, who has won, moving.

**Replaces**

| New | Old |
|---|---|
| `MakeUnit` | `COMBINIT.cpp`: `Load_Battle_Unit` with `Battle_Unit_Regular_Stats`, `Battle_Unit_Level_Stats`, `Battle_Unit_Hero_Skill_Stats`, `Battle_Unit_Item_Stats`, `Item_Powers_To_Unit_Enchantments`, `Item_Powers_To_Attack_Attributes`, `Apply_Enchantment_And_Mutation_Effects`, `Unit_Hit_Points`; `UnitView.cpp`: `Prod_Load_Battle_Unit` |
| `UpdateSides` | `Combat.cpp`: `Calc_Battlefield_Bonuses` |
| `UpdateValues` | `COMBINIT.cpp`: `Battle_Unit_Regular_Stats` and `Battle_Unit_Special_Stats` one after the other, with `Battle_Unit_Hit_Points` |
| `GetMoves` | `Combat.cpp`: `Battle_Unit_Moves2` |
| `GetResistance`, `RollResistance` | `Combat.cpp`: `Combat_Effective_Resistance`, `Combat_Resistance_Check` |
| `GetDefense` | `Combat.cpp`: `Battle_Unit_Defense_Special` |
| `RollSpellDamage` | `Combat.cpp`: `Compute_Battle_Unit_Damage_From_Spell` |
| `ApplyDamage` | `Combat.cpp`: `Battle_Unit_Commit_Damage`, without `_combat_winner` and `Update_Sees_Illusions` |
| `Heal` | `Combat.cpp`: `Battle_Unit_Heal` |
| `GetShotObstacle` | `Combat.cpp`: `Check_Attack_Ranged` |
| `ChoosesToShoot`, `PayForAttack`, `RollWallDamage`, `Attack`, `AttackWall` | `Combat.cpp`: `Battle_Unit_Attack`, without messages and pictures. `AttackWall` is the one with the defender 99 |
| `RollAttack` | `Combat.cpp`: `Battle_Unit_Attack_Target` with `Battle_Unit_Process_Attack`, `Battle_Unit_Attack_Immunities`, `Battle_Unit_Attack_Magic_Realm`, `Apply_Fear_Attack`, `Check_Wall_Of_Fire_Attack`, `Combat_Roll_Damage_Dealt`, `Combat_Roll_Damage_Blocked`. `resolve_for_real` is always 1 |

**Traps**

- The code in `//` comments next to these functions is an older version of the same function and is wrong. Only what is compiled counts.
- Order and number of the random numbers must stay the same, also for rolls whose result does not matter.
- `UpdateValues` does not start from nothing. Race, abilities, immunities, move flags, `RangedType` and `WeaponBonus` keep what an earlier call gave them, also when the enchantment is gone. A unit without ammo gets its `Ranged` back, but not its `RangedType`.
- The old values are bytes: `mana_max` is unsigned and wraps after 255 with a strong hero, `Extra_Hits`, `hits` and the others are signed. Damage stops at 200 for each kind.
- The hits come from two functions that disagree: `MakeUnit` ignores Lion Heart from an item, `UpdateValues` counts Crusade of the **controller** a second time.
- `UpdateSides` adds 3 to the defense of all defenders in a town, but in a tactical battle `UpdateValues` always comes right after it and calculates the defense anew, so it is lost. It counts only in `Strategic_Combat`, which calls `Battle_Unit_Special_Stats` alone. Keep it where it is.
- `UpdateSides` replaces the Holy Bonus and so on, but light and darkness are only added, never removed. Holy Bonus goes into Resistance to All for wizards, not for the side without a wizard.
- `UpdateValues` applies the mutations twice (Demon Skin gives 6), and the enchantments of the battle only when the unit does not have them from the map.
- Prayer and High Prayer must be 1, the others only not 0. Invisibility for all is written into the enchantments of the unit and stays.
- The hired hero of the controller in the same slot gives the moves from items (`FBattleSide::HeroItems`), not the hero's own. Endurance from an item is already in `ItemEnchantments`; the old code also reads an uninitialised flag, with a chance of 1 in 65,536. Leave that out and out of the comparison.
- `RollAttack`: with Haste the kind of the second shot depends on the ranged attack of the unit with index 3, whoever that is. With fewer units the old code reads leftover memory. Take no magic then, and leave it out of the comparison.
- `RollAttack`: a figure that steals life heals its unit at once (`Heal`), which calculates the values anew in the middle of the attack. The strength and chance to hit were read before and stay, `SpecialStrength` is read again.
- `RollAttack`: figures that fail against fear are those of the defender, but the attacker loses them. Blur looks at the immunity of the defender. After a dead figure the rest of the damage is **replaced** by a roll of the defense, not reduced. The next figure starts without rest.
- `RollAttack` for a shot that is not possible gives -5 of each kind of damage. A sum of 0 or less does nothing in `ApplyDamage`.
- The Wall of Fire can kill the attacker in the middle of `RollAttack`, so `ApplyDamage` is called there. After that nobody strikes, but the damage so far still counts.
- `AttackWall` pays differently: only heroes pay with mana, magic is over below 5 instead of 3, and the moves can become negative.
- After an attack on a unit the wall is only rolled for when the square has an intact one, and only for units of the attacker with Wall Crusher.
- `PayForAttack` comes before `ApplyDamage`, and `ApplyDamage` for the defender comes before the attacker.
- A unit can start with damage above its hits, then it has 0 or fewer figures and is still active. Division by `Hits` must stay safe; report if it can be 0.

**Tests**

- Unit tests with fakes for every rule: each enchantment, item power, hero ability, level, mutation, effect of a spell, enchantment of a side, special attack and immunity.
- `MakeUnit` against the old code for all unit types, all levels, all weapons, and 10,000 random combinations of enchantments, mutations, items and hero abilities.
- `UpdateSides`, `UpdateValues` and `GetMoves` on random battles, also several times in a row with something taken away in between, because the values keep things.
- All random functions with the same seed: the same results, the same battle afterwards (`ReadBattle()` of the old one equals the state) and the same state of the generator. 100,000 attacks with random units, enchantments, walls and distances, and each special attack often enough: count and assert it.
- Deliberate mistakes: change at least 40 places in a copy, one after the other; a test must find each.

**Done when** all of that passes with gcc and clang, without warnings, and the report says which old functions can go and who still uses them, what the old callers still need that is not in `IBattleRules`, how long a million attacks take, and which bugs were found.
