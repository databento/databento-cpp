#include "databento/dbn_encoder.hpp"

#include <date/date.h>
#include <dbn/dbn.h>

#include <algorithm>  // max
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "databento/constants.hpp"
#include "databento/dbn.hpp"
#include "databento/exceptions.hpp"
#include "databento/iwritable.hpp"
#include "detail/dbn_metadata.hpp"  // BaseMetadataRef, EncodeMetadataRef, ToStrRef

using databento::DbnEncoder;

namespace {
std::uint32_t ToYyyymmdd(date::year_month_day date) {
  return static_cast<std::uint32_t>(std::int32_t{date.year()}) * 10000 +
         std::uint32_t{date.month()} * 100 + std::uint32_t{date.day()};
}
}  // namespace

DbnEncoder::DbnEncoder(const Metadata& metadata, IWritable* output) : output_{output} {
  EncodeMetadata(metadata, output_);
}

void DbnEncoder::EncodeMetadata(const Metadata& metadata, IWritable* output) {
  if (metadata.version > kDbnVersion) {
    throw databento::InvalidArgumentError{
        "EncodeMetadata", "metadata",
        "Can't encode Metadata with version " + std::to_string(+metadata.version) +
            " which is greater than the maximum supported version " +
            std::to_string(+kDbnVersion)};
  }
  const detail::BaseMetadataRef base{metadata};
  std::vector<std::vector<DbnMappingIntervalRef>> intervals;
  intervals.reserve(metadata.mappings.size());
  std::vector<DbnSymbolMappingRef> mappings;
  mappings.reserve(metadata.mappings.size());
  for (const auto& mapping : metadata.mappings) {
    auto& mapping_intervals = intervals.emplace_back();
    mapping_intervals.reserve(mapping.intervals.size());
    for (const auto& interval : mapping.intervals) {
      mapping_intervals.push_back({ToYyyymmdd(interval.start_date),
                                   ToYyyymmdd(interval.end_date),
                                   detail::ToStrRef(interval.symbol)});
    }
    mappings.push_back({detail::ToStrRef(mapping.raw_symbol), mapping_intervals.data(),
                        mapping_intervals.size()});
  }
  auto ref = base.Get();
  ref.version = std::max<std::uint8_t>(1, metadata.version);
  ref.mappings = mappings.data();
  ref.mappings_len = mappings.size();
  detail::EncodeMetadataRef(ref, "EncodeMetadata", output);
}

void DbnEncoder::EncodeRecord(const Record& record, IWritable* output) {
  output->WriteAll(reinterpret_cast<const std::byte*>(&record.Header()), record.Size());
}

void DbnEncoder::EncodeRecord(const Record& record) { EncodeRecord(record, output_); }

void DbnEncoder::CheckRecordSize(std::size_t struct_size, std::size_t record_size) {
  if (struct_size != record_size) {
    throw InvalidArgumentError{
        "DbnEncoder::EncodeRecord", "record",
        "holds " + std::to_string(struct_size) + " bytes but its header describes a " +
            std::to_string(record_size) +
            "-byte record; encode the Record it was copied from instead"};
  }
}
