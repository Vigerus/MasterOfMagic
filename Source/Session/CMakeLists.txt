# One running game: owns all rules modules.
rules_module(Session)

set(created_modules ${RULES_MODULES})
list(REMOVE_ITEM created_modules Session)
target_link_libraries(Session PRIVATE ${created_modules} Core)
