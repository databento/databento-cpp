#pragma once

#include <array>
#include <cstddef>  // byte, size_t
#include <cstdint>  // uint8_t, uint32_t
#include <memory>   // shared_ptr, unique_ptr
#include <optional>
#include <vector>

#include "databento/dbn.hpp"    // Metadata
#include "databento/enums.hpp"  // VersionUpgradePolicy
#include "databento/v4.hpp"     // RecordHeader
#include "databento/v4/record.hpp"
#include "databento/v4/stream_layout.hpp"

namespace databento::v4::detail {
struct CFfiDecoder;

void FreeCFfiDecoder(CFfiDecoder* decoder);

// A push-based DBN decoder backed by the DBN library that decodes DBN versions 1 to 4
// into version 4 records. Bytes are pushed in with `Space` and `Fill` or with
// `WriteAll`, and decoded metadata and records are drained out with `Process`.
// Compressed data must be decompressed before it's pushed in.
class DbnFsm {
 public:
  enum class Status : std::uint8_t {
    // More data is needed before anything else can be decoded.
    ReadMore,
    // Decoded the metadata, which `TakeMetadata` returns.
    Metadata,
    // Decoded a record, which `LastRecord` returns.
    Record,
  };

  using RecordType = v4::Record;
  static constexpr VersionUpgradePolicy kDefaultUpgradePolicy =
      VersionUpgradePolicy::UpgradeToV4;

  explicit DbnFsm(VersionUpgradePolicy upgrade_policy);
  DbnFsm(VersionUpgradePolicy upgrade_policy, std::size_t buffer_size);

  // Returns space to read up to `*length` bytes into. Call `Fill` with the number of
  // bytes read.
  std::byte* Space(std::size_t* length);
  // Indicates how many bytes were written to the space from `Space`.
  void Fill(std::size_t length);
  // Copies data in. A copying alternative to `Space` and `Fill`.
  void WriteAll(const char* data, std::size_t length);
  void WriteAll(const std::byte* data, std::size_t length);
  // Decodes what's buffered. Should be called repeatedly until it returns
  // `ReadMore`, at which point more data should be pushed in. Throws a
  // `DbnResponseError` if the input is invalid.
  Status Process();
  // Moves out the metadata from the last `Process` that returned
  // `Status::Metadata`. Throws an `Exception` if there is none.
  databento::Metadata TakeMetadata();
  // The record from the last `Process` that returned `Status::Record`. It's valid
  // until the next call to `Process`, `Space`, or `WriteAll`.
  const v4::Record& LastRecord() const { return last_record_; }
  // The number of buffered bytes that haven't been decoded.
  std::size_t UnreadBytes() const;
  // Sets whether `Process` skips framing records, such as record group headers,
  // instead of returning them. On by default.
  void SetSkipFramingRecords(bool skip_framing_records);
  // Resets to expect DBN metadata so the same decoder can decode another stream.
  void Reset();

 private:
  class RecordBatch {
   public:
    const RecordHeader** Data() { return records_.data(); }
    std::uint32_t Capacity() const {
      return static_cast<std::uint32_t>(records_.size());
    }
    void Start(std::uint32_t count) {
      count_ = count;
      drained_ = 0;
    }
    bool HasUndrained() const { return drained_ != count_; }
    const RecordHeader* Next() { return records_[drained_++]; }
    void CopyUndrained();

   private:
    std::array<const RecordHeader*, 32> records_{};
    std::uint32_t count_{};
    std::uint32_t drained_{};
    std::vector<std::uint64_t> undrained_records_;
  };

  std::unique_ptr<CFfiDecoder, void (*)(CFfiDecoder*)> decoder_;
  RecordBatch batch_;
  std::optional<databento::Metadata> metadata_;
  std::optional<StreamLayout> layout_;
  v4::Record last_record_ = v4::Record::UncheckedFromHeader(nullptr, nullptr);
};
}  // namespace databento::v4::detail
