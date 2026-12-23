#ifndef TESTS_HASH_H
#define TESTS_HASH_H

#include <cstddef>
#include <cstdint>
#include <string>

// FNV-1a, the same on every computer.
uint64_t HashBytes(const void * Data, size_t Size);

std::string ToHex(uint64_t Value);

#endif // TESTS_HASH_H
