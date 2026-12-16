#pragma once

#include <filesystem>  // path
#include <functional>  // function
#include <memory>      // unique_ptr

#include "databento/dbn.hpp"          // DecodeMetadata
#include "databento/dbn_decoder.hpp"  // detail::DbnDecoder
#include "databento/enums.hpp"        // VersionUpgradePolicy
#include "databento/ireadable.hpp"
#include "databento/log.hpp"
#include "databento/record.hpp"
#include "databento/symbol_map.hpp"  // TsSymbolMap
#include "databento/timeseries.hpp"  // KeepGoing, MetadataCallback

namespace databento {
namespace detail {
// A reader for DBN data from files or streams. This class provides both a callback API
// similar to `LiveThreaded` for live data as well as a blocking API similar to that of
// `LiveBlocking`. Only one API should be used on a given instance.
template <typename Fsm>
class DbnStore {
 public:
  using RecordType = typename Fsm::RecordType;
  using RecordCallback = std::function<KeepGoing(const RecordType&)>;

  explicit DbnStore(const std::filesystem::path& file_path);
  DbnStore(ILogReceiver* log_receiver, const std::filesystem::path& file_path,
           VersionUpgradePolicy upgrade_policy);
  DbnStore(ILogReceiver* log_receiver, std::unique_ptr<IReadable> input,
           VersionUpgradePolicy upgrade_policy);

  // Callback API: calling Replay consumes the input.
  void Replay(const MetadataCallback& metadata_callback,
              const RecordCallback& record_callback);
  void Replay(const RecordCallback& record_callback);

  // Blocking API
  const databento::Metadata& GetMetadata();
  // Returns the next record or `nullptr` if there are no remaining records.
  const RecordType* NextRecord();

  // Maintains a symbol map that starts with the metadata's symbology and, in DBN
  // version 4, updates with each record group's, consuming the record group headers.
  // Returns the map, which is current for each record as it's returned, so its
  // symbols are valid until the next record. Call before decoding any records.
  const TsSymbolMap& UseSymbolMap();

 private:
  void MaybeDecodeMetadata();
  const RecordType* DecodeRecord();

  DbnDecoder<Fsm> decoder_;
  databento::Metadata metadata_{};
  bool has_decoded_metadata_{false};
  TsSymbolMap symbol_map_;
  bool is_using_symbol_map_{false};
};

extern template class DbnStore<DbnFsm>;
}  // namespace detail

using DbnStore = detail::DbnStore<detail::DbnFsm>;
}  // namespace databento
