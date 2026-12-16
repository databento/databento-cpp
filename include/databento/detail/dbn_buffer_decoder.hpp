#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <ostream>

#include "databento/detail/buffer.hpp"
#include "databento/detail/dbn_fsm.hpp"
#include "databento/detail/zstd_stream.hpp"
#include "databento/enums.hpp"
#include "databento/timeseries.hpp"

namespace databento::detail {
template <typename Fsm>
class DbnBufferDecoder {
 public:
  using RecordCallback = std::function<KeepGoing(const typename Fsm::RecordType&)>;

  // The instance cannot outlive the lifetime of these references.
  DbnBufferDecoder(VersionUpgradePolicy upgrade_policy,
                   const MetadataCallback& metadata_callback,
                   const RecordCallback& record_callback)
      : metadata_callback_{metadata_callback},
        record_callback_{record_callback},
        zstd_stream_{std::make_unique<Buffer>()},
        zstd_buffer_{static_cast<Buffer*>(zstd_stream_.Input())},
        fsm_{upgrade_policy} {}

  KeepGoing Process(const char* data, std::size_t length);

  std::size_t UnreadBytes() const { return fsm_.UnreadBytes(); }

 private:
  const MetadataCallback& metadata_callback_;
  const RecordCallback& record_callback_;
  ZstdDecodeStream zstd_stream_;
  Buffer* zstd_buffer_;
  Fsm fsm_;
};

template <typename Fsm>
std::ostream& operator<<(std::ostream& stream, const DbnBufferDecoder<Fsm>& buffer);

extern template class DbnBufferDecoder<DbnFsm>;
}  // namespace databento::detail
