#pragma once

#include <cstddef>
#include <cstdint>

namespace databento {
constexpr std::size_t kMagicSize = 4;
constexpr std::uint32_t kZstdMagicNumber = 0xFD2FB528;
constexpr auto kDbnPrefix = "DBN";
}  // namespace databento
