#pragma once

#include <vector>

#include "../global.h"

namespace Hashing {
    u64 crc64(const std::vector<u8>& data, u64 offset);
    u64 crc64(const std::vector<u8>& data);
}