#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>  // shared_ptr
#include <optional>
#include <string>
#include <type_traits>
#include <utility>  // move
#include <vector>

#include "databento/datetime.hpp"    // UnixNanos
#include "databento/exceptions.hpp"  // InvalidArgumentError
#include "databento/v4.hpp"          // RecordHeader
#include "databento/v4/fields.hpp"
#include "databento/v4/stream_layout.hpp"

namespace databento::v4 {
class RecordBuf;

// A view of a DBN version 4 record and the layout of the stream it came from. It's
// valid as long as the bytes it views. `ToOwned` copies the record to keep it longer.
class Record {
 public:
  // A view of the record starting at `header`, whose fields are read through
  // `layout`, which may be null. The caller must ensure `header` is aligned and
  // points to `header->Size()` bytes.
  static Record UncheckedFromHeader(const RecordHeader* header,
                                    const LayoutIndex* layout) {
    return Record{header, layout};
  }

  const RecordHeader& Header() const { return *header_; }
  // The layout of the record's stream, or `nullptr` if it has none.
  const LayoutIndex* Layout() const { return layout_; }
  // The size of the record in bytes, including extension fields.
  std::size_t Size() const { return header_->Size(); }
  // The primary timestamp of the record, or `ts_event` if the record type has none.
  UnixNanos IndexTs() const;
  // How the stream lays out this record's type, or `std::nullopt` if it doesn't
  // describe it.
  std::optional<v4::Verdict> Verdict() const;

  template <typename T>
  bool Holds() const {
    AssertIsV4Record<T>();
    return T::HasRType(header_->rtype);
  }
  // The record as `T`, or `nullptr` if it has another rtype, its stream's layout
  // doesn't match `T`'s, or it's too short.
  template <typename T>
  const T* GetIf() const {
    if (!Holds<T>() || CastFailureReason(sizeof(T)) != nullptr) {
      return nullptr;
    }
    return reinterpret_cast<const T*>(header_);
  }
  template <typename T>
  const T& Get() const {
    if (!Holds<T>()) {
      throw InvalidArgumentError{
          "Get", "T", "rtype mismatch, found rtype " + std::to_string(header_->rtype)};
    }
    if (const char* failure = CastFailureReason(sizeof(T))) {
      throw InvalidArgumentError{"Get", "T", std::string{"record "} + failure};
    }
    return *reinterpret_cast<const T*>(header_);
  }

  // The value of `field`, or `std::nullopt` if the stream doesn't declare it for this
  // record's rtype with type `T`. A `std::string_view` is valid as long as the record.
  template <typename T>
  std::optional<typename FieldTraits<T>::Value> Field(v4::Field<T> field) const {
    if (layout_ == nullptr) {
      return std::nullopt;
    }
    if (const auto offset = layout_->OffsetOf(header_->rtype, field)) {
      return FieldAt(*offset);
    }
    return std::nullopt;
  }
  // The value of the field at `offset`, or `std::nullopt` if this record's stream
  // doesn't declare `offset`'s field for its rtype or the field lies past the end of
  // the record.
  template <typename T>
  std::optional<typename FieldTraits<T>::Value> FieldAt(
      const FieldOffset<T>& offset) const {
    const auto& def = offset.Def();
    if (offset.RType() != header_->rtype || layout_ == nullptr ||
        !layout_->Declares(offset) || std::size_t{def.offset} + def.size > Size()) {
      return std::nullopt;
    }
    return FieldTraits<T>::Decode(
        reinterpret_cast<const std::byte*>(header_) + def.offset, def.size, def.scale);
  }
  // The value of the field at the offset for this record's rtype, as returned by
  // `OffsetsOf`.
  template <typename T>
  std::optional<typename FieldTraits<T>::Value> FieldAt(
      const std::vector<FieldOffset<T>>& offsets) const {
    for (const auto& offset : offsets) {
      if (offset.RType() == header_->rtype) {
        return FieldAt(offset);
      }
    }
    return std::nullopt;
  }

  // Copies the record and shares its layout so it can outlive the view.
  RecordBuf ToOwned() const;

 private:
  Record(const RecordHeader* header, const LayoutIndex* layout)
      : header_{header}, layout_{layout} {}

  const char* CastFailureReason(std::size_t size) const {
    constexpr auto kTooShort =
        "has insufficient length, may be an earlier version of this record";
    if (const auto* record_layout =
            layout_ == nullptr ? nullptr : layout_->FindRecordLayout(header_->rtype)) {
      if (record_layout->verdict != v4::Verdict::Compiled) {
        return "doesn't match the compiled layout";
      }
      if (size > record_layout->record_size) {
        return kTooShort;
      }
    }
    return Size() < size ? kTooShort : nullptr;
  }

  template <typename T>
  static constexpr void AssertIsV4Record() {
    static_assert(std::is_same_v<decltype(T::hd), RecordHeader>,
                  "must be a DBN version 4 record struct from databento::v4");
  }

  const RecordHeader* header_;
  const LayoutIndex* layout_;
};

// An owned copy of a DBN version 4 record and its stream's layout.
class RecordBuf {
 public:
  explicit RecordBuf(const Record& rec);

  // A view of the owned record, valid as long as this buffer.
  Record View() const& {
    return Record::UncheckedFromHeader(
        reinterpret_cast<const RecordHeader*>(buffer_.data()), layout_.get());
  }
  Record View() const&& = delete;

 private:
  std::vector<std::uint64_t> buffer_;
  std::shared_ptr<const LayoutIndex> layout_;
};
}  // namespace databento::v4
