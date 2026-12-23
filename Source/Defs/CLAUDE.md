# Defs

Enums and constants shared by all modules. Headers only.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**May use:** Nothing.

## Rules

- No functions except `ToIndex()`, no variables, no includes of other modules.
- One enum per header, with the values that are saved or in LBX files written out.
- A constant that only one module needs stays in that module.
