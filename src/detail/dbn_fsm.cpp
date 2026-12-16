#include "databento/detail/dbn_fsm.hpp"

#include <dbn/dbn.h>

#include <algorithm>  // max
#include <cstring>    // memmove
#include <optional>
#include <utility>  // move

#include "databento/exceptions.hpp"  // DbnResponseError, InvalidArgumentError
#include "detail/dbn_metadata.hpp"

using databento::detail::DbnFsm;

namespace {
// The DBN library's decoder, which the header only knows as an opaque type
DbnDecoder* AsDecoder(databento::detail::CFfiDecoder* decoder) {
  return reinterpret_cast<DbnDecoder*>(decoder);
}

databento::detail::CFfiDecoder* Create(databento::VersionUpgradePolicy upgrade_policy,
                                       std::size_t buffer_size) {
  DbnDecoderOptions options{};
  options.upgrade_policy = static_cast<std::uint8_t>(upgrade_policy);
  // `Space` can only return space for the largest record if the buffer is at
  // least that big
  options.buffer_size =
      buffer_size == 0 ? 0 : std::max(buffer_size, databento::kMaxRecordLen);
  DbnDecoderError error{};
  auto* decoder = DbnDecoder_create(&options, &error);
  if (decoder == nullptr) {
    throw databento::InvalidArgumentError{
        "DbnFsm::DbnFsm", "upgrade_policy",
        databento::detail::DecoderErrorMessage(error)};
  }
  return reinterpret_cast<databento::detail::CFfiDecoder*>(decoder);
}
}  // namespace

void databento::detail::FreeCFfiDecoder(CFfiDecoder* decoder) {
  DbnDecoder_free(AsDecoder(decoder));
}

// A `buffer_size` of 0 leaves the buffer size to the DBN library
DbnFsm::DbnFsm(VersionUpgradePolicy upgrade_policy) : DbnFsm{upgrade_policy, 0} {}

DbnFsm::DbnFsm(VersionUpgradePolicy upgrade_policy, std::size_t buffer_size)
    : decoder_{Create(upgrade_policy, buffer_size), FreeCFfiDecoder} {}

std::byte* DbnFsm::Space(std::size_t* length) {
  if (batch_.HasUndrained()) {
    batch_.CopyUndrained();
  }
  return reinterpret_cast<std::byte*>(
      DbnDecoder_space(AsDecoder(decoder_.get()), length));
}

void DbnFsm::Fill(std::size_t length) {
  DbnDecoder_fill(AsDecoder(decoder_.get()), length);
}

void DbnFsm::WriteAll(const char* data, std::size_t length) {
  if (batch_.HasUndrained()) {
    batch_.CopyUndrained();
  }
  DbnDecoder_write_all(AsDecoder(decoder_.get()),
                       reinterpret_cast<const std::uint8_t*>(data), length);
}

void DbnFsm::WriteAll(const std::byte* data, std::size_t length) {
  if (batch_.HasUndrained()) {
    batch_.CopyUndrained();
  }
  DbnDecoder_write_all(AsDecoder(decoder_.get()),
                       reinterpret_cast<const std::uint8_t*>(data), length);
}

DbnFsm::Status DbnFsm::Process() {
  if (!batch_.HasUndrained()) {
    const auto outcome = DbnDecoder_process_many(
        AsDecoder(decoder_.get()),
        reinterpret_cast<const DbnRecordHeader**>(batch_.Data()), batch_.Capacity());
    switch (outcome.status) {
      case DbnProcessStatus_ReadMore: {
        return Status::ReadMore;
      }
      case DbnProcessStatus_Metadata: {
        const std::unique_ptr<DbnMetadata, void (*)(DbnMetadata*)> owned{
            DbnDecoder_take_metadata(AsDecoder(decoder_.get())), DbnMetadata_free};
        metadata_ = DecodeBaseMetadata(owned.get());
        return Status::Metadata;
      }
      case DbnProcessStatus_Record: {
        batch_.Start(outcome.count);
        break;
      }
      case DbnProcessStatus_Error:
      default: {
        const char* error = DbnDecoder_last_error(AsDecoder(decoder_.get()));
        throw DbnResponseError{error == nullptr ? "Failed to decode DBN" : error};
      }
    }
  }
  // TODO(cg): change Record to wrap const RecordHeader
  // The decoder owns the record, which stays valid until the buffer is next
  // mutated. The C API returns it as const, but Record wraps a mutable header.
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
  last_record_ = Record{const_cast<RecordHeader*>(batch_.Next())};
  return Status::Record;
}

void DbnFsm::RecordBatch::CopyUndrained() {
  std::size_t size{};
  for (auto i = drained_; i < count_; ++i) {
    size += records_[i]->Size();
  }
  if (undrained_records_.size() < size) {
    undrained_records_.resize(size);
  }
  auto* dest = undrained_records_.data();
  for (auto i = drained_; i < count_; ++i) {
    const auto rec_size = records_[i]->Size();
    // Not `memcpy` because when this runs again before the batch is drained, the
    // records are already in `undrained_records_` and can overlap `dest`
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
  DbnDecoder_data(AsDecoder(decoder_.get()), &length);
  return length;
}

void DbnFsm::Reset() {
  DbnDecoder_reset(AsDecoder(decoder_.get()));
  metadata_.reset();
  last_record_ = Record{nullptr};
  batch_ = RecordBatch{};
}
