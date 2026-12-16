#include "detail/dbn_metadata.hpp"

#include <date/date.h>
#include <dbn/dbn.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "databento/datetime.hpp"  // UnixNanos
#include "databento/dbn.hpp"
#include "databento/enums.hpp"

namespace databento::detail {
std::string ToStdString(DbnStrRef str) { return {str.data, str.len}; }

SymbolInterval ToSymbolInterval(const DbnSymbolIntervalRef& interval) {
  return {UnixNanos{std::chrono::nanoseconds{interval.start_ts}},
          UnixNanos{std::chrono::nanoseconds{interval.end_ts}}, interval.instrument_id,
          ToStdString(interval.stype_in_symbol),
          ToStdString(interval.stype_out_symbol)};
}

namespace {
date::year_month_day DecodeIso8601Date(std::uint32_t yyyymmdd_int) {
  const auto year = yyyymmdd_int / 10000;
  const auto remaining = yyyymmdd_int % 10000;
  const auto month = remaining / 100;
  const auto day = remaining % 100;
  return {date::year{static_cast<std::int32_t>(year)}, date::month{month},
          date::day{day}};
}

template <typename CountFn, typename GetFn>
std::vector<std::string> DecodeSymbols(const DbnMetadata* ffi, CountFn count,
                                       GetFn get) {
  const auto symbol_count = count(ffi);
  std::vector<std::string> res;
  res.reserve(symbol_count);
  for (std::size_t i = 0; i < symbol_count; ++i) {
    res.emplace_back(ToStdString(get(ffi, i)));
  }
  return res;
}

std::optional<databento::Schema> DecodeSchema(const DbnMetadata* ffi) {
  std::uint16_t raw_schema{};
  if (DbnMetadata_schema(ffi, &raw_schema)) {
    return static_cast<databento::Schema>(raw_schema);
  }
  return std::nullopt;
}

std::optional<databento::SType> DecodeSTypeIn(const DbnMetadata* ffi) {
  std::uint8_t raw_stype_in{};
  if (DbnMetadata_stype_in(ffi, &raw_stype_in)) {
    return static_cast<databento::SType>(raw_stype_in);
  }
  return std::nullopt;
}

std::vector<databento::MappingInterval> DecodeMappingIntervals(const DbnMetadata* ffi,
                                                               std::size_t index) {
  const auto intervals_count = DbnMetadata_mapping_intervals_count(ffi, index);
  std::vector<databento::MappingInterval> res;
  res.reserve(intervals_count);
  for (std::size_t i = 0; i < intervals_count; ++i) {
    DbnMappingIntervalRef interval{};
    DbnMetadata_mapping_interval(ffi, index, i, &interval);
    res.emplace_back(databento::MappingInterval{DecodeIso8601Date(interval.start_date),
                                                DecodeIso8601Date(interval.end_date),
                                                ToStdString(interval.symbol)});
  }
  return res;
}

std::vector<databento::SymbolMapping> DecodeMappings(const DbnMetadata* ffi) {
  const auto mappings_count = DbnMetadata_mappings_count(ffi);
  std::vector<databento::SymbolMapping> res;
  res.reserve(mappings_count);
  for (std::size_t i = 0; i < mappings_count; ++i) {
    res.emplace_back(
        databento::SymbolMapping{ToStdString(DbnMetadata_mapping_raw_symbol(ffi, i)),
                                 DecodeMappingIntervals(ffi, i)});
  }
  return res;
}
}  // namespace

databento::Metadata DecodeBaseMetadata(const DbnMetadata* ffi) {
  return databento::Metadata{
      DbnMetadata_version(ffi),
      ToStdString(DbnMetadata_dataset(ffi)),
      DecodeSchema(ffi),
      databento::UnixNanos{std::chrono::nanoseconds{DbnMetadata_start(ffi)}},
      databento::UnixNanos{std::chrono::nanoseconds{DbnMetadata_end(ffi)}},
      DbnMetadata_limit(ffi),
      DecodeSTypeIn(ffi),
      static_cast<databento::SType>(DbnMetadata_stype_out(ffi)),
      DbnMetadata_ts_out(ffi),
      DbnMetadata_symbol_cstr_len(ffi),
      DecodeSymbols(ffi, DbnMetadata_symbols_count, DbnMetadata_symbols_get),
      DecodeSymbols(ffi, DbnMetadata_partial_count, DbnMetadata_partial_get),
      DecodeSymbols(ffi, DbnMetadata_not_found_count, DbnMetadata_not_found_get),
      DecodeMappings(ffi),
  };
}

const char* DecoderErrorMessage(DbnDecoderError error) {
  switch (error) {
    case DbnDecoderError_InvalidUpgradePolicy:
      return "invalid version upgrade policy";
    case DbnDecoderError_InvalidInputVersion:
      return "invalid input DBN version";
    case DbnDecoderError_IncompatiblePolicyAndVersion:
      return "incompatible version upgrade policy and input DBN version";
    case DbnDecoderError_NullOptions:
    default:
      return "invalid options";
  }
}
}  // namespace databento::detail
