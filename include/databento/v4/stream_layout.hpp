#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>  // enable_shared_from_this, shared_ptr
#include <optional>
#include <string>
#include <string_view>
#include <utility>  // move
#include <vector>

#include "databento/enums.hpp"  // Schema
#include "databento/v4/detail/resolved_field.hpp"
#include "databento/v4/field_def.hpp"
#include "databento/v4/fields.hpp"

namespace databento::v4 {
// How a record type's layout in a stream relates to its compiled record struct.
enum class Verdict : std::uint8_t {
  // A compiled struct describes every base field, so records can be read through
  // it. Fields the struct doesn't name require `Record::Field`.
  Compiled = 0,
  // No compiled struct matches, so every field requires `Record::Field`.
  Dynamic = 1,
};

// The layout of one record type in a stream.
struct RecordLayout {
  std::uint16_t rtype;
  Schema schema;
  // The size in bytes of the record without extension fields.
  std::uint16_t base_record_size;
  // The size in bytes of every record of this type in the stream.
  std::uint16_t record_size;
  Verdict verdict;
  // Whether the layout is the compiled struct's, with no extension fields, so the
  // struct can be encoded into the stream.
  bool has_compiled_hash;
  std::uint64_t layout_hash;
  // Every field definition, padding included.
  std::vector<FieldDef> field_defs;
  // The name of each field in `field_defs`.
  std::vector<std::string> field_names;
};

// The location of a field of type `T` in records of one rtype, resolved from a stream
// layout.
template <typename T>
class FieldOffset {
 public:
  FieldOffset(std::uint16_t rtype, const FieldDef& def, std::uint64_t stream_id)
      : rtype_{rtype}, def_{def}, stream_id_{stream_id} {}

  std::uint16_t RType() const { return rtype_; }
  std::uint16_t Offset() const { return def_.offset; }
  std::uint16_t Size() const { return def_.size; }
  bool IsExtension() const { return def_.IsExtension(); }
  const FieldDef& Def() const { return def_; }
  // The ID of the `LayoutIndex` that resolved the offset.
  std::uint64_t StreamId() const { return stream_id_; }

 private:
  std::uint16_t rtype_;
  FieldDef def_;
  std::uint64_t stream_id_;
};

// The record layouts of a stream with the fields of the field registry resolved for
// each record type.
class LayoutIndex : public std::enable_shared_from_this<LayoutIndex> {
 public:
  // `resolved_fields` holds the resolved fields of each of `record_layouts`.
  LayoutIndex(std::vector<RecordLayout> record_layouts,
              std::vector<std::vector<detail::ResolvedField>> resolved_fields);

  const std::vector<RecordLayout>& RecordLayouts() const { return record_layouts_; }
  // The layout of `rtype`'s records, or `nullptr` if the stream carries none.
  const RecordLayout* FindRecordLayout(std::uint16_t rtype) const {
    if (const auto index = IndexOf(rtype)) {
      return &record_layouts_[*index];
    }
    return nullptr;
  }
  // Where `field` is in `rtype`'s records, or `std::nullopt` if the stream doesn't
  // declare it for `rtype` with type `T`.
  template <typename T>
  std::optional<FieldOffset<T>> OffsetOf(std::uint16_t rtype, Field<T> field) const {
    if (const auto index = IndexOf(rtype)) {
      return Resolve(*index, field);
    }
    return std::nullopt;
  }
  // Where `field` is in the records of each rtype that declares it with type `T`.
  template <typename T>
  std::vector<FieldOffset<T>> OffsetsOf(Field<T> field) const {
    std::vector<FieldOffset<T>> res;
    for (std::size_t i = 0; i < record_layouts_.size(); ++i) {
      if (auto offset = Resolve(i, field)) {
        res.emplace_back(*offset);
      }
    }
    return res;
  }
  // Whether this stream declares `offset`'s field for its rtype, including when another
  // stream resolved `offset`.
  template <typename T>
  bool Declares(const FieldOffset<T>& offset) const {
    return offset.StreamId() == stream_id_ || DeclaresDef(offset.RType(), offset.Def());
  }

 private:
  bool DeclaresDef(std::uint16_t rtype, const FieldDef& def) const;

  std::optional<std::size_t> IndexOf(std::uint16_t rtype) const {
    for (std::size_t i = 0; i < rtypes_.size(); ++i) {
      if (rtypes_[i] == rtype) {
        return i;
      }
    }
    return std::nullopt;
  }

  template <typename T>
  std::optional<FieldOffset<T>> Resolve(std::size_t index, Field<T> field) const {
    using Traits = FieldTraits<T>;
    for (const auto& resolved : resolved_fields_[index]) {
      if (resolved.field_id == field.id && resolved.type_id == Traits::kTypeId &&
          resolved.array_wire_size == Traits::kArrayWireSize &&
          resolved.label_name == Traits::kLabelName) {
        return FieldOffset<T>{record_layouts_[index].rtype, resolved.def, stream_id_};
      }
    }
    return std::nullopt;
  }

  std::uint64_t stream_id_;
  std::vector<RecordLayout> record_layouts_;
  std::vector<std::uint16_t> rtypes_;
  std::vector<std::vector<detail::ResolvedField>> resolved_fields_;
};

// The layout of every record type in a DBN version 4 stream.
class StreamLayout {
 public:
  // `encoded` is the layout `index` was built from, in its DBN wire format.
  StreamLayout(std::shared_ptr<const LayoutIndex> index, std::vector<std::byte> encoded)
      : index_{std::move(index)}, encoded_{std::move(encoded)} {}

  const LayoutIndex& Index() const { return *index_; }
  const std::vector<RecordLayout>& RecordLayouts() const {
    return index_->RecordLayouts();
  }
  template <typename T>
  std::optional<FieldOffset<T>> OffsetOf(std::uint16_t rtype, Field<T> field) const {
    return index_->OffsetOf(rtype, field);
  }
  template <typename T>
  std::vector<FieldOffset<T>> OffsetsOf(Field<T> field) const {
    return index_->OffsetsOf(field);
  }
  // The layout in its DBN wire format.
  const std::vector<std::byte>& Encoded() const { return encoded_; }

 private:
  std::shared_ptr<const LayoutIndex> index_;
  std::vector<std::byte> encoded_;
};

inline bool operator==(const StreamLayout& lhs, const StreamLayout& rhs) {
  return lhs.Encoded() == rhs.Encoded();
}
inline bool operator!=(const StreamLayout& lhs, const StreamLayout& rhs) {
  return !(lhs == rhs);
}
}  // namespace databento::v4
