#include "databento/v4/record_group.hpp"

#include <dbn/dbn.h>

#include <chrono>
#include <cstdint>
#include <memory>  // unique_ptr

#include "databento/exceptions.hpp"  // DbnResponseError
#include "databento/v4/record.hpp"
#include "detail/dbn_metadata.hpp"

namespace databento::v4 {
RecordGroup RecordGroup::Parse(const Record& record) {
  const std::unique_ptr<DbnRecordGroup, void (*)(DbnRecordGroup*)> group{
      DbnRecordGroup_parse(reinterpret_cast<const std::uint8_t*>(&record.Header()),
                           record.Size()),
      DbnRecordGroup_free};
  if (group == nullptr) {
    throw DbnResponseError{"Invalid record group header"};
  }
  RecordGroup res{
      UnixNanos{std::chrono::nanoseconds{DbnRecordGroup_start_ts(group.get())}}, {}};
  const auto count = DbnRecordGroup_intervals_count(group.get());
  res.intervals.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    DbnSymbolIntervalRef interval{};
    DbnRecordGroup_interval(group.get(), i, &interval);
    res.intervals.emplace_back(databento::detail::ToSymbolInterval(interval));
  }
  return res;
}
}  // namespace databento::v4
