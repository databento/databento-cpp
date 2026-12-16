#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>  // memchr, memcpy
#include <string_view>
#include <type_traits>

namespace databento::v4 {
struct BitSet32;
struct Decimal;
struct EnumChar;

namespace detail {
// The type a field of type `T` decodes to: `T`, unless `T` is a marker type.
template <typename T>
struct FieldValue {
  using Type = T;
};
template <>
struct FieldValue<BitSet32> {
  using Type = std::uint32_t;
};
template <>
struct FieldValue<EnumChar> {
  using Type = char;
};

template <typename T>
struct FieldDecode {
  using Value = typename FieldValue<T>::Type;

  static Value Decode(const std::byte* bytes, [[maybe_unused]] std::uint16_t size,
                      [[maybe_unused]] std::int8_t scale) {
    if constexpr (std::is_same_v<T, std::string_view>) {
      const auto* chars = reinterpret_cast<const char*>(bytes);
      const auto* end = static_cast<const char*>(std::memchr(chars, 0, size));
      return {chars, end == nullptr ? std::size_t{size}
                                    : static_cast<std::size_t>(end - chars)};
    } else if constexpr (std::is_same_v<T, Decimal>) {
      T res{};
      std::memcpy(&res.raw, bytes, sizeof(res.raw));
      res.scale = scale;
      return res;
    } else {
      static_assert(std::is_trivially_copyable_v<Value>);
      Value res{};
      // cppcheck-suppress memsetClass
      std::memcpy(&res, bytes, sizeof(Value));
      return res;
    }
  }
};
}  // namespace detail
}  // namespace databento::v4
