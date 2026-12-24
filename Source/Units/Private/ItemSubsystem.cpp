#include "ItemSubsystem.h"

bool FitsSlot(int, int)
{
    return false;
}


std::unique_ptr<IItems> CreateItems(const FItemTables &, const FSpellTable &, IWizards &, IRandom &, FIdGenerator &)
{
    return std::make_unique<FItemSubsystem>();
}
