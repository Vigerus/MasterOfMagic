# Headers only: nothing to build, listed so Visual Studio shows them.
file(GLOB DEFS_HEADERS CONFIGURE_DEPENDS Public/*.h)
add_library(Defs INTERFACE ${DEFS_HEADERS})
