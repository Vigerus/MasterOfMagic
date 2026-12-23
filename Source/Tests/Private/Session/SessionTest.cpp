#include <memory>

#include <gtest/gtest.h>

#include "ILairs.h"
#include "ISession.h"
#include "IWizards.h"

TEST(FSession, SavesAndLoadsEveryModule)
{
    const FUnitTypeTable UnitTypes;
    const FSpellTable Spells;

    const std::unique_ptr<ISession> Saved = CreateSession(UnitTypes, Spells, FGameSettings{2, 1, 1}, 12345);
    FWizard Merlin;
    Merlin.Name = "Merlin";
    Merlin.Gold = 150;
    Merlin.Retorts[ToIndex(ERetort::Archmage)] = true;
    const FWizardId First = Saved->GetWizards().Add(Merlin);

    FArchive Archive;
    Saved->Serialize(Archive);
    ASSERT_FALSE(Archive.HasError());

    const std::unique_ptr<ISession> Loaded = CreateSession(UnitTypes, Spells, FGameSettings(), 1);
    FArchive LoadArchive(Archive.GetData());
    Loaded->Serialize(LoadArchive);
    ASSERT_FALSE(LoadArchive.HasError());

    ASSERT_EQ(Loaded->GetWizards().GetAll(), std::vector<FWizardId>{First});
    EXPECT_EQ(Loaded->GetWizards().Get(First).Name, "Merlin");
    EXPECT_EQ(Loaded->GetWizards().Get(First).Gold, 150);
    EXPECT_TRUE(Loaded->GetWizards().Get(First).HasRetort(ERetort::Archmage));

    // The counter of the IDs is loaded, too.
    EXPECT_NE(Loaded->GetWizards().Add(Merlin), First);

    FArchive SecondArchive;
    Saved->Serialize(SecondArchive);
    EXPECT_EQ(Archive.GetData(), SecondArchive.GetData());
}


TEST(FSession, RefusesDamagedSaves)
{
    const FUnitTypeTable UnitTypes;
    const FSpellTable Spells;
    const std::unique_ptr<ISession> Saved = CreateSession(UnitTypes, Spells, FGameSettings(), 1);
    FArchive Archive;
    Saved->Serialize(Archive);

    std::vector<uint8_t> Data = Archive.GetData();
    Data.resize(Data.size() / 2);
    FArchive LoadArchive(Data);
    CreateSession(UnitTypes, Spells, FGameSettings(), 1)->Serialize(LoadArchive);
    EXPECT_TRUE(LoadArchive.HasError());
}
