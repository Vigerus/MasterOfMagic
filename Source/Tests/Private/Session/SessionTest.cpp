#include <memory>

#include <gtest/gtest.h>

#include "ILairs.h"
#include "ISession.h"
#include "IWizards.h"

TEST(FSession, SavesAndLoadsEveryModule)
{
    const FStaticData Data;

    const std::unique_ptr<ISession> Saved = CreateSession(Data, FGameSettings{2, 1, 1}, 12345);
    FWizard Merlin;
    Merlin.Name = "Merlin";
    Merlin.Gold = 150;
    Merlin.Perks.set(ToIndex(EMagePerk::Archmage));
    const FWizardId First = Saved->GetWizards().Add(Merlin);

    FArchive Archive;
    Saved->Serialize(Archive);
    ASSERT_FALSE(Archive.HasError());

    const std::unique_ptr<ISession> Loaded = CreateSession(Data, FGameSettings(), 1);
    FArchive LoadArchive(Archive.GetData());
    Loaded->Serialize(LoadArchive);
    ASSERT_FALSE(LoadArchive.HasError());

    ASSERT_EQ(Loaded->GetWizards().GetAll(), std::vector<FWizardId>{First});
    EXPECT_EQ(Loaded->GetWizards().Get(First).Name, "Merlin");
    EXPECT_EQ(Loaded->GetWizards().Get(First).Gold, 150);
    EXPECT_TRUE(Loaded->GetWizards().Get(First).HasPerk(EMagePerk::Archmage));

    // The counter of the IDs is loaded, too.
    EXPECT_NE(Loaded->GetWizards().Add(Merlin), First);

    FArchive SecondArchive;
    Saved->Serialize(SecondArchive);
    EXPECT_EQ(Archive.GetData(), SecondArchive.GetData());
}


TEST(FGameSettings, SavesAndLoadsEveryField)
{
    FGameSettings Saved{4, 3, 2, 5, 2};
    FArchive Archive;
    Archive.Block("Settings", 1, [&] { Archive << Saved; });

    FGameSettings Loaded;
    FArchive LoadArchive(Archive.GetData());
    LoadArchive.Block("Settings", 1, [&] { LoadArchive << Loaded; });
    ASSERT_FALSE(LoadArchive.HasError());
    EXPECT_EQ(Loaded.Difficulty, 4);
    EXPECT_EQ(Loaded.MagicPower, 3);
    EXPECT_EQ(Loaded.LandSize, 2);
    EXPECT_EQ(Loaded.PlayerCount, 5);
    EXPECT_EQ(Loaded.HumanCount, 2);
}


TEST(FSession, RefusesDamagedSaves)
{
    const FStaticData Data;
    const std::unique_ptr<ISession> Saved = CreateSession(Data, FGameSettings(), 1);
    FArchive Archive;
    Saved->Serialize(Archive);

    std::vector<uint8_t> Bytes = Archive.GetData();
    Bytes.resize(Bytes.size() / 2);
    FArchive LoadArchive(Bytes);
    CreateSession(Data, FGameSettings(), 1)->Serialize(LoadArchive);
    EXPECT_TRUE(LoadArchive.HasError());
}
