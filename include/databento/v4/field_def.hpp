#pragma once

#include <cstdint>

namespace databento::v4 {
// The definition of a field in a record layout.
struct FieldDef {
  // The field's ID in the field registry.
  std::uint16_t field_id;
  // The byte offset of the field from the start of the record.
  std::uint16_t offset;
  // The size of the field in bytes, including every element of an array.
  std::uint16_t size;
  std::uint8_t type_id;
  // Bit 7 marks an array and bit 6 an extension field.
  std::uint8_t flags;
  // The index of the field's labels or struct layout.
  std::uint16_t def_index;
  // The decimal exponent of a `Decimal` field, otherwise 0.
  std::int8_t scale;

  bool IsExtension() const { return (flags & kIsExtension) != 0; }

 private:
  static constexpr std::uint8_t kIsExtension = 1 << 6;
};

inline bool operator==(const FieldDef& lhs, const FieldDef& rhs) {
  return lhs.field_id == rhs.field_id && lhs.offset == rhs.offset &&
         lhs.size == rhs.size && lhs.type_id == rhs.type_id && lhs.flags == rhs.flags &&
         lhs.def_index == rhs.def_index && lhs.scale == rhs.scale;
}
inline bool operator!=(const FieldDef& lhs, const FieldDef& rhs) {
  return !(lhs == rhs);
}
}  // namespace databento::v4
