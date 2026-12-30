#ifndef CORE_ARCHIVE_H
#define CORE_ARCHIVE_H

#include <array>
#include <bitset>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

// Saves and loads with the same code: Archive << Value writes when saving and reads when loading.
//
// All data is in blocks with a name and a version:
//     Archive.Block("Lairs", 2, [&]
//     {
//         Archive << Lairs;
//         if(Archive.Version() >= 2) { Archive << Names; }
//     });
//
// Damaged data never crashes. After the first error every read gives zero, and HasError() is true.
// Numbers are little-endian with the size of their type, so do not save long or size_t.
class FArchive
{
public:
    // For saving. The result is in GetData().
    FArchive();

    // For loading.
    explicit FArchive(std::vector<uint8_t> InData);

    bool IsLoading() const { return bIsLoading; }
    bool IsSaving() const { return !bIsLoading; }

    // Loading finds the block by its name, so the order does not matter. A missing or damaged block is an error,
    // and so is one with a newer version, or with more or less data than Serialize reads. Blocks can not be nested.
    void Block(std::string_view Name, uint32_t CurrentVersion, const std::function<void()> & Serialize);

    // For a block that may be missing, such as the memory of an AI player.
    bool HasBlock(std::string_view Name) const;

    // The version of the block: the saved one when loading, the current one when saving.
    uint32_t Version() const { return BlockVersion; }

    // Checks a loaded value that must be right for the program to work, for example an index.
    void Require(bool bCondition);

    bool HasError() const { return bHasError; }

    const std::vector<uint8_t> & GetData() const { return Data; }

    template<std::integral T>
    FArchive & operator<<(T & Value)
    {
        if constexpr(std::is_same_v<T, bool>)
        {
            uint8_t Byte = Value ? 1 : 0;
            *this << Byte;
            Require(Byte <= 1);
            Value = (Byte == 1);
        }
        else
        {
            uint64_t Bits = static_cast<uint64_t>(Value);
            SerializeBits(Bits, sizeof(T));
            Value = static_cast<T>(Bits);
        }
        return *this;
    }

    // An enum with a Count is checked when loading: None, or 0 up to Count - 1.
    template<typename T> requires std::is_enum_v<T>
    FArchive & operator<<(T & Value)
    {
        int32_t Number = static_cast<int32_t>(Value);
        *this << Number;
        if constexpr(requires { T::Count; })
        {
            bool bIsNone = false;
            if constexpr(requires { T::None; })
            {
                bIsNone = (Number == static_cast<int32_t>(T::None));
            }
            Require(bIsNone || ((Number >= 0) && (Number < static_cast<int32_t>(T::Count))));
        }
        Value = bHasError ? T{} : static_cast<T>(Number);
        return *this;
    }

    FArchive & operator<<(std::string & Text);

    // Anything else has its own void Serialize(FArchive & Archive).
    template<typename T> requires requires(T & Value, FArchive & Archive) { Value.Serialize(Archive); }
    FArchive & operator<<(T & Value)
    {
        Value.Serialize(*this);
        return *this;
    }

    template<typename T>
    FArchive & operator<<(std::vector<T> & Values)
    {
        const size_t Count = SerializeCount(Values.size());
        if(bIsLoading)
        {
            Values.clear();
            Values.resize(Count);
        }
        for(T & Value : Values)
        {
            *this << Value;
        }
        return *this;
    }

    template<typename T, size_t TCount>
    FArchive & operator<<(std::array<T, TCount> & Values)
    {
        for(T & Value : Values)
        {
            *this << Value;
        }
        return *this;
    }

    // One byte per bit, the same as an array of bool.
    template<size_t TCount>
    FArchive & operator<<(std::bitset<TCount> & Bits)
    {
        for(size_t Index = 0; Index < TCount; Index++)
        {
            bool bIsSet = Bits[Index];
            *this << bIsSet;
            Bits[Index] = bIsSet;
        }
        return *this;
    }

    template<typename T>
    FArchive & operator<<(std::optional<T> & Value)
    {
        bool bHasValue = Value.has_value();
        *this << bHasValue;
        if(bIsLoading)
        {
            Value.reset();
            if(bHasValue)
            {
                Value.emplace();
            }
        }
        if(Value.has_value())
        {
            *this << *Value;
        }
        return *this;
    }

private:
    struct FBlock
    {
        std::string Name;
        uint32_t Version = 0;
        size_t Position = 0;
        size_t Size = 0;
    };

    void ReadBlockTable();
    void SerializeBits(uint64_t & Bits, size_t Size);
    size_t SerializeCount(size_t Count);
    void WriteNumber(uint64_t Number, size_t Size);
    uint64_t ReadNumber(size_t Size);
    const FBlock * FindBlock(std::string_view Name) const;

    std::vector<uint8_t> Data;
    std::vector<FBlock> Blocks;
    size_t Position = 0;
    size_t End = 0;
    uint32_t BlockVersion = 0;
    bool bIsLoading = false;
    bool bIsInBlock = false;
    bool bHasError = false;
};

#endif // CORE_ARCHIVE_H
