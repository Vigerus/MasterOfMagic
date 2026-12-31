// Test version of hotseat: several people on one computer, one after another. Players 0 to _person_count - 1 are people.
//
// The old code knows one person. HUMAN_PLAYER_IDX is the one at the screen, who changes with the turn, and also while the turn is calculated.
// Everything that exists once and belongs to that person is swapped when the seat changes. FPlayerView will replace that.

#ifndef GAME_HOTSEAT_H
#define GAME_HOTSEAT_H

#include <cstdint>
#include <string>

class UTownMemory;
class UUnitMemory;

// All take their first turn. The world must be there.
void Start_Hotseat(int16_t person_count);

void Take_Seat(int16_t player_idx);

// For the time it exists. Does nothing for players that are no people.
class FSeatGuard
{
public:
    explicit FSeatGuard(int player_idx);
    ~FSeatGuard();
    FSeatGuard(const FSeatGuard &) = delete;
    FSeatGuard & operator=(const FSeatGuard &) = delete;

private:
    int16_t previous_seat;
};

// The person at the screen has ended the turn. True: the next one plays now. False: all people have played.
bool Pass_Seat_To_Next_Person();
// After the turn was calculated
void Start_Turn_Of_First_Person();

// With several people nothing is shown to them while the turn is calculated. Each one gets the report after the own popup.
bool Gets_Report_Later(int player_idx);
void Expect_Reports();
// Now, or with the report
void Tell_Person(const std::string & text);

// Black screen, wizard, whose turn it is, OK
void Hand_Over_Popup(int16_t player_idx);

// The person at the screen
UTownMemory & Get_Town_Memory();
UUnitMemory & Get_Unit_Memory();

// What the save game has no room for, behind its end: the people, and what each one knows. After Save_SAVE_GAM() and Load_SAVE_GAM().
void Save_People(int16_t save_gam_idx);
void Load_People(int16_t save_gam_idx);
// After the modules have taken over the loaded game
void Connect_Loaded_People();

#endif // GAME_HOTSEAT_H
