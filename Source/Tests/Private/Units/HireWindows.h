// What the tests of the windows for hiring and for summoning heroes share.

#ifndef TESTS_HIRE_WINDOWS_H
#define TESTS_HIRE_WINDOWS_H

#include <cstdint>
#include <string>

#include "Support/OldGame.h"

namespace HireWindows
{

constexpr int16_t Person = 0;
constexpr FInput Hire{0, 270, 168};
constexpr FInput Reject{0, 270, 187};
constexpr FInput Enter{13};       // the window for the name only shows its picture again, and Esc after it closes the window

// The third turn of a new world
void StartWorld();
// The units from this slot on, and the names of all heroes of the person
std::string DescribeNewUnits(int FirstSlot);

} // namespace HireWindows

#endif // TESTS_HIRE_WINDOWS_H
