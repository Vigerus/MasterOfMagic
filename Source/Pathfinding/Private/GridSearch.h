#ifndef PATHFINDING_GRID_SEARCH_H
#define PATHFINDING_GRID_SEARCH_H

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

// From a square to one of its neighbours.
struct FGridStep
{
    int X = 0;
    int Y = 0;
    int ExtraCost = 0;
};

// What a search found in a row.
enum class EGridWayChange
{
    None,
    Cheaper,    // the same way got cheaper
    OtherWay    // a square is now entered from another neighbour
};

// One bit per column of a row.
using FGridColumns = uint64_t;

constexpr int MaxGridNeighbours = 8;

// The neighbours of a square, which depend only on its column.
struct FGridNeighbours
{
    std::array<size_t, MaxGridNeighbours> Offsets{};    // from the square one row above, so they are never negative
    std::array<int, MaxGridNeighbours> ExtraCosts{};
    size_t Count = 0;
    FGridColumns Columns = 0;                           // the columns they are in, and the one of the square
};

template<typename FRules>
constexpr std::array<FGridNeighbours, FRules::Width> MakeGridNeighbours()
{
    std::array<FGridNeighbours, FRules::Width> Result{};
    for(int Column = 0; Column < FRules::Width; Column++)
    {
        FGridNeighbours & Neighbours = Result[static_cast<size_t>(Column)];
        for(const FGridStep & Step : FRules::Steps)
        {
            int NeighbourColumn = Column + Step.X;
            if constexpr(FRules::bWrapsAround)
            {
                NeighbourColumn = (NeighbourColumn + FRules::Width) % FRules::Width;
            }
            if((NeighbourColumn >= 0) && (NeighbourColumn < FRules::Width))
            {
                Neighbours.Offsets[Neighbours.Count] = static_cast<size_t>(((Step.Y + 1) * FRules::Width) + NeighbourColumn - Column);
                Neighbours.ExtraCosts[Neighbours.Count] = Step.ExtraCost;
                Neighbours.Count++;
                Neighbours.Columns |= FGridColumns{1} << NeighbourColumn;
            }
        }
    }
    return Result;
}

// Finds the cheapest ways from one square to all others, row by row. Whoever uses it decides which rows are searched, and how often.
//
// Many ways cost the same, and the order of the search decides which one is taken. So it must stay as in the original: the squares of a row
// from left to right, their neighbours in the order of FRules::Steps, and only a cheaper way replaces another.
//
// FRules has Width, Height, bWrapsAround (from left to right) and the eight Steps.
template<typename FRules>
class TGridSearch
{
public:
    static constexpr int Width = FRules::Width;
    static constexpr int Height = FRules::Height;
    static constexpr size_t Size = static_cast<size_t>(Width) * static_cast<size_t>(Height);
    static constexpr uint8_t Impassable = 255;

    using FCosts = std::array<uint8_t, Size>;

    // Keeps a reference to the costs.
    TGridSearch(const FCosts & InCosts, size_t Start)
        : Costs(InCosts)
    {
        TotalCosts.fill(Unreached);
        Previous.fill(NoSquare);
        FindPassableSquares();

        TotalCosts[Start + Margin] = 0;
        MarkNeighbours(Start / Width, Start % Width);
    }

    bool HasPassableSquare(int Row) const { return Passable[static_cast<size_t>(Row)] != 0; }

    // Looks for a cheaper way to the squares of a row, from their neighbours.
    EGridWayChange SearchRow(int RowNumber)
    {
        const size_t Row = static_cast<size_t>(RowNumber);
        FGridColumns & RowPending = Pending[Row + 1];
        EGridWayChange Change = EGridWayChange::None;

        // A change can add squares further right, which still belong to this search, or further left, which wait for the next one.
        FGridColumns Columns = RowPending & Passable[Row];
        while(Columns != 0)
        {
            const size_t Column = static_cast<size_t>(std::countr_zero(Columns));
            const FGridColumns UpToColumn = (FGridColumns{2} << Column) - 1;
            RowPending &= ~(FGridColumns{1} << Column);

            const EGridWayChange SquareChange = SearchSquare(Row, Column);
            if(SquareChange != EGridWayChange::None)
            {
                MarkNeighbours(Row, Column);
                Change = std::max(Change, SquareChange);
            }
            Columns = RowPending & Passable[Row] & ~UpToColumn;
        }
        return Change;
    }

    // False for the start.
    bool HasWayTo(size_t Square) const { return Previous[Square] != NoSquare; }

    // Only for a square that has a way, or the start.
    int GetTotalCost(size_t Square) const { return TotalCosts[Square + Margin]; }

