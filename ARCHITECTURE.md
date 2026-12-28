# Magic: architecture

The target, and the rules on the way there. Decided with Łukasz in nine rounds of questions on 2026-12-23, new UI and hotseat on 2026-12-24. What has been done so far is in [PLAN.md](PLAN.md). The rules of a single module are in the `CLAUDE.md` in its folder, `Source/<Module>`.

If something here turns out to be wrong in practice, ask first, then change this file together with the code.

1. [Session and turns](#1-session-and-turns)
2. [Data and contexts](#2-data-and-contexts)
3. [Rules API](#3-rules-api)
4. [UI and drawing](#4-ui-and-drawing)
5. [Combat](#5-combat)
6. [AI](#6-ai)
7. [Network, lobby, hotseat, saves](#7-network-lobby-hotseat-saves)
8. [Modules and style](#8-modules-and-style)
9. [The way there](#9-the-way-there)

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
- Features become classes, for example `FLairSubsystem`.

## 2. Data and contexts

- **Each subsystem owns its data, privately.** `FLairSubsystem` has a `std::vector<FLair>` that nobody else can write to. Others ask it or tell it through its public methods.
- **A subsystem saves and loads its data with one method that works both ways:** `void Serialize(FArchive & Archive)`. The archive knows whether it is reading or writing, so the two can never get out of step.
- The session owns the subsystems as `std::unique_ptr` and hands them out as references to the class. Whether a part needs an interface is decided for each one, by what makes the whole simpler (Łukasz, 2026-12-25).
- **Dependencies come through the constructor:** `FLairSubsystem(IUnits & Units, IWizards & Wizards, IRandom & Random, ...)`. Methods take only their own arguments. The constructor shows everything the class depends on.
- There is no single context with everything in it. A class asks only for the subsystems it uses.
- **Dependencies have one direction**, or the constructors could not be called: Wizards needs no other module, then Units, Towns, Diplomacy, Spells, Battle, World, each only from those before it. What a module needs from a later one it gets as numbers in a method.
- **Objects have IDs of their own type that never change:** `FUnitId`, `FCityId`, `FLairId`. They cannot be mixed up, can be saved and sent, and one that no longer exists is simply not found. No raw indexes or pointers between subsystems.
- An ID is a 32-bit number that counts up. Only the session's `FIdGenerator` gives them out, so there are no conflicts. The counter is saved with the game, and a number is never used again.
- **Questions are direct calls, news goes through delegates.**
  - `IDecisionMaker` has every question the rules can ask, one object per player. The UI, the AI and the network each implement all of it, or the program does not compile.
  - Delegates have no return value and any number of listeners. They only tell what has happened. The rules send all events into one of them, so the order is kept.

```cpp
class FLairSubsystem final : public ILairs
{
public:
    FLairSubsystem(IUnits & Units, UBattleSubsystem & Battles, IRandom & Random, FGameEvents & Events, ...);

    std::optional<FLairId> FindAt(FMapPosition Position) const override;
    ELairResult Enter(FLairId Lair, FWizardId Wizard, IDecisionMaker & Decisions) override;
    void Serialize(FArchive & Archive) override;

private:
    IUnits & Units;
    UBattleSubsystem & Battles;
    IRandom & Random;
    FGameEvents & Events;

    std::vector<FLair> Lairs;
};
```

**Assumed, not asked** (say so if you disagree):

- Data that never changes during a game (unit types, spells, buildings, races) is loaded once, is `const` for everyone, and is passed in like any other dependency.

**To solve:** exploration is stored for one player only today, so there is nothing yet to build the views of the others from.

## 3. Rules API

**Actions**

- A player acts by submitting a small action object: `Turn.Submit(FMoveUnits{Units, Target})`. The UI, the AI and the network all use the same ones.
- An action that moves units has a **list of unit IDs**, because a player can pick only some units of a stack. There is no stack object with its own ID; a stack is just the units on one square.
- The session checks every action itself, whoever sent it. It never trusts the sender.
- **Only the server changes the world** (Łukasz, 2026-12-25), also in single player and hotseat, where it runs in the same process. The client has a read-only copy of what its player may see.
- An action is a plain struct that both sides know (`FBuyProduct{Town, Product}`). There is no `Execute()` in it: the server has one function per action, `EActionResult Execute(const FBuyProduct &, FWizardId Player, FWorld &)`. So the client contains no rules.
- An action names what the player has seen, for example the product he buys. When it has changed in the meantime, the server refuses.
- `IGameServer` is an interface, because it has two implementations: `FLocalGameServer`, and `FRemoteGameServer` with the network. `Submit(Action)`, and `TakeUpdates()` for results and changes.
- There are two views, and they are separate types: `FWorldView` for the rules on the server, which see everything, and `FPlayerView` for the client, with only what this player may see. So client code that asks for something hidden does not compile.
- **Fog of war in `FPlayerView`** (Łukasz, 2026-12-25): terrain that was revealed once stays visible for ever. What changes on it, such as new constructions and the movement of others, is only updated where the player sees it now: within a fixed distance of his towns, and around his units. Elsewhere he keeps what he saw last. The server decides what is in sight and sends nothing else.
    - Units of others that go out of sight stay where the player saw them last.
    - Towns and units see as far as in the original (Łukasz, 2026-12-25; `Update_Scouted_And_Contacted`): a town 2 squares, with City Walls 3, with an Oracle 4, with Nature's Eye 5. The largest one counts. In the original a town with both Oracle and Nature's Eye sees only 4, that bug is not copied. A unit has its own sight, and 1 more while it patrols.
    - Spells that reveal the map, such as Nature's Awareness, lift the fog completely as long as their upkeep is paid.
- An update holds the whole object that has changed, for example the town, and only what this player may see. Single fields come later, if they are needed at all.
- The UI must be able to wait for the answer. It comes in screen by screen, the town window first.
- Actions are plain C++ structs in GameApi. **Protobuf stays inside the Network module**, which translates between messages and actions. Game, UI and AI never include a Protobuf header.

**Events**

- After each change the rules send an event with everything needed to show it: who, from where, to where, the result.
- **The rules do not wait for the screen.** The UI puts events in a queue and plays them at its own speed. It can speed them up or skip them.
- Before the UI shows a question from the rules, it plays the events that came before it.
- A player only gets events they are allowed to see.

**Threads**

- On a player's own computer the session runs on the same thread as the UI. When the rules ask something, the UI runs its loop until there is an answer.
- On a server each session has its own thread. Subsystems do not know about threads and share nothing between sessions.

**Random numbers**

- One generator per session, saved with the game. Only the rules use it. Anything random in the UI has its own.

**Errors**

- No exceptions. An action returns a result with a reason (`NotEnoughGold`, `NotYourTurn`) that the UI can show.
- A bug is not a result: assert in Debug, log and refuse in Release.

**Protobuf**

- Version 3.21.9 from `F:\progs\libs\protobuf-3.21.9`, with its path in a props file, as for SDL3.
- It is from the last line that builds without the Abseil library. It gets no more security fixes, which matters for a server open to the internet. As it stays inside Network, it can be replaced later without touching anything else.

## 4. UI and drawing

**The rule above all others: the game looks exactly like the original.** The code inside is modern, the pixel art UI is not modified.

- The picture is always 320x200. It is scaled up by whole numbers, with black borders where it does not fit. No screen shows more on a bigger monitor.
- New features that need new buttons or windows are put together from the original art.
- Such pieces are **not stored as finished pictures in an LBX file. They are generated at the start of the game from the original blocks.** This replaces the pictures in `REMOMART.LBX`.
- How it is checked: a screen that is moved to the new code must give the same picture as before, pixel by pixel.

**Structure**

- The UI is its own module, separate from Game. It knows the player's view, the events and the actions, never the subsystems.
- **A new widget system:** buttons, lists, panels, scroll bars and text as reusable classes, with the positions and art of the original.
- One class per screen (`FCityScreen`, `FSpellbookScreen`), built from widgets.
- **A stack of screens and one main loop.** A question box is a screen on top of the others. When the rules ask something, the UI opens that screen and runs the loop until it is closed.
- Drawing (Engine) knows nothing about the game: pictures, fonts, palettes, shapes.
- The game is in English only. Texts may stay in the UI code. The rules still send facts, not sentences.
- The positions and pictures of a screen's widgets are in the C++ class of the screen, not in data files.

**New screens and windows** (decided on 2026-12-24)

- A screen or window the original never had is **first drawn as a 320x200 mock-up from original blocks**. Nobody writes code for it before Łukasz has approved the picture.
- The widgets are proven first on one simple existing screen, **Load/Save**, compared with the original pixel by pixel. New screens come after that.
- UI work starts when Units, Towns and the first part of Battle are connected (changed on 2026-12-24). One UI agent does it: first the widgets, then Load/Save. It counts towards the three agents at a time.
- Old screens with their own loops and new screens live side by side until all are converted.

## 5. Combat

**A battle is an object of its own: setup in, result out.** It needs no UI and touches nothing else in the game.

- `FBattleSetup` has everything that decides the fight: the units on both sides with their full state, the place, walls, enchantments, and the skill and mana of both wizards.
- `FBattleResult` has who won, the losses, damage, experience, mana spent, and what is destroyed. The session applies it to the world afterwards. The battle itself changes no wizard, city or unit of the world.
- Each side is played by an `IBattlePlayer`: a person, an AI or a remote player.
- A battle has its own random number generator, so the same setup and seed always give the same result.
- What it is used for besides playing:
  - the chance to win: run the same battle many times with different seeds and count
  - the AI weighing an attack
  - tests

**One set of combat rules**

- An auto-resolved battle is the tactical battle with an AI on both sides and no UI. The separate quick formula (`Strategic_Combat`) goes away.

**Who plays**

- Before each battle every human in it chooses: fight or auto. This also goes for someone attacked during another player's turn.
- If at least one of them fights, the battle is played, and the standard battle AI plays for anyone who chose auto.
- The other players wait until the battle is over.

**Chance to win**

- It is calculated only from what the player can see. The setup is built from the player's view, unknown parts are estimated. The AI has to follow the same rule.
- One standard battle AI plays both sides, so the number never reveals who the opponent is.

## 6. AI

- The AI is its own module. It has any number of implementations of one interface, `IAiPlayer`, and each is complete and independent.
- The interface covers the whole game: `InitGame`, `TakeTurn`, `InitBattle`, `TakeBattleTurn`, answers to every question the rules can ask, and saving and loading its own data.
- **An AI plays by the same rules as a person:** it gets the player's view and submits actions. It cannot reach the subsystems.
- **Easy, Medium, Hard and Impossible are different AIs, not bonuses.** They get no extra gold, food, mana or knowledge.
- **The AI is chosen for each computer player.** The strength of monsters, lairs and events is a separate setting for the world, the same for everyone.
- **New AIs see only the view of their player** (Łukasz, 2026-12-29), and that includes what the player saw last where nobody of his looks now, the same as for people. Only the original AI may see everything, see below. What an AI wants to remember beyond that, and its plans, are saved as a block of their own that only that AI understands.
- **Personality and objective** (Ruthless, Militarist and so on) are given to every AI as traits, and it has to follow them. Difficulty decides how well an AI plays, personality how it behaves.

**The original AI**

- All its decision code moves from Game to the AI module and stays selectable, for each of the original difficulty levels.
- It may see everything, through special methods in the interface and the implementation. These are marked `[[deprecated]]`. No new code may use them. Every compiler warning about them is one thing left to remove, and in the end they go, together with the original AI or the parts that need them.
- It also keeps its bonuses to food, production, gold and mana at higher levels. They are deprecated in the same way and go with it. No other AI gets any.

## 7. Network, lobby, hotseat, saves

**Not now:** the server, the connection, the lobby and any client for them. Hotseat is the furthest goal at the moment. What follows about them is the plan for later: the interfaces must not prevent it, but nothing is built for it.

**Server**

- One separate program without a game window. It has a lobby and any number of games at once, each session on its own thread. It is not built into the game.
- The server has all AI implementations and runs the computer players.
- **The host** is the player who creates a game in the lobby. The host sets the options and decides for each slot: open for a person, or which AI.
- The server is the only one with the whole world. A client gets its player's view and events, and sends actions and answers.

**Connection**

- TCP with Protobuf messages. The Network module only moves and translates messages; it decides nothing about the game.
- Client and server must be the same version, otherwise joining is refused with a clear message.
- **A player is known by name only.** There is no password, so it is meant for people who trust each other. A name is unique within a game, and a seat can only be taken while its player is not connected.
- When a player loses the connection, the game waits (Łukasz, 2026-12-25): one minute for them to come back, then the host is asked whether to drop them. No: another minute. Yes: an AI plays for them and also answers the open question. They get their seat back whenever they return, and an open question is sent again.
- **When the host is lost,** the same minute to come back comes first. Then another person in the game becomes the host. When no person is left, the server saves the game and ends the session, and it can be continued from that save later.
- The minute is a setting in the text file `Magic.ini`, as `reconnect_seconds` in a section `[Network]`, 60 when it is missing. The server reads its own file.
- A lost connection is not always reported by TCP, for example when a cable is pulled. So both sides send a sign of life every few seconds, and silence counts as lost.
- Later the computer players get the same offers as people, the merchant too, and their AI decides about each. Until then they get what the original gives them: mercenaries and heroes, but no items.

**Hotseat** (decided on 2026-12-24)

- One session on one computer, one UI. When the turn goes to another person, the UI gets that player's view and answers for them.
- **Setup:** a new setting "Players" on the options screen of New Game, no slot screen. "Opponents" keeps its meaning, everyone except the first player. "Players" says how many of all wizards are people, from 1 to Opponents + 1. The rest are AI.
- People create their wizards one after another in the original screens, with the hand-over screen in between.
- **The hand-over screen** comes before another person sees anything, so nobody sees another's map: portrait and name of the next wizard in original art on a dark background, click to go on.
- What happened to a player since their last turn is shown at the start of their turn, as messages in the original message window, one after another. Moves are not replayed.
- **A person who is attacked outside their turn leads their own side**, also when an AI attacks: hand-over, then fight or auto, then back to the player whose turn it is.
- **Battle between two people:** one hand-over at the start, then they alternate at the same screen. The battle bar shows whose turn it is.
- **Diplomacy between people:** the offer is made in the original diplomacy screen and answered as a question at the start of the other person's turn. So Diplomacy has to store and save offers.

**Assumed, not asked** (say so if you disagree):

- A defeated person gets the original defeat screen, and the others play on.
- Loading a hotseat game starts with the hand-over screen.
- The slots of the lobby (see Server) belong to the network and are on hold.

**Saves**

- Own binary format: a header, then one block per subsystem with a name and a version. Each subsystem handles only its own, in its `Serialize`.
- A subsystem that changes its data raises its version and keeps reading the older ones: `if(Archive.Version() >= 2) { Archive << Lair.Name; }`.
- Single player and hotseat save on the player's computer, online games on the server. The format is the same.
- AI players have a block each, see AI.

**The multiplayer version in ReMoM** (branch `multiplayer`) sends the whole world and renumbers players so that everyone is player 0. That was needed because of the globals and is not carried over. Its message layer (`MP_Net`) and the test player (`tools/mp_bot.py`) are worth reusing.

## 8. Modules and style

```
          Magic (game)                 MagicServer
         /      |     \                /    |    \
    GameUI   Network   AI         Network   AI   Session
        \       |      /                           |
         \      |     /          World  Pathfinding  Units  Towns
          \     |    /           Wizards  Spells  Battle  Diplomacy
           \    |   /                              |
            GameApi  <-----------------------------+
```

| Module | What it is | May use |
|---|---|---|
| Defs | enums and constants | nothing |
| Core | log, crash reports, ini, `FArchive`, `TDelegate`, random numbers | nothing |
| Platform | window, input, video and audio on SDL3 | Core |
| Engine | pictures, fonts, palettes, sound, LBX files | Core, Platform |
| GameApi | everything the outside sees: IDs, view, actions, events, questions, battle setup and result | Defs, Core |
| World | map, terrain, nodes, lairs, towers, roads, what each player has explored | the rules group |
| Pathfinding | paths on the map and in battle | the rules group |
| Units | units, heroes, items | the rules group |
| Towns | towns, buildings, production, population | the rules group |
| Wizards | gold, mana, power, fame, retorts, known spells | the rules group |
| Spells | research, casting, effects outside battle, overland enchantments | the rules group |
| Battle | a battle from setup to result | the rules group |
| Diplomacy | relations, treaties, trades | the rules group |
| Session | owns all of the above, runs the turns, builds the views, saves | the rules group |
| AI | computer players | GameApi, Defs, Core |
| GameUI | screens, widgets, playing events | GameApi, Engine, Platform, Defs, Core |
| Network | connection, messages, Protobuf | GameApi, Defs, Core |
| Magic | the program players start | all but the rules group; of that only Session |
| MagicServer | the server | Session, AI, Network, Core |
| Tests | all tests | everything |
| Game | the old code. Gets smaller with every step until it is gone | everything, no new code |

**The rules group** (World to Session) may use Defs, Core, GameApi and the `Public` headers of each other.

- A rules module shows its class in `Public` (`BattleSubsystem.h`), without an interface when there is only one implementation (Łukasz, 2026-12-25). The older modules still have an interface and a function that creates it (`ILairs.h`, `CreateLairs`); they are changed one by one, with him.
- **AI, GameUI and Network never get the rules modules in their include paths.** CMake decides that through `USES`, so a rule broken here does not compile.
- An arrow is never turned around by "just one include". If something is missing, it belongs in GameApi.

**Who owns what**

```cpp
int MOM_main(const FStartOptions & Options)    // from the command line
{
    FGameInstance Game(Options);        // Engine, static data: once per program
    return Game.Run();                  // the screens; starting a game creates an FSession
}

class FSession                          // one game
{
    std::unique_ptr<IRandom>  Random;
    std::unique_ptr<IWizards> Wizards;
    std::unique_ptr<ILairs>   Lairs;
    // ...
    std::vector<std::unique_ptr<IPlayer>> Players;  // person, AI or remote
};
```

- One `FGameInstance` per program, one `FSession` per game. Neither can be reached through a global.

**Style for new and converted code**

- Unreal naming: `F` for classes and structs, `I` for interfaces, `E` for enums, `T` for templates, `b` for booleans. Everything in PascalCase, variables and members too: `LairCount`, `bIsCleared`. No `m_`.
- Unreal naming only, not its library: STL containers, `std::unique_ptr`, `std::optional`, `std::string`.
- `enum class` always. IDs, positions and amounts have types of their own where they could be mixed up.
- `const` wherever possible. A method that only reads is `const`.
- Ownership only through `std::unique_ptr`. A reference is used, never owned. No `new`, no `malloc`, no raw owning pointers.
- No globals and no singletons. The log is the only exception.
- No exceptions, see Errors.
- Braces, spaces and comments as in [CLAUDE.md](CLAUDE.md).
- Old code gets this style when it is converted, not before.

**Tests** are in the Tests module and use GoogleTest. Every converted subsystem gets tests in the same step.

## 9. The way there

Decided on 2026-12-23: agents build the new modules on the branch `modules`. If that does not work out, the branch is dropped and the steps below are done one by one. `main` can be played all the time.

**Changed on 2026-12-24: one agent at a time.** Until then up to three module agents worked in parallel, and only the architect connected their modules. The modules came faster than they could be connected. Now nothing runs in parallel, and **no new module starts before Units, Towns and the first part of Battle are connected and the old functions they replace are gone.**

**The architect**

1. Agrees on each class header with Łukasz, decides about the order of the work, and writes one small task after the other. The list is in `PLAN.md`.
2. Cuts the tasks so that each takes **at most about 30 to 40 minutes** and **ends with something connected or removed**.
3. Reviews the result: reads the diff, runs the checks again, and merges the branch into `modules`. Only the architect does that.
4. Asks Łukasz when a decision changes how the game plays or looks, or goes against this document.

**The agent**

1. Gets one task and does only that. Works on a branch `task/<name>` in a clone of its own.
2. May change Game, the bridge, `Public` headers and CMake files **as far as the task says**. If it needs more, it stops and asks.
3. Commits at least every 10 minutes. Every commit compiles.
4. Uses the old code as the reference: the same input and the same random numbers must give the same result, original bugs included. Bugs found are reported, not fixed.
5. Reads its own diff before every commit. The compiler and the recorded games do not see everything, for example what only happens in a window.
6. Runs the tactical battles after everything that is connected.
7. Finishes with a short report: what is done, what is missing, which old functions are gone, bugs found.

Łukasz gets a status every 10 minutes. After each merge, `modules` is built with Visual Studio on his PC (`/W4 /WX`) and the tests run there, too. Each task is also checked with AddressSanitizer.

**When to stop:** a module cannot be connected without rewriting its callers, or without data that is kept twice and can differ. Then the agent stops, `modules` stays as it was, and the report says so plainly.

**Rules for every step**

1. After every commit the game compiles on Windows, starts and can be played.
2. **Move first, change later.** A move keeps the behaviour, bugs included. Fixes are commits of their own, and are asked about first.
3. **Old and new live side by side.** When a subsystem takes over its data, the old global stays as a deprecated window onto it, until nobody uses it.
4. No new code in Game except what connects it to a new module, no new globals, no new use of a deprecated function.
5. Small steps. If a step cannot be finished in a few commits, it is split.
6. After each step, `PLAN.md` says what is done and what was learned.

**How a step proves that nothing broke**

- **Recorded games:** a save, a random seed and N turns must give exactly the same world as before.
- **Screens:** the same picture as before, pixel by pixel.
- **Pure moves and renames:** the compiled code stays the same, or every difference is explained.

**Converting one subsystem** (the recipe, tried out with lairs)

1. Collect the functions of the feature in a namespace (`LairUtils`), still with the old globals.
2. Split every function that mixes rules with drawing or input: the rule, the question, the window.
3. Show Łukasz the header of the class and agree on it. Then create the class, with an interface only when that makes the whole simpler. It takes over the data; the old global becomes a deprecated window onto it. Its fields get a type that passes every write on to the module (`TOldWizardField`), so the old code does not have to be changed, and nothing is kept twice that could differ.
4. Replace questions with `IDecisionMaker` and pictures with events.
5. Add `Serialize` and tests.
6. Move the remaining users from the global to the class, file by file.
7. Remove the global. Update the module's `CLAUDE.md`.

**Steps**

| # | Step | Done when |
|---|---|---|
| 0 | **Enum names:** `ERace`, `EBuilding`, `ESpell`, `EUnitType`, `ERetort`, `ECityEnchantment`, `EOverlandEnchantment` | the compiled code is identical |
| 1 | **Safety net:** the Tests module, recorded games, comparing screens. GoogleTest is in `F:\progs\libs`, with its path in a props file, as for SDL3 | a deliberate mistake is found by a test |
| 2 | **Foundation:** `FArchive`, `TDelegate`, ID types and random numbers in Core; GameApi with the first question and event; `FGameInstance` and an empty `FSession` created by `MOM_main` | the game runs through them and behaves the same |
| 3 | **Pilot: lairs**, from the data to the window, following the recipe | `_LAIRS` is gone, lairs are tested, no UI call is left in them |
| 4 | **Look back:** what of this document did not work? Correct it before going on | Łukasz agrees with the changes |
| 5 | **Clean base:** Core and Engine no longer include Game; data that never changes is `const` and passed in | CMake no longer gives them the Game folder |
| 6 | **Anyone can be a person:** remove the about 1,030 uses of `HUMAN_PLAYER_IDX` as "the player at the screen"; exploration stored for every wizard | a recorded game with the person as player 2 works |
| 7 | **Owners:** Wizards, World, Units, Towns, Spells, Diplomacy take over their data, one at a time | their globals are gone |
| 8 | **Session:** turns one by one, `FPlayerView`, actions. The main screen plays through them. A new save format, with one block for whatever is still old | single player goes only through the session |
| 9 | **First goal: hotseat**, as in part 7: "Players" in the new game options, the hand-over screen, messages at the start of a turn, people leading their own side when attacked, battles and diplomacy between people. New screens only after their picture is approved | two people can play a whole game on one computer |
| 10 | **Battle:** setup in, result out, no UI needed. The quick formula goes. Chance to win | 1,000 battles run in a test, and players see a percentage |
| 11 | **AI module:** the original AI moves out of Game, with its deprecated methods; the interface; AI per player | Game has no AI code, and a second, simple AI can be selected |
| 12 | **UI:** starts when Units, Towns and the first part of Battle are connected: the widgets, then Load/Save as the first screen. In the end all screens as classes with widgets; art put together at the start instead of `REMOMART.LBX` | no drawing or input outside GameUI and Engine |
| 13 | **Network** (not now)**:** messages, `MagicServer`, lobby, reconnecting | a game over the internet with people and AI |
| 14 | **New AIs**, one per level, playing fair | the original AI, its bonuses and the deprecated methods are gone |

The order of 10 to 14 can change. Hotseat before network is fixed: network needs everything hotseat does.

**The biggest risks**

- **Step 6** touches the most code and is hard to split. Every use of `HUMAN_PLAYER_IDX` means one of three things: the person at the screen, the player whose turn it is, or really player 0. Each has to be read.
- **Speed of battles without UI.** 1,000 battles have to finish in the time a player is willing to wait. Not measured yet.
- **The limited view** may need information the old code never kept apart. The lair pilot shows some of it, exploration the rest.
