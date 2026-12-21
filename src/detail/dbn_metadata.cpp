#include "detail/dbn_metadata.hpp"

#include <date/date.h>
#include <dbn/dbn.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>  // unique_ptr
#include <optional>
#include <string>
#include <vector>

#include "databento/datetime.hpp"  // UnixNanos
#include "databento/dbn.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"  // InvalidArgumentError
#include "databento/iwritable.hpp"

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
DbnStrRef ToStrRef(const std::string& str) { return {str.data(), str.size()}; }

namespace {
std::vector<DbnStrRef> ToStrRefs(const std::vector<std::string>& strs) {
  std::vector<DbnStrRef> res;
  res.reserve(strs.size());
  for (const auto& str : strs) {
    res.push_back(ToStrRef(str));
  }
  return res;
}

template <typename Ref>
void EncodeMetadataRef(DbnMetadata* (*from_ref)(const Ref*, DbnEncodeError*),
                       const Ref& ref, const char* method, IWritable* output) {
  const auto throw_error = [method](DbnEncodeError error) {
    throw InvalidArgumentError{method, "metadata", DbnEncodeError_str(error)};
  };
  DbnEncodeError error{};
  const std::unique_ptr<DbnMetadata, void (*)(DbnMetadata*)> ffi{from_ref(&ref, &error),
                                                                 DbnMetadata_free};
  if (ffi == nullptr) {
    throw_error(error);
  }
  const auto size = DbnMetadata_encoded_size(ffi.get(), &error);
  if (size < 0) {
    throw_error(error);
  }
  std::vector<std::byte> encoded(static_cast<std::size_t>(size));
  const auto written =
      DbnMetadata_encode(ffi.get(), reinterpret_cast<std::uint8_t*>(encoded.data()),
                         encoded.size(), &error);
  if (written < 0) {
    throw_error(error);
  }
  output->WriteAll(encoded.data(), static_cast<std::size_t>(written));
}
}  // namespace

BaseMetadataRef::BaseMetadataRef(const Metadata& metadata)
    : metadata_{metadata},
      symbols_{ToStrRefs(metadata.symbols)},
      partial_{ToStrRefs(metadata.partial)},
      not_found_{ToStrRefs(metadata.not_found)} {}

DbnMetadataRef BaseMetadataRef::Get() const {
  DbnMetadataRef res{};
  res.version = metadata_.version;
  res.dataset = ToStrRef(metadata_.dataset);
  res.schema = metadata_.schema ? static_cast<std::uint16_t>(*metadata_.schema)
                                : std::uint16_t{DbnNULL_SCHEMA};
  res.start = metadata_.start.time_since_epoch().count();
  res.end = metadata_.end.time_since_epoch().count();
  res.limit = metadata_.limit;
  res.stype_in = metadata_.stype_in ? static_cast<std::uint8_t>(*metadata_.stype_in)
                                    : std::uint8_t{DbnNULL_STYPE};
  res.stype_out = static_cast<std::uint8_t>(metadata_.stype_out);
  res.ts_out = metadata_.ts_out;
  res.symbols = symbols_.data();
  res.symbols_len = symbols_.size();
  res.partial = partial_.data();
  res.partial_len = partial_.size();
  res.not_found = not_found_.data();
  res.not_found_len = not_found_.size();
  return res;
}

void EncodeMetadataRef(const DbnMetadataRef& ref, const char* method,
                       IWritable* output) {
  EncodeMetadataRef(DbnMetadata_from_ref, ref, method, output);
}

void EncodeMetadataRef(const DbnV4MetadataRef& ref, const char* method,
                       IWritable* output) {
  EncodeMetadataRef(DbnV4Metadata_from_ref, ref, method, output);
}
}  // namespace databento::detail
