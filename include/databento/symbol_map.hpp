#pragma once
#include <date/date.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "databento/compat.hpp"
#include "databento/datetime.hpp"  // UnixNanos
#include "databento/record.hpp"

namespace databento {
// Forward declare
struct Metadata;
namespace v4 {
class Record;
struct RecordGroup;
}  // namespace v4

/// A timeseries symbol map. Useful for working with historical
/// data.
class TsSymbolMap {
 public:
  // A symbol and the time range it applies to.
  struct SymbolInterval {
    // The start of the interval (inclusive).
    UnixNanos start_ts;
    // The end of the interval (exclusive).
    UnixNanos end_ts;
    std::string symbol;
  };

  // An instrument ID's intervals, sorted by start.
  class SymbolIntervals {
   public:
    SymbolIntervals() = default;
    SymbolIntervals(const SymbolIntervals& other);
    SymbolIntervals(SymbolIntervals&& other) noexcept;
    SymbolIntervals& operator=(const SymbolIntervals& other);
    SymbolIntervals& operator=(SymbolIntervals&& other) noexcept;
    ~SymbolIntervals() = default;

    const std::vector<SymbolInterval>& Intervals() const { return intervals_; }
    // See `TsSymbolMap::Map()` for the invariants modifications must preserve.
    std::vector<SymbolInterval>& Intervals() { return intervals_; }

   private:
    friend TsSymbolMap;

    const SymbolInterval* Find(UnixNanos ts) const;

    std::vector<SymbolInterval> intervals_;
    mutable std::atomic<std::size_t> hint_{};
  };

  // Instrument ID to its intervals.
  using Store = std::unordered_map<std::uint64_t, SymbolIntervals>;

  TsSymbolMap() = default;
  explicit TsSymbolMap(const Metadata& metadata);

  bool IsEmpty() const { return map_.empty(); }
  // The number of intervals.
  std::size_t Size() const;
  const Store& Map() const { return map_; }
  // Lookups and `Insert` rely on each instrument ID's intervals being non-empty,
  // sorted by start, and non-overlapping, and equality relies on adjacent intervals
  // having different symbols. Modifications must preserve this.
  Store& Map() { return map_; }
  // `Get` and `At` return symbols that are valid until the next modification.
  // The symbol at midnight UTC of `date`.
  std::optional<std::string_view> Get(date::year_month_day date,
                                      std::uint64_t instrument_id) const {
    return Get(UnixNanos{date::sys_days{date}}, instrument_id);
  }
  // The symbol at `ts`.
  std::optional<std::string_view> Get(UnixNanos ts, std::uint64_t instrument_id) const;
  // The symbol at the record's index timestamp.
  template <typename R>
  std::optional<std::string_view> Get(const R& rec) const {
    static_assert(has_header<R>::value,
                  "must be a DBN record struct with an `hd` RecordHeader field");
    return Get(rec.IndexTs(), rec.hd.instrument_id);
  }
  std::optional<std::string_view> Get(const v4::Record& rec) const;
  // Throws `std::out_of_range` if there's no mapping.
  const std::string& At(date::year_month_day date, std::uint64_t instrument_id) const {
    return At(UnixNanos{date::sys_days{date}}, instrument_id);
  }
  const std::string& At(UnixNanos ts, std::uint64_t instrument_id) const;
  template <typename R>
  const std::string& At(const R& rec) const {
    static_assert(has_header<R>::value,
                  "must be a DBN record struct with an `hd` RecordHeader field");
    return At(rec.IndexTs(), rec.hd.instrument_id);
  }
  const std::string& At(const v4::Record& rec) const;
  // Maps `instrument_id` to `symbol` from midnight UTC of `start_date` until midnight
  // UTC of `end_date`.
  void Insert(std::uint64_t instrument_id, date::year_month_day start_date,
              date::year_month_day end_date, std::string symbol);
  // Maps `instrument_id` to `symbol` from `start_ts` (inclusive) until `end_ts`
  // (exclusive), replacing any mapping it overlaps. Throws an `InvalidArgumentError`
  // if `start_ts` comes after `end_ts`.
  void Insert(std::uint64_t instrument_id, UnixNanos start_ts, UnixNanos end_ts,
              std::string symbol);
  // Removes the intervals that end at or before `ts`.
  void RetainFrom(UnixNanos ts);
  // Updates the map on entering a record group from the stream with `metadata`:
  // removes the intervals that end at or before the group's start, then inserts the
  // group's intervals.
  void ApplyRecordGroup(const Metadata& metadata, const v4::RecordGroup& group);

