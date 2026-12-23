# Platform

Window, keyboard, mouse, video and audio on SDL3.

The whole picture is in [ARCHITECTURE.md](../../ARCHITECTURE.md). These are the rules for this module.

**Not converted yet.** The rules describe the target; the code here still breaks some of them. First comes up in step 5.

**May use:** Core.

## Rules

- The only module that includes SDL headers.
- Shows a 320x200 picture scaled by whole numbers, with black borders.
- Knows nothing about LBX files or the game.
