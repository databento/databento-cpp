#include "databento/v4/dbn_encoder.hpp"

#include <dbn/dbn.h>

#include <string>
#include <vector>

#include "databento/exceptions.hpp"       // InvalidArgumentError
#include "databento/v4/record_group.hpp"  // IsFramingRType
#include "detail/dbn_metadata.hpp"  // BaseMetadataRef, EncodeMetadataRef, ToStrRef

using databento::v4::DbnEncoder;

namespace {
const databento::v4::StreamLayout& RequireLayout(const databento::Metadata& metadata) {
  if (!metadata.layout.has_value()) {
    throw databento::InvalidArgumentError{"v4::DbnEncoder::DbnEncoder", "metadata",
                                          "has no layout"};
  }
  return *metadata.layout;
}

std::vector<DbnSymbolIntervalRef> ToIntervalRefs(
    const std::vector<databento::SymbolInterval>& intervals) {
  std::vector<DbnSymbolIntervalRef> res;
  res.reserve(intervals.size());
  for (const auto& interval : intervals) {
    res.push_back({interval.start_ts.time_since_epoch().count(),
                   interval.end_ts.time_since_epoch().count(), interval.instrument_id,
                   databento::detail::ToStrRef(interval.stype_in_symbol),
                   databento::detail::ToStrRef(interval.stype_out_symbol)});
  }
  return res;
}
}  // namespace

DbnEncoder::DbnEncoder(const Metadata& metadata, IWritable* output)
    : output_{output}, layout_{RequireLayout(metadata)} {
  const databento::detail::BaseMetadataRef base{metadata};
  const auto intervals = ToIntervalRefs(metadata.intervals);
  const auto& layout = layout_.Encoded();
  const DbnV4MetadataRef ref{base.Get(),
                             static_cast<std::uint16_t>(metadata.symbol_cstr_len),
                             intervals.data(),
                             intervals.size(),
                             reinterpret_cast<const std::uint8_t*>(layout.data()),
                             layout.size()};
  databento::detail::EncodeMetadataRef(ref, "v4::DbnEncoder::DbnEncoder", output_);
}

void DbnEncoder::EncodeRecord(const Record& record) {
  const auto& header = record.Header();
  if (!IsFramingRType(header.rtype)) {
    const auto& record_layout = FindRecordLayout(header.rtype);
    if (record.Size() != record_layout.record_size) {
      throw InvalidArgumentError{
          "v4::DbnEncoder::EncodeRecord", "record",
          "is " + std::to_string(record.Size()) + " bytes, but rtype " +
              std::to_string(header.rtype) + " is " +
              std::to_string(record_layout.record_size) + " bytes in the layout"};
    }
  }
  Write(&header, record.Size());
}

void DbnEncoder::EncodeRecordGroup(UnixNanos start_ts,
                                   const std::vector<SymbolInterval>& intervals) {
  const auto refs = ToIntervalRefs(intervals);
  DbnEncodeError error{};
  const auto size = DbnRecordGroup_encoded_size(refs.data(), refs.size(), &error);
  if (size < 0) {
    throw InvalidArgumentError{"v4::DbnEncoder::EncodeRecordGroup", "intervals",
                               DbnEncodeError_str(error)};
  }
  std::vector<std::byte> encoded(static_cast<std::size_t>(size));
  if (DbnRecordGroup_encode(start_ts.time_since_epoch().count(), refs.data(),
                            refs.size(),
                            reinterpret_cast<std::uint8_t*>(encoded.data()),
                            encoded.size(), &error) < 0) {
    throw InvalidArgumentError{"v4::DbnEncoder::EncodeRecordGroup", "start_ts",
                               DbnEncodeError_str(error)};
  }
  output_->WriteAll(encoded.data(), encoded.size());
}

const databento::v4::RecordLayout& DbnEncoder::FindRecordLayout(
    std::uint16_t rtype) const {
  if (const auto* record_layout = layout_.Index().FindRecordLayout(rtype)) {
    return *record_layout;
  }
  throw InvalidArgumentError{
      "v4::DbnEncoder::EncodeRecord", "record",
      "has rtype " + std::to_string(rtype) + ", which the layout doesn't describe"};
}

void DbnEncoder::CheckStruct(const RecordHeader& header,
                             std::size_t struct_size) const {
  if (header.Size() != struct_size) {
    throw InvalidArgumentError{
        "v4::DbnEncoder::EncodeRecord", "record",
        "holds " + std::to_string(struct_size) + " bytes but its header describes a " +
            std::to_string(header.Size()) +
            "-byte record; encode the Record it was copied from instead"};
  }
  const auto& record_layout = FindRecordLayout(header.rtype);
  if (record_layout.record_size != struct_size || !record_layout.has_compiled_hash) {
    throw InvalidArgumentError{
        "v4::DbnEncoder::EncodeRecord", "record",
        "has rtype " + std::to_string(header.rtype) +
            ", which the layout describes differently than the struct; encode a "
            "Record instead"};
  }
}

void DbnEncoder::Write(const RecordHeader* header, std::size_t size) {
  output_->WriteAll(reinterpret_cast<const std::byte*>(header), size);
}
