# Battle

A battle from `FBattleSetup` to `FBattleResult`.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**The shape (agreed with Łukasz, 2026-12-25):**

- `UBattle` is one battle, on the server. Nobody else can change its state. Actions are its methods (`Attack`, `AttackWall`), and what happened comes as events (`TakeEvents()`) with the units as they are afterwards. The screen plays them, it is not called in between.
- `UBattleSubsystem` creates the battles and holds them.
- The rules are free functions in `Private`: `BattleValues` (what a unit can do), `DamageRules`, `AttackRules`. No interface.
- Units have an ID of their own in a battle (`FBattleUnitId`), because guards of lairs and summoned units are on no map.

| Part | State |
|---|---|
| Values, damage, attacks on units and walls | done, compared with the old code |
| Movement, turns, the end and the result, spells | to do, the headers are discussed first |
| The game uses it | not yet. All battles are fought by the old code, those in lairs through `UBattleSubsystem::FightMonsters` |

**Spells (asked for by Łukasz, 2026-12-25, not built yet):** both the wizard and a unit can cast. The target is a unit, a square or the whole battlefield. A unit casts instead of moving: it has no moves left afterwards, as in the original. It may walk before it casts. A wizard casts once per turn, for mana and casting skill. Built after turns and movement.

```cpp
using FSpellTarget = std::variant<std::monostate, FBattleUnitId, FBattleSquare>;     // monostate: the whole battlefield

EActionResult CastSpell(FWizardId Caster, ESpell Spell, FSpellTarget Target, int ExtraStrength = 0);
EActionResult CastSpell(FBattleUnitId Caster, ESpell Spell, FSpellTarget Target);
```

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

## The rules that are there

The data is in `BattleState.h`.

Not here: drawing, sounds, messages, `Strategic_Combat` and its helpers, the AI (`AITP_...`, `AI_...`, `CMBTAI`), spells other than their damage, vortices.

**Replaces**

| New | Old |
|---|---|
| `MakeUnit` | `COMBINIT.cpp`: `Load_Battle_Unit` with `Battle_Unit_Regular_Stats`, `Battle_Unit_Level_Stats`, `Battle_Unit_Hero_Skill_Stats`, `Battle_Unit_Item_Stats`, `Item_Powers_To_Unit_Enchantments`, `Item_Powers_To_Attack_Attributes`, `Apply_Enchantment_And_Mutation_Effects`, `Unit_Hit_Points`; `UnitView.cpp`: `Prod_Load_Battle_Unit` |
| `UpdateSides` | `Combat.cpp`: `Calc_Battlefield_Bonuses` |
| `RoundRules::Start` | `Combat.cpp`: `Begin_Combat_Turn` without vortices. Once per round, the old code does it twice at the start when a computer player defends. The mana the wizard loses is in `FBattleSide::ManaLost`. |
| `RoundRules::GetResult` | `Combat.cpp`: `Check_For_Winner`, and the limit of 50 rounds |
| `MovementRules::GetCosts`, `GetReachable`, `Move` | `Combat.cpp`: `Set_Movement_Cost_Map`, `Update_Move_Map_City_Area_Restrictions`, `Assign_Combat_Grids`, `Move_Battle_Unit` |
| `UpdateUnit` | `COMBINIT.cpp`: `Battle_Unit_Regular_Stats` and `Battle_Unit_Special_Stats` one after the other, with `Battle_Unit_Hit_Points` |
| `GetMoves` | `Combat.cpp`: `Battle_Unit_Moves2` |
| `GetResistance`, `RollResistance` | `Combat.cpp`: `Combat_Effective_Resistance`, `Combat_Resistance_Check` |
| `GetDefense` | `Combat.cpp`: `Battle_Unit_Defense_Special` |
| `RollSpell` | `Combat.cpp`: `Compute_Battle_Unit_Damage_From_Spell` |
| `Apply` | `Combat.cpp`: `Battle_Unit_Commit_Damage`, without `_combat_winner` and `Update_Sees_Illusions` |
| `Heal` | `Combat.cpp`: `Battle_Unit_Heal` |
| `GetShotObstacle` | `Combat.cpp`: `Check_Attack_Ranged` |
| `ChoosesToShoot`, `Pay`, `RollWallDamage`, `Attack`, `AttackWall` | `Combat.cpp`: `Battle_Unit_Attack`, without messages and pictures. `AttackWall` is the one with the defender 99 |
| `Roll` | `Combat.cpp`: `Battle_Unit_Attack_Target` with `Battle_Unit_Process_Attack`, `Battle_Unit_Attack_Immunities`, `Battle_Unit_Attack_Magic_Realm`, `Apply_Fear_Attack`, `Check_Wall_Of_Fire_Attack`, `Combat_Roll_Damage_Dealt`, `Combat_Roll_Damage_Blocked`. `resolve_for_real` is always 1 |

