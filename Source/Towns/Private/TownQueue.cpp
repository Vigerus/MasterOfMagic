#include "TownQueueRules.h"

#include <cassert>
#include <cstddef>
#include <utility>

namespace
{

bool EndsWithUnit(const std::vector<FProduct> & Queue)
{
    return (Queue.size() > 1) && (Queue[Queue.size() - 2].Kind == FProduct::EKind::Unit);
}


// Without a unit before it there is nothing to repeat.
void CorrectLast(std::vector<FProduct> & Queue)
{
    if((Queue.back().Kind == FProduct::EKind::Repeat) && !EndsWithUnit(Queue))
    {
        Queue.back() = FProduct{FProduct::EKind::TradeGoods};
    }
}


bool IsValidLast(const std::vector<FProduct> & Queue)
{
    switch(Queue.back().Kind)
    {
        case FProduct::EKind::TradeGoods:
        case FProduct::EKind::Housing:
            return true;
        case FProduct::EKind::Repeat:
            return EndsWithUnit(Queue);
        default:
            return false;
    }
}

} // namespace


bool CanFinish(const FProduct & Product)
{
    return (Product.Kind == FProduct::EKind::Building) || (Product.Kind == FProduct::EKind::Unit);
}


bool IsValidQueue(const std::vector<FProduct> & Queue, const FCanProduce & CanProduce)
{
    if(Queue.empty() || (Queue.size() > MaximumQueueLength) || !IsValidLast(Queue))
    {
        return false;
    }
    std::vector<FProduct> Before;
    for(size_t Index = 0; Index + 1 < Queue.size(); Index++)
    {
        if(!CanFinish(Queue[Index]) || !CanProduce(Queue[Index], Before))
        {
            return false;
        }
        Before.push_back(Queue[Index]);
    }
    return true;
}


std::vector<FProduct> MakeQueue(const FProduct & Product, bool bRepeatsUnits)
{
    const FProduct Housing{FProduct::EKind::Housing};
    switch(Product.Kind)
    {
        case FProduct::EKind::TradeGoods:
            return {Product};
        case FProduct::EKind::Building:
            return {Product, Housing};
        case FProduct::EKind::Unit:
            return {Product, bRepeatsUnits ? FProduct{FProduct::EKind::Repeat} : Housing};
        default:
            return {Housing};
    }
}


bool AddProduct(std::vector<FProduct> & Queue, const FProduct & Product)
{
    assert(!Queue.empty());
    if(Queue.size() >= MaximumQueueLength)
    {
        return false;
    }
    Queue.insert(Queue.end() - 1, Product);
    CorrectLast(Queue);
    return true;
}


void RemoveProduct(std::vector<FProduct> & Queue, size_t Index)
{
    if(Index + 1 < Queue.size())
    {
        Queue.erase(Queue.begin() + static_cast<std::ptrdiff_t>(Index));
        CorrectLast(Queue);
    }
}


void ChangeLast(std::vector<FProduct> & Queue)
{
    assert(!Queue.empty());
    FProduct Next{FProduct::EKind::TradeGoods};
    if(Queue.back().Kind == FProduct::EKind::TradeGoods)
    {
        Next.Kind = FProduct::EKind::Housing;
    }
    else if((Queue.back().Kind == FProduct::EKind::Housing) && EndsWithUnit(Queue))
    {
        Next.Kind = FProduct::EKind::Repeat;
    }
    Queue.back() = Next;
}


void RemoveFirst(std::vector<FProduct> & Queue)
{
    RemoveProduct(Queue, 0);
}


void RemoveFinished(std::vector<FProduct> & Queue)
{
    const bool bIsRepeated = (Queue.size() == 2) && (Queue.back().Kind == FProduct::EKind::Repeat);
    if(!bIsRepeated)
    {
        RemoveFirst(Queue);
    }
}


bool RemoveImpossible(std::vector<FProduct> & Queue, const FCanProduce & CanProduce)
{
    if(Queue.empty())
    {
        return false;
    }
    std::vector<FProduct> Possible;
    for(size_t Index = 0; Index + 1 < Queue.size(); Index++)
    {
        if(CanProduce(Queue[Index], Possible))
        {
            Possible.push_back(Queue[Index]);
        }
    }
    Possible.push_back(Queue.back());
    CorrectLast(Possible);

    const bool bHasChanged = (Possible.size() != Queue.size());
    Queue = std::move(Possible);
    return bHasChanged;
}
