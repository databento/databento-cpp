#include "databento/v4/detail/dbn_fsm.hpp"

#include <dbn/dbn.h>

#include <algorithm>  // max
#include <cstdint>    // uintptr_t
#include <cstring>    // memmove
#include <memory>     // unique_ptr
#include <utility>    // move
#include <vector>

#include "databento/constants.hpp"   // kMaxRecordLen
#include "databento/exceptions.hpp"  // DbnResponseError, InvalidArgumentError
#include "detail/dbn_metadata.hpp"
#include "v4/detail/layout_decoder.hpp"

using databento::v4::detail::DbnFsm;

namespace {
DbnV4Decoder* AsDecoder(databento::v4::detail::CFfiDecoder* decoder) {
  return reinterpret_cast<DbnV4Decoder*>(decoder);
}

std::vector<databento::SymbolInterval> DecodeIntervals(const DbnMetadata* ffi) {
  const auto count = DbnMetadata_intervals_count(ffi);
  std::vector<databento::SymbolInterval> res;
  res.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    DbnSymbolIntervalRef interval{};
    DbnMetadata_interval(ffi, i, &interval);
    res.emplace_back(databento::detail::ToSymbolInterval(interval));
  }
  return res;
}

databento::v4::detail::CFfiDecoder* Create(
    databento::VersionUpgradePolicy upgrade_policy, std::size_t buffer_size) {
  DbnV4DecoderOptions options{};
  options.upgrade_policy = static_cast<std::uint8_t>(upgrade_policy);
  options.buffer_size =
      buffer_size == 0 ? 0 : std::max(buffer_size, databento::kMaxRecordLen);
  DbnDecoderError error{};
  auto* decoder = DbnV4Decoder_create(&options, &error);
  if (decoder == nullptr) {
    throw databento::InvalidArgumentError{
        "v4::DbnFsm::DbnFsm", "upgrade_policy",
        databento::detail::DecoderErrorMessage(error)};
  }
  return reinterpret_cast<databento::v4::detail::CFfiDecoder*>(decoder);
}
}  // namespace

void databento::v4::detail::FreeCFfiDecoder(CFfiDecoder* decoder) {
  DbnV4Decoder_free(AsDecoder(decoder));
}

DbnFsm::DbnFsm(VersionUpgradePolicy upgrade_policy) : DbnFsm{upgrade_policy, 0} {}

DbnFsm::DbnFsm(VersionUpgradePolicy upgrade_policy, std::size_t buffer_size)
    : decoder_{Create(upgrade_policy, buffer_size), FreeCFfiDecoder} {}

std::byte* DbnFsm::Space(std::size_t* length) {
  if (batch_.HasUndrained()) {
    batch_.CopyUndrained();
  }
  return reinterpret_cast<std::byte*>(
      DbnV4Decoder_space(AsDecoder(decoder_.get()), length));
}

void DbnFsm::Fill(std::size_t length) {
  DbnV4Decoder_fill(AsDecoder(decoder_.get()), length);
}

void DbnFsm::WriteAll(const char* data, std::size_t length) {
  WriteAll(reinterpret_cast<const std::byte*>(data), length);
}

void DbnFsm::WriteAll(const std::byte* data, std::size_t length) {
  if (batch_.HasUndrained()) {
    batch_.CopyUndrained();
  }
  DbnV4Decoder_write_all(AsDecoder(decoder_.get()),
                         reinterpret_cast<const std::uint8_t*>(data), length);
}

DbnFsm::Status DbnFsm::Process() {
  if (!batch_.HasUndrained()) {
    const auto outcome = DbnV4Decoder_process_many(
        AsDecoder(decoder_.get()),
        reinterpret_cast<const DbnV4RecordHeader**>(batch_.Data()), batch_.Capacity());
    switch (outcome.status) {
      case DbnProcessStatus_ReadMore: {
        return Status::ReadMore;
      }
      case DbnProcessStatus_Metadata: {
        const std::unique_ptr<DbnMetadata, void (*)(DbnMetadata*)> owned{
            DbnV4Decoder_take_metadata(AsDecoder(decoder_.get())), DbnMetadata_free};
        auto metadata = databento::detail::DecodeBaseMetadata(owned.get());
        metadata.intervals = DecodeIntervals(owned.get());
        metadata.layout = DecodeStreamLayout(owned.get());
        layout_ = metadata.layout;
        metadata_ = std::move(metadata);
        return Status::Metadata;
      }
      case DbnProcessStatus_Record: {
        batch_.Start(outcome.count);
        break;
      }
      case DbnProcessStatus_Error:
      default: {
        const char* error = DbnV4Decoder_last_error(AsDecoder(decoder_.get()));
        throw DbnResponseError{error == nullptr ? "Failed to decode DBN" : error};
      }
    }
  }
  const auto* header = batch_.Next();
  if (reinterpret_cast<std::uintptr_t>(header) % alignof(RecordHeader) != 0) {
    throw DbnResponseError{"Decoded a misaligned record"};
  }
  last_record_ = v4::Record::UncheckedFromHeader(
      header, layout_.has_value() ? &layout_->Index() : nullptr);
  return Status::Record;
}

void DbnFsm::SetSkipFramingRecords(bool skip_framing_records) {
  DbnV4Decoder_set_skip_framing_records(AsDecoder(decoder_.get()),
                                        skip_framing_records);
}

void DbnFsm::RecordBatch::CopyUndrained() {
  std::size_t size{};
  for (auto i = drained_; i < count_; ++i) {
    size += records_[i]->Size();
  }
  const auto words = (size + sizeof(std::uint64_t) - 1) / sizeof(std::uint64_t);
  if (undrained_records_.size() < words) {
    undrained_records_.resize(words);
  }
  auto* dest = reinterpret_cast<std::byte*>(undrained_records_.data());
  for (auto i = drained_; i < count_; ++i) {
    const auto rec_size = records_[i]->Size();
    std::memmove(dest, records_[i], rec_size);
    records_[i] = reinterpret_cast<const RecordHeader*>(dest);
    dest += rec_size;
  }
}

databento::Metadata DbnFsm::TakeMetadata() {
  if (!metadata_.has_value()) {
    throw Exception{"No decoded metadata to take"};
  }
  auto metadata = std::move(*metadata_);
  metadata_.reset();
  return metadata;
}

std::size_t DbnFsm::UnreadBytes() const {
  std::size_t length{};
  DbnV4Decoder_data(AsDecoder(decoder_.get()), &length);
  return length;
}

void DbnFsm::Reset() {
  DbnV4Decoder_reset(AsDecoder(decoder_.get()));
  metadata_.reset();
  layout_.reset();
  last_record_ = v4::Record::UncheckedFromHeader(nullptr, nullptr);
  batch_ = RecordBatch{};
}
