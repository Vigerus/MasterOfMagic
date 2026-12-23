
set(LIBMOM_SOURCES
    AdvsrScr.cpp
    AIBUILD.cpp
    AIDATA.cpp
    AIDUDES.cpp
    AIMOVE.cpp
    AISPELL.cpp
    ALLOC.cpp
    ArmyList.cpp
    CITYCALC.cpp
    CityList.cpp
    CITYSCAP.cpp
    CityQueue.cpp
    CityScr.cpp
    City_ovr55.cpp
    CMBMAGIC.cpp
    CMBTAI.cpp
    CMBTMVPT.cpp
    Combat.cpp
    COMBINIT.cpp
    CONQUEST.cpp
    CREDITS.cpp
    DIPLOMAC.cpp
    EVENTS.cpp
    Explore.cpp
    HIRE.cpp
    Init.cpp
    INITGAME.cpp
    Integrity_Check.cpp
    INTRO.cpp
    ItemMake.cpp
    Items.cpp
    ItemScrn.cpp
    ItemView.cpp
    Lair.cpp
    LOADER.cpp
    LoadScr.cpp
    LVLMAKE.cpp
    MagicScr.cpp
    MainMenu.cpp
    MainScr.cpp
    MainScr_Maps.cpp
    MAPGEN.cpp
    MGC_DATA.cpp
    MOM_SCR.cpp
    MovePath.cpp
    NewGame.cpp
    NEXTTURN.cpp
    Outpost.cpp
    OverSpel.cpp
    ProdScr.cpp
    RACETYPE.cpp
    REPORT.cpp
    Roads.cpp
    SBookScr.cpp
    SCastScr.cpp
    SCORE.cpp
    Settings.cpp
    SETTLE.cpp
    Spellbook.cpp
    Spells128.cpp
    Spells129.cpp
    Spells130.cpp
    Spells131.cpp
    Spells132.cpp
    Spells133.cpp
    Spells137.cpp
    SPLMASTR.cpp
    Surveyor.cpp
    Terrain.cpp
    UnitList.cpp
    UnitMove.cpp
    UnitStat.cpp
    UNITSTK.cpp
    UNITTYPE.cpp
    UnitView.cpp
    WIZVIEW.cpp
    WZD_o059.cpp
    WZD_o108.cpp
    WZD_o143.cpp
    WZD_o146.cpp
)
    
file(GLOB LIBMOM_HEADERS CONFIGURE_DEPENDS *.h)
add_library(momlib STATIC ${LIBMOM_SOURCES} ${LIBMOM_HEADERS})

target_link_libraries(momlib PUBLIC
    MOX
    STU
)
# momlib does not link Platform — see MoX/src/CMakeLists.txt for rationale.
# Public include of platform/include comes transitively through MOX.

target_include_directories(momlib PUBLIC
    ${PROJECT_SOURCE_DIR}/src
)
