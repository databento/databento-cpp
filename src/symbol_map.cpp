#include "databento/symbol_map.hpp"

#include <date/date.h>

#include <algorithm>  // find_if, max, min, partition_point, upper_bound
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <iterator>  // distance
#include <optional>
#include <stdexcept>  // out_of_range
#include <string>
#include <string_view>
#include <utility>  // move
#include <vector>

#include "databento/datetime.hpp"
#include "databento/dbn.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"
#include "databento/v4.hpp"  // SymbolMappingMsg
#include "databento/v4/fields.hpp"
#include "databento/v4/record.hpp"
#include "databento/v4/record_group.hpp"

using databento::TsSymbolMap;

namespace {
bool IsInverse(const databento::Metadata& metadata) {
  if (metadata.stype_in.has_value()) {
    if (*metadata.stype_in == databento::SType::InstrumentId) {
      return true;
    }
    if (metadata.stype_out == databento::SType::InstrumentId) {
      return false;
    }
  }
  throw databento::InvalidArgumentError{
      "SymbolMap", "metadata",
      "Can only create symbol maps from metadata where InstrumentId is one "
      "of the stypes"};
}

databento::UnixNanos ToUnixNanos(date::year_month_day date) {
  return databento::UnixNanos{date::sys_days{date}};
}

void InsertInterval(TsSymbolMap& symbol_map, const databento::SymbolInterval& interval,
                    bool is_inverse) {
  symbol_map.Insert(interval.instrument_id, interval.start_ts, interval.end_ts,
                    is_inverse ? interval.stype_out_symbol : interval.stype_in_symbol);
}

void AppendMerging(std::vector<TsSymbolMap::SymbolInterval>& intervals,
                   TsSymbolMap::SymbolInterval interval) {
  if (!intervals.empty() && intervals.back().end_ts == interval.start_ts &&
      intervals.back().symbol == interval.symbol) {
    intervals.back().end_ts = interval.end_ts;
  } else {
    intervals.push_back(std::move(interval));
  }
}
}  // namespace

TsSymbolMap::SymbolIntervals::SymbolIntervals(const SymbolIntervals& other)
    : intervals_{other.intervals_},
      hint_{other.hint_.load(std::memory_order_relaxed)} {}

TsSymbolMap::SymbolIntervals::SymbolIntervals(SymbolIntervals&& other) noexcept
    : intervals_{std::move(other.intervals_)},
      hint_{other.hint_.load(std::memory_order_relaxed)} {}

TsSymbolMap::SymbolIntervals& TsSymbolMap::SymbolIntervals::operator=(
    const SymbolIntervals& other) {
  intervals_ = other.intervals_;
  hint_.store(other.hint_.load(std::memory_order_relaxed), std::memory_order_relaxed);
  return *this;
}

TsSymbolMap::SymbolIntervals& TsSymbolMap::SymbolIntervals::operator=(
    SymbolIntervals&& other) noexcept {
  intervals_ = std::move(other.intervals_);
  hint_.store(other.hint_.load(std::memory_order_relaxed), std::memory_order_relaxed);
  return *this;
}

const TsSymbolMap::SymbolInterval* TsSymbolMap::SymbolIntervals::Find(
    UnixNanos ts) const {
  const auto includes_ts = [this, ts](std::size_t i) {
    return i < intervals_.size() && intervals_[i].start_ts <= ts &&
           ts < intervals_[i].end_ts;
  };
  auto idx = hint_.load(std::memory_order_relaxed);
  if (!includes_ts(idx)) {
    if (includes_ts(idx + 1)) {
      ++idx;
    } else {
      const auto it =
          std::upper_bound(intervals_.begin(), intervals_.end(), ts,
                           [](UnixNanos value, const SymbolInterval& interval) {
                             return value < interval.start_ts;
                           });
      if (it == intervals_.begin()) {
        return nullptr;
      }
      idx = static_cast<std::size_t>(std::distance(intervals_.begin(), it)) - 1;
    }
    hint_.store(idx, std::memory_order_relaxed);
  }
  const auto& interval = intervals_[idx];
  return ts < interval.end_ts ? &interval : nullptr;
}

