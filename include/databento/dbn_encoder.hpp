#pragma once

#include <cstddef>  // size_t
#include <cstdint>  // uint32_t

#include "databento/dbn.hpp"  // Metadata
#include "databento/iwritable.hpp"
#include "databento/record.hpp"
#include "databento/with_ts_out.hpp"

namespace databento {
class DbnEncoder {
 public:
  explicit DbnEncoder(const Metadata& metadata, IWritable* output);

  static void EncodeMetadata(const Metadata& metadata, IWritable* output);
  static void EncodeRecord(const Record& record, IWritable* output);

  template <typename R>
  void EncodeRecord(const R& record) {
    static_assert(has_header<R>::value,
                  "must be a DBN record struct with an `hd` RecordHeader field");
    CheckRecordSize(sizeof(R), record.hd.Size());
    // Safe to cast away const as EncodeRecord will not modify data
    const Record rec{const_cast<RecordHeader*>(&record.hd)};
    EncodeRecord(rec);
  }
  template <typename R>
  void EncodeRecord(const WithTsOut<R> record) {
    static_assert(has_header<R>::value,
                  "must be a DBN record struct with an `hd` RecordHeader field");
    CheckRecordSize(sizeof(record), record.rec.hd.Size());
    // Safe to cast away const as EncodeRecord will not modify data
    const Record rec{const_cast<RecordHeader*>(&record.rec.hd)};
    EncodeRecord(rec);
  }
  void EncodeRecord(const Record& record);

 private:
  static std::pair<std::uint32_t, std::uint32_t> CalcLength(const Metadata& metadata);
  static void CheckRecordSize(std::size_t struct_size, std::size_t record_size);

  IWritable* output_;
};
}  // namespace databento