 private:
  const SymbolInterval* Find(UnixNanos ts, std::uint64_t instrument_id) const;

  Store map_;
};

inline bool operator==(const TsSymbolMap::SymbolInterval& lhs,
                       const TsSymbolMap::SymbolInterval& rhs) {
  return lhs.start_ts == rhs.start_ts && lhs.end_ts == rhs.end_ts &&
         lhs.symbol == rhs.symbol;
}
inline bool operator!=(const TsSymbolMap::SymbolInterval& lhs,
                       const TsSymbolMap::SymbolInterval& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const TsSymbolMap::SymbolIntervals& lhs,
                       const TsSymbolMap::SymbolIntervals& rhs) {
  return lhs.Intervals() == rhs.Intervals();
}
inline bool operator!=(const TsSymbolMap::SymbolIntervals& lhs,
                       const TsSymbolMap::SymbolIntervals& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const TsSymbolMap& lhs, const TsSymbolMap& rhs) {
  return lhs.Map() == rhs.Map();
}
inline bool operator!=(const TsSymbolMap& lhs, const TsSymbolMap& rhs) {
  return !(lhs == rhs);
}

// A point-in-time symbol map. Useful for working with live
// symbology or a historical request over a single day or other
// situations where the symbol mappings are known not to change.
class PitSymbolMap {
 public:
  // Instrument ID to text symbol
  using Store = std::unordered_map<std::uint64_t, std::string>;

  PitSymbolMap() = default;
  PitSymbolMap(const Metadata& metadata, date::year_month_day date);

  bool IsEmpty() const { return map_.empty(); }
  std::size_t Size() const { return map_.size(); }
  const Store& Map() const { return map_; }
  Store& Map() { return map_; }
  // The symbol, valid until the next modification.
  std::optional<std::string_view> Get(std::uint64_t instrument_id) const;
  std::optional<std::string_view> Get(const Record& rec) const {
    return Get(rec.Header().instrument_id);
  }
  std::optional<std::string_view> Get(const v4::Record& rec) const;
  template <typename R>
  const std::string& At(const R& rec) const {
    static_assert(has_header<R>::value,
                  "must be a DBN record struct with an `hd` RecordHeader field");
    return map_.at(rec.hd.instrument_id);
  }
  const std::string& At(const Record& rec) const {
    return map_.at(rec.Header().instrument_id);
  }
  const std::string& At(const v4::Record& rec) const;
  const std::string& operator[](std::uint64_t instrument_id) {
    return map_[instrument_id];
  }
  void OnRecord(const Record& rec);
  // Updates the map if `rec` is a symbol mapping.
  void OnRecord(const v4::Record& rec);
  template <typename SymbolMappingRec>
  void OnSymbolMapping(const SymbolMappingRec& symbol_mapping);
  // Updates the map from a symbol mapping. Throws an `InvalidArgumentError` if `rec`
  // isn't one or lacks `stype_out_symbol`.
  void OnSymbolMapping(const v4::Record& rec);

 private:
  Store map_;
};

// Forward declare explicit instantiation
extern template void PitSymbolMap::OnSymbolMapping(
    const SymbolMappingMsgV1& symbol_mapping);
extern template void PitSymbolMap::OnSymbolMapping(
    const SymbolMappingMsgV2& symbol_mapping);
}  // namespace databento
