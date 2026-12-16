#include "databento/v4/stream_layout.hpp"

#include <dbn/dbn.h>

#include <algorithm>  // find, find_if
#include <atomic>
#include <cstdint>
#include <memory>  // shared_ptr, unique_ptr
#include <string>
#include <utility>  // move
#include <vector>

#include "databento/exceptions.hpp"  // DbnResponseError
#include "databento/v4/fields.hpp"
#include "v4/detail/layout_decoder.hpp"

namespace databento::v4 {
namespace {
std::uint64_t NextStreamId() {
  static std::atomic<std::uint64_t> next{0};
  return next.fetch_add(1, std::memory_order_relaxed);
}
}  // namespace

LayoutIndex::LayoutIndex(
    std::vector<RecordLayout> record_layouts,
    std::vector<std::vector<detail::ResolvedField>> resolved_fields)
    : stream_id_{NextStreamId()},
      record_layouts_{std::move(record_layouts)},
      resolved_fields_{std::move(resolved_fields)} {
  rtypes_.reserve(record_layouts_.size());
  for (const auto& record_layout : record_layouts_) {
    rtypes_.push_back(record_layout.rtype);
  }
}

bool LayoutIndex::DeclaresDef(std::uint16_t rtype, const FieldDef& def) const {
  const auto* record_layout = FindRecordLayout(rtype);
  if (record_layout == nullptr) {
    return false;
  }
  const auto& defs = record_layout->field_defs;
  return std::find(defs.begin(), defs.end(), def) != defs.end();
}

namespace detail {
namespace {
template <typename T>
FieldTraits<T> TraitsOf(Field<T> field);

FieldDef ToFieldDef(const DbnFieldDef& def) {
  return {def.field_id, def.offset,    def.size, def.type_id,
          def.flags,    def.def_index, def.scale};
}

RecordLayout DecodeRecordLayout(const DbnStreamLayoutInfo* info, std::size_t index) {
  DbnRecordLayoutInfo record{};
  if (!DbnStreamLayoutInfo_record_layout(info, index, &record)) {
    throw DbnResponseError{"Failed to read the stream layout"};
  }
  RecordLayout res{record.rtype,
                   static_cast<Schema>(record.schema),
                   record.base_record_size,
                   record.record_size,
                   static_cast<Verdict>(record.verdict),
                   record.has_compiled_hash,
                   record.layout_hash,
                   {},
                   {}};
  res.field_defs.reserve(record.fields_count);
  res.field_names.reserve(record.fields_count);
  for (std::size_t i = 0; i < record.fields_count; ++i) {
    DbnFieldDef def{};
    const auto name = DbnStreamLayoutInfo_field(info, index, i, &def);
    res.field_defs.emplace_back(ToFieldDef(def));
    res.field_names.emplace_back(name.data, name.len);
  }
  return res;
}

std::vector<std::byte> EncodeLayout(const DbnStreamLayoutInfo* info) {
  std::vector<std::byte> res(DbnStreamLayoutInfo_encoded_size(info));
  DbnEncodeError error{};
  if (DbnStreamLayoutInfo_encode(info, reinterpret_cast<std::uint8_t*>(res.data()),
                                 res.size(), &error) < 0) {
    throw DbnResponseError{std::string{"Failed to encode the stream layout: "} +
                           DbnEncodeError_str(error)};
  }
  return res;
}
}  // namespace

std::optional<StreamLayout> DecodeStreamLayout(const DbnMetadata* metadata) {
  const std::unique_ptr<DbnStreamLayoutInfo, void (*)(DbnStreamLayoutInfo*)> info{
      DbnMetadata_layout(metadata), DbnStreamLayoutInfo_free};
  if (info == nullptr) {
    return std::nullopt;
  }
  const auto count = DbnStreamLayoutInfo_record_layouts_count(info.get());
  std::vector<RecordLayout> record_layouts;
  record_layouts.reserve(count);
  std::vector<std::vector<ResolvedField>> all_resolved_fields(count);
  for (std::size_t i = 0; i < count; ++i) {
    const auto& record_layout =
        record_layouts.emplace_back(DecodeRecordLayout(info.get(), i));
    auto& resolved_fields = all_resolved_fields[i];
    fields::ForEachField([&](auto field) {
      using Traits = decltype(TraitsOf(field));
      const auto& defs = record_layout.field_defs;
      const auto def = std::find_if(defs.begin(), defs.end(), [&](const FieldDef& d) {
        return d.field_id == field.id;
      });
      if (def == defs.end()) {
        return;
      }
      const auto offset = DbnStreamLayoutInfo_offset_of(
          info.get(), record_layout.rtype, field.id, Traits::kTypeId,
          Traits::kArrayWireSize,
          {Traits::kLabelName.data(), Traits::kLabelName.size()});
      if (offset >= 0) {
        resolved_fields.push_back({field.id, Traits::kTypeId, Traits::kArrayWireSize,
                                   Traits::kLabelName, *def});
      }
    });
  }
  return StreamLayout{std::make_shared<const LayoutIndex>(
                          std::move(record_layouts), std::move(all_resolved_fields)),
                      EncodeLayout(info.get())};
}
}  // namespace detail
}  // namespace databento::v4
