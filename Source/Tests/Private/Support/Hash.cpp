#include "Support/Hash.h"

uint64_t HashBytes(const void * Data, size_t Size)
{
    const uint8_t * Bytes = static_cast<const uint8_t *>(Data);
    uint64_t Hash = 14695981039346656037ull;
    for(size_t Index = 0; Index < Size; Index++)
    {
        Hash = (Hash ^ Bytes[Index]) * 1099511628211ull;
    }
    return Hash;
}


std::string ToHex(uint64_t Value)
{
    std::string Text(16, '0');
    for(size_t Index = Text.size(); Index-- > 0;)
    {
        Text[Index] = "0123456789abcdef"[Value & 15];
        Value >>= 4;
    }
    return Text;
}