TsSymbolMap::TsSymbolMap(const Metadata& metadata) {
  const auto is_inverse = ::IsInverse(metadata);
  for (const auto& interval : metadata.intervals) {
    InsertInterval(*this, interval, is_inverse);
  }
  if (is_inverse) {
    for (const auto& mapping : metadata.mappings) {
      const auto iid = std::stoull(mapping.raw_symbol);
      for (const auto& interval : mapping.intervals) {
        // Handle old symbology format
        if (interval.symbol.empty()) {
          continue;
        }
        Insert(iid, interval.start_date, interval.end_date, interval.symbol);
      }
    }
  } else {
    for (const auto& mapping : metadata.mappings) {
      for (const auto& interval : mapping.intervals) {
        // Handle old symbology format
        if (interval.symbol.empty()) {
          continue;
        }
        Insert(std::stoull(interval.symbol), interval.start_date, interval.end_date,
               mapping.raw_symbol);
      }
    }
  }
}

std::size_t TsSymbolMap::Size() const {
  std::size_t res{};
  for (const auto& [_, intervals] : map_) {
    res += intervals.intervals_.size();
  }
  return res;
}

const TsSymbolMap::SymbolInterval* TsSymbolMap::Find(
    UnixNanos ts, std::uint64_t instrument_id) const {
  const auto it = map_.find(instrument_id);
  return it == map_.end() ? nullptr : it->second.Find(ts);
}

std::optional<std::string_view> TsSymbolMap::Get(UnixNanos ts,
                                                 std::uint64_t instrument_id) const {
  const auto* interval = Find(ts, instrument_id);
  if (interval == nullptr) {
    return std::nullopt;
  }
  return interval->symbol;
}

std::optional<std::string_view> TsSymbolMap::Get(const v4::Record& rec) const {
  return Get(rec.IndexTs(), rec.Header().instrument_id);
}

const std::string& TsSymbolMap::At(UnixNanos ts, std::uint64_t instrument_id) const {
  const auto* interval = Find(ts, instrument_id);
  if (interval == nullptr) {
    throw std::out_of_range{"No symbol mapping"};
  }
  return interval->symbol;
}

const std::string& TsSymbolMap::At(const v4::Record& rec) const {
  return At(rec.IndexTs(), rec.Header().instrument_id);
}

void TsSymbolMap::Insert(std::uint64_t instrument_id, date::year_month_day start_date,
                         date::year_month_day end_date, std::string symbol) {
  Insert(instrument_id, ToUnixNanos(start_date), ToUnixNanos(end_date),
         std::move(symbol));
}

void TsSymbolMap::Insert(std::uint64_t instrument_id, UnixNanos start_ts,
                         UnixNanos end_ts, std::string symbol) {
  if (start_ts > end_ts) {
    throw InvalidArgumentError{"TsSymbolMap::Insert", "start_ts",
                               "can't come after end_ts"};
  }
  if (start_ts == end_ts) {
    return;
  }
  auto& intervals = map_[instrument_id].intervals_;
  SymbolInterval interval{start_ts, end_ts, std::move(symbol)};
  if (intervals.empty() || intervals.back().end_ts <= start_ts) {
    AppendMerging(intervals, std::move(interval));
    return;
  }
  std::vector<SymbolInterval> res;
  res.reserve(intervals.size() + 2);
  for (const auto& before : intervals) {
    if (before.start_ts < start_ts) {
      AppendMerging(
          res, {before.start_ts, std::min(before.end_ts, start_ts), before.symbol});
    }
  }
  AppendMerging(res, std::move(interval));
  for (auto& after : intervals) {
    if (after.end_ts > end_ts) {
      AppendMerging(res, {std::max(after.start_ts, end_ts), after.end_ts,
                          std::move(after.symbol)});
    }
  }
  intervals = std::move(res);
}

void TsSymbolMap::RetainFrom(UnixNanos ts) {
  for (auto it = map_.begin(); it != map_.end();) {
    auto& intervals = it->second.intervals_;
    intervals.erase(intervals.begin(),
                    std::partition_point(intervals.begin(), intervals.end(),
                                         [ts](const SymbolInterval& interval) {
                                           return interval.end_ts <= ts;
                                         }));
    it->second.hint_.store(0, std::memory_order_relaxed);
    if (intervals.empty()) {
      it = map_.erase(it);
    } else {
      ++it;
    }
  }
}

