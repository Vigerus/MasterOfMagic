# The rules, the computer players and the screens.
# GameApi and the rules modules are only for OldGameBridge, which connects them.
magic_module(Game USES Defs Core Platform Engine GameApi ${RULES_MODULES})
