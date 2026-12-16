#pragma once

#include <cstddef>  // size_t
#include <cstdint>
#include <type_traits>  // is_same_v
#include <vector>

#include "databento/datetime.hpp"  // UnixNanos
#include "databento/dbn.hpp"       // Metadata, SymbolInterval
#include "databento/iwritable.hpp"
#include "databento/v4.hpp"  // RecordHeader
#include "databento/v4/record.hpp"
#include "databento/v4/stream_layout.hpp"

namespace databento::v4 {
// Encodes a DBN version 4 stream whose records match the layout in its metadata.
class DbnEncoder {
 public:
  // Encodes `metadata`, which must have a `layout`.
  DbnEncoder(const Metadata& metadata, IWritable* output);

  // Encodes a record whose size matches its rtype's in the layout. Framing records
  // are encoded as is.
  void EncodeRecord(const Record& record);
  // Encodes a record struct, whose rtype the layout must describe exactly as the
  // struct, with no extension fields.
  template <typename R>
  void EncodeRecord(const R& record) {
    static_assert(std::is_same_v<decltype(R::hd), RecordHeader>,
                  "must be a DBN version 4 record struct from databento::v4");
    CheckStruct(record.hd, sizeof(R));
    Write(&record.hd, sizeof(R));
  }
  // Encodes a record group header: the symbol intervals that apply from `start_ts`.
  void EncodeRecordGroup(UnixNanos start_ts,
                         const std::vector<SymbolInterval>& intervals);

 private:
  const RecordLayout& FindRecordLayout(std::uint16_t rtype) const;
  void CheckStruct(const RecordHeader& header, std::size_t struct_size) const;
  void Write(const RecordHeader* header, std::size_t size);

  IWritable* output_;
  StreamLayout layout_;
};
}  // namespace databento::v4