**Traps**

- The code in `//` comments next to these functions is an older version of the same function and is wrong. Only what is compiled counts.
- Order and number of the random numbers must stay the same, also for rolls whose result does not matter.
- `UpdateUnit` does not start from nothing. Race, abilities, immunities, move flags, `RangedType` and `WeaponBonus` keep what an earlier call gave them, also when the enchantment is gone. A unit without ammo gets its `Ranged` back, but not its `RangedType`.
- The old values are bytes: `mana_max` is unsigned and wraps after 255 with a strong hero, `Extra_Hits`, `hits` and the others are signed. Damage stops at 200 for each kind.
- The hits come from two functions that disagree: `MakeUnit` ignores Lion Heart from an item, `UpdateUnit` counts Crusade of the **controller** a second time.
- `UpdateSides` adds 3 to the defense of all defenders in a town, but in a tactical battle `UpdateUnit` always comes right after it and calculates the defense anew, so it is lost. It counts only in `Strategic_Combat`, which calls `Battle_Unit_Special_Stats` alone. Keep it where it is.
- `UpdateSides` replaces the Holy Bonus and so on, but light and darkness are only added, never removed. Holy Bonus goes into Resistance to All for wizards, not for the side without a wizard.
- `UpdateUnit` applies the mutations twice (Demon Skin gives 6), and the enchantments of the battle only when the unit does not have them from the map.
- Prayer and High Prayer must be 1, the others only not 0. Invisibility for all is written into the enchantments of the unit and stays.
- The hired hero of the controller in the same slot gives the moves from items (`FBattleSide::HeroItems`), not the hero's own. Endurance from an item is already in `ItemEnchantments`; the old code also reads an uninitialised flag, with a chance of 1 in 65,536. Leave that out and out of the comparison.
- `Roll`: with Haste the kind of the second shot depends on the ranged attack of the unit with index 3, whoever that is. With fewer units the old code reads leftover memory. Take no magic then, and leave it out of the comparison.
- `Roll`: a figure that steals life heals its unit at once (`Heal`), which calculates the values anew in the middle of the attack. The strength and chance to hit were read before and stay, `SpecialStrength` is read again.
- `Roll`: figures that fail against fear are those of the defender, but the attacker loses them. Blur looks at the immunity of the defender. After a dead figure the rest of the damage is **replaced** by a roll of the defense, not reduced. The next figure starts without rest.
- `Roll` for a shot that is not possible gives -5 of each kind of damage. A sum of 0 or less does nothing in `Apply`.
- The Wall of Fire can kill the attacker in the middle of `Roll`, so `Apply` is called there. After that nobody strikes, but the damage so far still counts.
- `AttackWall` pays differently: only heroes pay with mana, magic is over below 5 instead of 3, and the moves can become negative.
- After an attack on a unit the wall is only rolled for when the square has an intact one, and only for units of the attacker with Wall Crusher.
- `Pay` comes before `Apply`, and `Apply` for the defender comes before the attacker.
- A unit can start with damage above its hits, then it has 0 or fewer figures and is still active. Division by `Hits` must stay safe; report if it can be 0.