void TsSymbolMap::ApplyRecordGroup(const Metadata& metadata,
                                   const v4::RecordGroup& group) {
  const auto is_inverse = ::IsInverse(metadata);
  RetainFrom(group.start_ts);
  for (const auto& interval : group.intervals) {
    InsertInterval(*this, interval, is_inverse);
  }
}

using databento::PitSymbolMap;

PitSymbolMap::PitSymbolMap(const Metadata& metadata, date::year_month_day date) {
  if (date::sys_days{date} < date::floor<date::days>(metadata.start) ||
      // need to compare with `end` as datetime to handle midnight case
      UnixNanos{date::sys_days{date}} >= metadata.end) {
    throw InvalidArgumentError{"PitSymbolMap::PitSymbolMap", "date",
                               "Outside query range"};
  }
  const auto is_inverse = IsInverse(metadata);
  const auto ts = ToUnixNanos(date);
  for (const auto& interval : metadata.intervals) {
    if (interval.start_ts <= ts && ts < interval.end_ts) {
      map_.insert_or_assign(interval.instrument_id, is_inverse
                                                        ? interval.stype_out_symbol
                                                        : interval.stype_in_symbol);
    }
  }
  for (const auto& mapping : metadata.mappings) {
    const auto interval_it =
        std::find_if(mapping.intervals.begin(), mapping.intervals.end(),
                     [date](const MappingInterval& interval) {
                       return date >= interval.start_date && date < interval.end_date;
                     });
    // Empty symbols in old symbology format
    if (interval_it == mapping.intervals.end() || interval_it->symbol.empty()) {
      continue;
    }
    if (is_inverse) {
      const auto iid = std::stoull(mapping.raw_symbol);
      map_.emplace(iid, interval_it->symbol);
    } else {
      const auto iid = std::stoull(interval_it->symbol);
      map_.emplace(iid, mapping.raw_symbol);
    }
  }
}

template <typename SymbolMappingRec>
void PitSymbolMap::OnSymbolMapping(const SymbolMappingRec& symbol_mapping) {
  const auto it = map_.find(symbol_mapping.hd.instrument_id);
  if (it == map_.end()) {
    map_.emplace(symbol_mapping.hd.instrument_id, symbol_mapping.STypeOutSymbol());
  } else {
    it->second = symbol_mapping.STypeOutSymbol();
  }
}

void PitSymbolMap::OnRecord(const Record& record) {
  if (record.RType() == RType::SymbolMapping) {
    // Version compat
    if (record.Header().Size() >= sizeof(SymbolMappingMsgV2)) {
      OnSymbolMapping(record.Get<SymbolMappingMsgV2>());
    } else {
      OnSymbolMapping(record.Get<SymbolMappingMsgV1>());
    }
  }
}

std::optional<std::string_view> PitSymbolMap::Get(std::uint64_t instrument_id) const {
  const auto it = map_.find(instrument_id);
  if (it == map_.end()) {
    return std::nullopt;
  }
  return it->second;
}

std::optional<std::string_view> PitSymbolMap::Get(const v4::Record& rec) const {
  return Get(rec.Header().instrument_id);
}

const std::string& PitSymbolMap::At(const v4::Record& rec) const {
  return map_.at(rec.Header().instrument_id);
}

void PitSymbolMap::OnRecord(const v4::Record& rec) {
  if (rec.Holds<v4::SymbolMappingMsg>()) {
    OnSymbolMapping(rec);
  }
}

void PitSymbolMap::OnSymbolMapping(const v4::Record& rec) {
  if (!rec.Holds<v4::SymbolMappingMsg>()) {
    throw InvalidArgumentError{"PitSymbolMap::OnSymbolMapping", "rec",
                               "isn't a symbol mapping"};
  }
  const auto stype_out_symbol = rec.Field(v4::fields::kStypeOutSymbol);
  if (!stype_out_symbol.has_value()) {
    throw InvalidArgumentError{"PitSymbolMap::OnSymbolMapping", "rec",
                               "has no stype_out_symbol"};
  }
  map_.insert_or_assign(rec.Header().instrument_id, std::string{*stype_out_symbol});
}

// Explicit instantiation
template void PitSymbolMap::OnSymbolMapping(const SymbolMappingMsgV1& symbol_mapping);
template void PitSymbolMap::OnSymbolMapping(const SymbolMappingMsgV2& symbol_mapping);
