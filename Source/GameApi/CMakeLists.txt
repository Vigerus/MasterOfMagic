# Headers only: nothing to build, listed so Visual Studio shows them.
file(GLOB GAMEAPI_HEADERS CONFIGURE_DEPENDS Public/*.h)
add_library(GameApi INTERFACE ${GAMEAPI_HEADERS})
