#pragma once

#include <cstdint>
#include <vector>

#include "databento/datetime.hpp"  // UnixNanos
#include "databento/dbn.hpp"       // SymbolInterval

namespace databento::v4 {
class Record;

// Whether `rtype` is in the range reserved for framing records, which structure a
// DBN version 4 stream rather than carry data.
constexpr bool IsFramingRType(std::uint16_t rtype) {
  return rtype >= 0xF0 && rtype <= 0xFF;
}

// The framing record that begins each record group: the symbol intervals that apply
// from `start_ts`.
struct RecordGroup {
  static constexpr std::uint16_t kRType = 0xFE;

  // Parses a record group header. Throws a `DbnResponseError` if `record` isn't a
  // valid one.
  static RecordGroup Parse(const Record& record);

  UnixNanos start_ts;
  std::vector<SymbolInterval> intervals;
};
}  // namespace databento::v4
