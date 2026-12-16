#include "databento/v4/dbn_encoder.hpp"

#include <dbn/dbn.h>

#include <memory>  // unique_ptr
#include <string>
#include <vector>

#include "databento/exceptions.hpp"       // InvalidArgumentError
#include "databento/v4/record_group.hpp"  // IsFramingRType

using databento::v4::DbnEncoder;

namespace {
const databento::v4::StreamLayout& RequireLayout(const databento::Metadata& metadata) {
  if (!metadata.layout.has_value()) {
    throw databento::InvalidArgumentError{"v4::DbnEncoder::DbnEncoder", "metadata",
                                          "has no layout"};
  }
  return *metadata.layout;
}

DbnStrRef ToStrRef(const std::string& str) { return {str.data(), str.size()}; }

std::vector<DbnStrRef> ToStrRefs(const std::vector<std::string>& strs) {
  std::vector<DbnStrRef> res;
  res.reserve(strs.size());
  for (const auto& str : strs) {
    res.emplace_back(ToStrRef(str));
  }
  return res;
}

std::vector<DbnSymbolIntervalRef> ToIntervalRefs(
    const std::vector<databento::SymbolInterval>& intervals) {
  std::vector<DbnSymbolIntervalRef> res;
  res.reserve(intervals.size());
  for (const auto& interval : intervals) {
    res.push_back({interval.start_ts.time_since_epoch().count(),
                   interval.end_ts.time_since_epoch().count(), interval.instrument_id,
                   ToStrRef(interval.stype_in_symbol),
                   ToStrRef(interval.stype_out_symbol)});
  }
  return res;
}

void ThrowEncodeError(const char* method, DbnEncodeError error) {
  throw databento::InvalidArgumentError{method, "metadata", DbnEncodeError_str(error)};
}
}  // namespace

DbnEncoder::DbnEncoder(const Metadata& metadata, IWritable* output)
    : output_{output}, layout_{RequireLayout(metadata)} {
  const auto symbols = ToStrRefs(metadata.symbols);
  const auto partial = ToStrRefs(metadata.partial);
  const auto not_found = ToStrRefs(metadata.not_found);
  const auto intervals = ToIntervalRefs(metadata.intervals);
  const auto& layout = layout_.Encoded();
  DbnV4MetadataRef metadata_ref{};
  metadata_ref.base.version = metadata.version;
  metadata_ref.base.dataset = ToStrRef(metadata.dataset);
  metadata_ref.base.schema = metadata.schema.has_value()
                                 ? static_cast<std::uint16_t>(*metadata.schema)
                                 : DbnNULL_SCHEMA;
  metadata_ref.base.start = metadata.start.time_since_epoch().count();
  metadata_ref.base.end = metadata.end.time_since_epoch().count();
  metadata_ref.base.limit = metadata.limit;
  metadata_ref.base.stype_in = metadata.stype_in.has_value()
                                   ? static_cast<std::uint8_t>(*metadata.stype_in)
                                   : DbnNULL_STYPE;
  metadata_ref.base.stype_out = static_cast<std::uint8_t>(metadata.stype_out);
  metadata_ref.base.ts_out = metadata.ts_out;
  metadata_ref.base.symbols = symbols.data();
  metadata_ref.base.symbols_len = symbols.size();
  metadata_ref.base.partial = partial.data();
  metadata_ref.base.partial_len = partial.size();
  metadata_ref.base.not_found = not_found.data();
  metadata_ref.base.not_found_len = not_found.size();
  metadata_ref.symbol_cstr_len = static_cast<std::uint16_t>(metadata.symbol_cstr_len);
  metadata_ref.intervals = intervals.data();
  metadata_ref.intervals_len = intervals.size();
  metadata_ref.layout = reinterpret_cast<const std::uint8_t*>(layout.data());
  metadata_ref.layout_len = layout.size();

  DbnEncodeError error{};
  const std::unique_ptr<DbnMetadata, void (*)(DbnMetadata*)> ffi{
      DbnV4Metadata_from_ref(&metadata_ref, &error), DbnMetadata_free};
  if (ffi == nullptr) {
    ThrowEncodeError("v4::DbnEncoder::DbnEncoder", error);
  }
  const auto size = DbnMetadata_encoded_size(ffi.get(), &error);
  if (size < 0) {
    ThrowEncodeError("v4::DbnEncoder::DbnEncoder", error);
  }
  std::vector<std::byte> encoded(static_cast<std::size_t>(size));
  if (DbnMetadata_encode(ffi.get(), reinterpret_cast<std::uint8_t*>(encoded.data()),
                         encoded.size(), &error) < 0) {
    ThrowEncodeError("v4::DbnEncoder::DbnEncoder", error);
  }
  output_->WriteAll(encoded.data(), encoded.size());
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
