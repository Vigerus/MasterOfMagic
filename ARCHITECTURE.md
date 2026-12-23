# Magic: architecture

The target, and the rules on the way there. It is being worked out in rounds of questions; this file holds what has been decided. No code changes until all rounds are done. Status of the project: [PLAN.md](PLAN.md).

| Round | Topic | State |
|---|---|---|
| 1 | Session and turns | decided |
| 2 | Data and contexts | open |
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
