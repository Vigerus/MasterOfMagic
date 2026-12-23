// Relations between wizards

#ifndef DEFS_DIPLOMACY_DEFS_H
#define DEFS_DIPLOMACY_DEFS_H

enum e_PLAYER_CONTACT_STAGE
{
    pcs_Unmet = 0,
    pcs_Greeted = 1,
    pcs_Established = 2
};

enum e_TREATY_TYPE
{
    NO_TREATY = 0,    /* "neutral state" */
    WIZARD_PACT = 1,  /*  */
    ALLIANCE = 2,     /*  */
    WAR = 3,          /*  */
    FINAL_WAR = 4     /*  */
};

#endif // DEFS_DIPLOMACY_DEFS_H