    // The way to a square, without the start. MakeStep turns the index of a square into a step of the path.
    template<typename FPathStep, typename FMakeStep>
    std::vector<FPathStep> CollectPath(size_t Target, FMakeStep MakeStep) const
    {
        std::vector<FPathStep> Path(CountSteps(Target));
        size_t Square = Target;
        for(auto Step = Path.rbegin(); Step != Path.rend(); ++Step)
        {
            *Step = MakeStep(Square);
            Square = static_cast<size_t>(Previous[Square]);
        }
        return Path;
    }

private:
    static constexpr uint8_t Unreached = 255;
    static constexpr int16_t NoSquare = -1;
    static constexpr size_t Margin = FRules::Width;     // an unreached row above and below the grid, so no square needs a check

    static_assert(Width < 64);
    static constexpr std::array<FGridNeighbours, FRules::Width> NeighboursOfColumn = MakeGridNeighbours<FRules>();

    void FindPassableSquares()
    {
        for(size_t Row = 0; Row < Passable.size(); Row++)
        {
            for(size_t Column = 0; Column < Margin; Column++)
            {
                Passable[Row] |= static_cast<FGridColumns>(Costs[(Row * Margin) + Column] != Impassable) << Column;
            }
        }
    }

    EGridWayChange SearchSquare(size_t Row, size_t Column)
    {
        const FGridNeighbours & Neighbours = NeighboursOfColumn[Column];
        const size_t Square = (Row * Margin) + Column;
        const int Cost = Costs[Square];
        const int OldTotalCost = TotalCosts[Square + Margin];

        const auto GetCostThrough = [this, &Neighbours, Square, Cost](size_t Index)
        {
            const int NeighbourCost = TotalCosts[Square + Neighbours.Offsets[Index]];
            // Original bug: total costs wrap around after 255.
            const int NewCost = (NeighbourCost + Cost + Neighbours.ExtraCosts[Index]) & 255;
            return (NeighbourCost == Unreached) ? int{Unreached} : NewCost;
        };

        // The first of the cheapest neighbours. Cost and index are compared as one number, as this is where the time goes and nobody
        // can predict the branches.
        int Cheapest = std::numeric_limits<int>::max();
        for(size_t Index = 0; Index < Neighbours.Count; Index++)
        {
            Cheapest = std::min(Cheapest, (GetCostThrough(Index) * MaxGridNeighbours) + static_cast<int>(Index));
        }
        const int NewTotalCost = Cheapest / MaxGridNeighbours;
        const size_t CheapestIndex = static_cast<size_t>(Cheapest % MaxGridNeighbours);
        if(NewTotalCost >= OldTotalCost)
        {
            return EGridWayChange::None;
        }

        const int16_t NewPrevious = static_cast<int16_t>(Square + Neighbours.Offsets[CheapestIndex] - Margin);
        bool bIsOtherWay = (NewPrevious != Previous[Square]);
        // The original also counts another neighbour that was cheaper only until it came to this one.
        for(size_t Index = 0; Index < CheapestIndex; Index++)
        {
            bIsOtherWay = bIsOtherWay || (GetCostThrough(Index) < OldTotalCost);
        }
        TotalCosts[Square + Margin] = static_cast<uint8_t>(NewTotalCost);
        Previous[Square] = NewPrevious;
        return bIsOtherWay ? EGridWayChange::OtherWay : EGridWayChange::Cheaper;
    }

    // The squares around a changed one may have a cheaper way now. All others would find nothing new, so they are not searched again.
    void MarkNeighbours(size_t Row, size_t Column)
    {
        const FGridColumns Columns = NeighboursOfColumn[Column].Columns;
        Pending[Row] |= Columns;
        Pending[Row + 1] |= Columns;
        Pending[Row + 2] |= Columns;
    }

    // 0 also when the way leads in a circle, as it can after total costs wrapped around. The original never came back from there.
    size_t CountSteps(size_t Target) const
    {
        size_t Count = 0;
        for(int16_t Square = Previous[Target]; Square != NoSquare; Square = Previous[static_cast<size_t>(Square)])
        {
            Count++;
            if(Count >= Size)
            {
                return 0;
            }
        }
        return Count;
    }

    const FCosts & Costs;
    std::array<uint8_t, Size + (2 * Margin)> TotalCosts;
    std::array<int16_t, Size> Previous;     // the square before each one
    std::array<FGridColumns, static_cast<size_t>(FRules::Height)> Passable{};

    // Squares with a changed neighbour, also with a row above and below.
    std::array<FGridColumns, static_cast<size_t>(FRules::Height) + 2> Pending{};
};

#endif // PATHFINDING_GRID_SEARCH_H
