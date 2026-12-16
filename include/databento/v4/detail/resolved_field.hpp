#pragma once

#include <cstdint>
#include <string_view>

#include "databento/v4/field_def.hpp"

namespace databento::v4::detail {
struct ResolvedField {
  std::uint16_t field_id;
  std::uint8_t type_id;
  std::uint16_t array_wire_size;
  std::string_view label_name;
  FieldDef def;
};
}  // namespace databento::v4::detail
