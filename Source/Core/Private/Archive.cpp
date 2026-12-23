#include "Archive.h"

#include <algorithm>
#include <cassert>
#include <iterator>

// The file: 8 bytes "MAGICSAV", 4 bytes format, then the blocks.
// A block: name (4 bytes length, text), 4 bytes version, 4 bytes size, 8 bytes checksum, data.
static constexpr char FileId[] = {'M', 'A', 'G', 'I', 'C', 'S', 'A', 'V'};
static constexpr uint32_t FileFormat = 1;

// FNV-1a
static uint64_t Checksum(const uint8_t * Bytes, size_t Size)
{
    uint64_t Hash = 14695981039346656037ull;
    for(size_t Index = 0; Index < Size; Index++)
    {
        Hash = (Hash ^ Bytes[Index]) * 1099511628211ull;
    }
    return Hash;
}


FArchive::FArchive()
{
    Data.assign(std::begin(FileId), std::end(FileId));
    WriteNumber(FileFormat, 4);
}


FArchive::FArchive(std::vector<uint8_t> InData)
    : Data(std::move(InData))
    , End(Data.size())
    , bIsLoading(true)
{
    if((Data.size() < sizeof(FileId)) || !std::equal(std::begin(FileId), std::end(FileId), Data.begin()))
    {
        bHasError = true;
        return;
    }
    Position = sizeof(FileId);
    Require(ReadNumber(4) == FileFormat);
    ReadBlockTable();
}


void FArchive::ReadBlockTable()
{
    while(!bHasError && (Position < Data.size()))
    {
        FBlock Entry;
        *this << Entry.Name;
        Entry.Version = static_cast<uint32_t>(ReadNumber(4));
        Entry.Size = static_cast<size_t>(ReadNumber(4));
        const uint64_t SavedChecksum = ReadNumber(8);
        Entry.Position = Position;

        Require(Entry.Size <= (Data.size() - Position));
        if(!bHasError)
        {
            Require(Checksum(Data.data() + Position, Entry.Size) == SavedChecksum);
            Require(FindBlock(Entry.Name) == nullptr);
            Position += Entry.Size;
            Blocks.push_back(std::move(Entry));
        }
    }
    End = Position;
}


void FArchive::Block(std::string_view Name, uint32_t CurrentVersion, const std::function<void()> & Serialize)
{
    assert(!bIsInBlock);
    if(bHasError)
    {
        return;
    }

    if(bIsLoading)
    {
        const FBlock * Found = FindBlock(Name);
        Require((Found != nullptr) && (Found->Version <= CurrentVersion));
        if(bHasError)
        {
            return;
        }
        Position = Found->Position;
        End = Found->Position + Found->Size;
        BlockVersion = Found->Version;
        bIsInBlock = true;
        Serialize();
        bIsInBlock = false;
        Require(Position == End);
        return;
    }

    std::string BlockName(Name);
    *this << BlockName;
    WriteNumber(CurrentVersion, 4);
    const size_t Header = Data.size();
    WriteNumber(0, 4);
    WriteNumber(0, 8);
    const size_t Start = Data.size();

    BlockVersion = CurrentVersion;
    bIsInBlock = true;
    Serialize();
    bIsInBlock = false;

    std::vector<uint8_t> Content(Data.begin() + static_cast<std::ptrdiff_t>(Start), Data.end());
    Data.resize(Header);
    WriteNumber(Content.size(), 4);
    WriteNumber(Checksum(Content.data(), Content.size()), 8);
    Data.insert(Data.end(), Content.begin(), Content.end());
}


bool FArchive::HasBlock(std::string_view Name) const
{
    return FindBlock(Name) != nullptr;
}


const FArchive::FBlock * FArchive::FindBlock(std::string_view Name) const
{
    for(const FBlock & Entry : Blocks)
    {
        if(Entry.Name == Name)
        {
            return &Entry;
        }
    }
    return nullptr;
}


void FArchive::Require(bool bCondition)
{
    if(!bCondition)
    {
        bHasError = true;
    }
}


FArchive & FArchive::operator<<(std::string & Text)
{
    const size_t Count = SerializeCount(Text.size());
    if(bIsLoading)
    {
        Text.assign(Data.begin() + static_cast<std::ptrdiff_t>(Position), Data.begin() + static_cast<std::ptrdiff_t>(Position + Count));
        Position += Count;
    }
    else
    {
        Data.insert(Data.end(), Text.begin(), Text.end());
    }
    return *this;
}


void FArchive::SerializeBits(uint64_t & Bits, size_t Size)
{
    if(bIsLoading)
    {
        Bits = ReadNumber(Size);
    }
    else
    {
        WriteNumber(Bits, Size);
    }
}


// Every element takes at least one byte, so a damaged count can not ask for more memory than the file has.
size_t FArchive::SerializeCount(size_t Count)
{
    if(!bIsLoading)
    {
        WriteNumber(Count, 4);
        return Count;
    }
    const size_t LoadedCount = static_cast<size_t>(ReadNumber(4));
    Require(LoadedCount <= (End - Position));
    return bHasError ? 0 : LoadedCount;
}


void FArchive::WriteNumber(uint64_t Number, size_t Size)
{
    for(size_t Index = 0; Index < Size; Index++)
    {
        Data.push_back(static_cast<uint8_t>(Number >> (8 * Index)));
    }
}


uint64_t FArchive::ReadNumber(size_t Size)
{
    Require(Size <= (End - Position));
    if(bHasError)
    {
        return 0;
    }
    uint64_t Number = 0;
    for(size_t Index = 0; Index < Size; Index++)
    {
        Number |= static_cast<uint64_t>(Data[Position + Index]) << (8 * Index);
    }
    Position += Size;
    return Number;
}
