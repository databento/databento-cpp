#pragma once

#include <cstddef>  // size_t
#include <memory>   // unique_ptr

#include "databento/dbn.hpp"
#include "databento/detail/dbn_fsm.hpp"
#include "databento/enums.hpp"  // Upgrade Policy
#include "databento/file_stream.hpp"
#include "databento/ireadable.hpp"
#include "databento/log.hpp"
#include "databento/record.hpp"  // Record

namespace databento {
namespace detail {
// DBN decoder over `Fsm`, which sets the record type. Set upgrade_policy to control
// how data from earlier DBN versions should be handled. Defaults to upgrading it to
// the record type's version.
template <typename Fsm>
class DbnDecoder {
 public:
  using RecordType = typename Fsm::RecordType;

  DbnDecoder(ILogReceiver* log_receiver, InFileStream file_stream);
  DbnDecoder(ILogReceiver* log_receiver, std::unique_ptr<IReadable> input);
  DbnDecoder(ILogReceiver* log_receiver, std::unique_ptr<IReadable> input,
             VersionUpgradePolicy upgrade_policy);

  // Should be called exactly once.
  Metadata DecodeMetadata();
  // Lifetime of returned Record is until next call to DecodeRecord. Returns
  // nullptr once the end of the input has been reached.
  const RecordType* DecodeRecord();
  // Sets whether `DecodeRecord` skips framing records, such as record group
  // headers, instead of returning them. On by default. DBN version 4 only.
  template <typename F = Fsm>
  void SetSkipFramingRecords(bool skip_framing_records) {
    fsm_.SetSkipFramingRecords(skip_framing_records);
  }

 private:
  void DetectCompression();
  std::size_t FillBuffer();

  ILogReceiver* log_receiver_;
  std::unique_ptr<IReadable> input_;
  Fsm fsm_;
};

extern template class DbnDecoder<DbnFsm>;
}  // namespace detail

using DbnDecoder = detail::DbnDecoder<detail::DbnFsm>;
}  // namespace databento
