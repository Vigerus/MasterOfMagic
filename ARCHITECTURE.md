# Magic: architecture

The target, and the rules on the way there. It is being worked out in rounds of questions; this file holds what has been decided. No code changes until all rounds are done. Status of the project: [PLAN.md](PLAN.md).

| Round | Topic | State |
|---|---|---|
| 1 | Session and turns | decided |
| 2 | Data and contexts | decided |
| 3 | Rules API: actions, events, random numbers, errors | open |
| 4 | UI and drawing | open |
| 5 | AI | open |
| 6 | Combat | open |
| 7 | Network, lobby, hotseat, saves | open |
| 8 | Modules, code style, rules for each module | open |
| 9 | The way there, step by step | open |

## Where we start (2026-12-23)

- About 3,500 changeable globals in Game and Engine. About 880, in all modules, are used by more than one file.
- About 1,440 functions in Game: 680 touch only game data, 250 mix game data with drawing or input, 170 only draw or read input.
- `HUMAN_PLAYER_IDX` is used about 1,030 times: player 0 is the human everywhere.
- The AI reads the whole world. It never checks what it has explored.
- Rules wait for the screen. `Lair_Combat` asks a question, waits for the click, runs the battle and shows the treasure in one function.

## 1. Session and turns

- A game is a **session**. The session owns the game and runs the rules.
- **Every mode goes through a session:** single player, hotseat and network. They differ only in where the session runs and who answers for each player. The UI never calls the rules directly.
- **Players take turns one by one**, in every mode, online too.
- **Rules never draw and never read input.** Game knows nothing about the UI.
- When the rules need an answer in the middle of an action ("do you wish to enter?"), they **ask the player whose decision it is and wait for the answer**. A person answers in the UI, the AI by its own logic, a remote player over the network. The rules do not know which.
- A server runs each session on its own thread, because the session waits.
- **A player gets only what that player may see.** The AI, the UI and the network use the same view. Nothing outside the rules can read the whole world.
- Features become classes, for example `LairSubsystem`.

## 2. Data and contexts

- **Each subsystem owns its data, privately.** `LairSubsystem` has a `std::vector<Lair>` that nobody else can write to. Others ask it or tell it through its interface (`ILairs`).
- A subsystem saves and loads its own data.
- The session owns the subsystems as `std::unique_ptr` and hands them out as interface references.
- **Dependencies come through the constructor:** `LairSubsystem(IUnits & units, IWizards & wizards, IRandom & random, ...)`. Methods take only their own arguments. The constructor shows everything the class depends on.
- There is no single context with everything in it. A class asks only for the interfaces it uses.
- **Objects have IDs of their own type that never change:** `UnitId`, `CityId`, `LairId`. They cannot be mixed up, can be saved and sent, and one that no longer exists is simply not found. No raw indexes or pointers between subsystems.
- **Questions go through an interface, news through delegates.**
  - `IPlayerDecisions` has every question the rules can ask, one object per player. The UI, the AI and the network each implement all of it, or the program does not compile.
  - Delegates have no return value and any number of listeners. They only tell what has happened.

```cpp
class LairSubsystem : public ILairs
{
public:
    LairSubsystem(IUnits & units, IWizards & wizards, IBattles & battles, IRandom & random);

    std::optional<LairId> FindAt(MapPosition position) const override;
    LairResult Enter(LairId lair, WizardId wizard, IPlayerDecisions & decisions) override;

    Delegate<const LairExplored &> OnExplored;

private:
    std::vector<Lair> lairs;
};
```

**Assumed, not asked** (say so if you disagree):

- Data that never changes during a game (unit types, spells, buildings, races) is loaded once, is `const` for everyone, and is passed in like any other dependency.

**To solve:** exploration is stored for one player only today, so there is nothing yet to build the views of the others from.
