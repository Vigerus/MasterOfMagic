#ifndef TESTS_HEROES_FAKES_H
#define TESTS_HEROES_FAKES_H

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "RandomGenerator.h"

namespace HeroFakes
{

// Gives the numbers of a test, in their order, and remembers what was asked for.
class FScriptedRandom final : public IRandom
{
public:
    void Expect(std::vector<int> InRolls)
    {
        Rolls = std::move(InRolls);
        Asked.clear();
    }

    int Roll(int Sides) override
    {
        Asked.push_back(Sides);
        if(Asked.size() > Rolls.size())
        {
            ADD_FAILURE() << "a number too many, 1 to " << Sides;
            // Different ones, so that no loop waits for ever
            return (static_cast<int>(Asked.size()) % Sides) + 1;
        }
        const int Rolled = Rolls[Asked.size() - 1];
        EXPECT_LE(Rolled, Sides);
        return std::min(Rolled, Sides);
    }

    bool IsUsedUp() const { return Asked.size() == Rolls.size(); }
    const std::vector<int> & GetAsked() const { return Asked; }

private:
    std::vector<int> Rolls;
    std::vector<int> Asked;     // the sides of each roll
};

} // namespace HeroFakes

#endif // TESTS_HEROES_FAKES_H
