#include "databento/dbn_store.hpp"

#include <memory>       // unique_ptr
#include <type_traits>  // is_same_v
#include <utility>      // move

#include "databento/file_stream.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"
#include "databento/v4/record.hpp"
#include "databento/v4/record_group.hpp"  // IsFramingRType, RecordGroup

namespace databento {
template <typename Fsm>
detail::DbnStore<Fsm>::DbnStore(const std::filesystem::path& file_path)
    : decoder_{ILogReceiver::Default(), InFileStream{file_path}} {}

template <typename Fsm>
detail::DbnStore<Fsm>::DbnStore(ILogReceiver* log_receiver,
                                const std::filesystem::path& file_path,
                                VersionUpgradePolicy upgrade_policy)
    : decoder_{log_receiver, std::make_unique<InFileStream>(file_path),
               upgrade_policy} {}

template <typename Fsm>
detail::DbnStore<Fsm>::DbnStore(ILogReceiver* log_receiver,
                                std::unique_ptr<IReadable> input,
                                VersionUpgradePolicy upgrade_policy)
    : decoder_{log_receiver, std::move(input), upgrade_policy} {}

template <typename Fsm>
void detail::DbnStore<Fsm>::Replay(const MetadataCallback& metadata_callback,
                                   const RecordCallback& record_callback) {
  MaybeDecodeMetadata();
  if (metadata_callback) {
    metadata_callback(Metadata{metadata_});
  }
  const RecordType* record;
  while ((record = DecodeRecord()) != nullptr) {
    if (record_callback(*record) == KeepGoing::Stop) {
      break;
    }
  }
}

template <typename Fsm>
void detail::DbnStore<Fsm>::Replay(const RecordCallback& record_callback) {
  Replay({}, record_callback);
}

template <typename Fsm>
const Metadata& detail::DbnStore<Fsm>::GetMetadata() {
  MaybeDecodeMetadata();
  return metadata_;
}

template <typename Fsm>
auto detail::DbnStore<Fsm>::NextRecord() -> const RecordType* {
  MaybeDecodeMetadata();
  return DecodeRecord();
}

template <typename Fsm>
const TsSymbolMap& detail::DbnStore<Fsm>::UseSymbolMap() {
  if constexpr (std::is_same_v<RecordType, v4::Record>) {
    decoder_.SetSkipFramingRecords(false);
  }
  is_using_symbol_map_ = true;
  if (has_decoded_metadata_) {
    symbol_map_ = TsSymbolMap{metadata_};
  }
  return symbol_map_;
}

template <typename Fsm>
void detail::DbnStore<Fsm>::MaybeDecodeMetadata() {
  if (!has_decoded_metadata_) {
    metadata_ = decoder_.DecodeMetadata();
    has_decoded_metadata_ = true;
    if (is_using_symbol_map_) {
      symbol_map_ = TsSymbolMap{metadata_};
    }
  }
}

template <typename Fsm>
auto detail::DbnStore<Fsm>::DecodeRecord() -> const RecordType* {
  while (const auto* record = decoder_.DecodeRecord()) {
    if constexpr (std::is_same_v<RecordType, v4::Record>) {
      const auto rtype = record->Header().rtype;
      if (is_using_symbol_map_ && v4::IsFramingRType(rtype)) {
        if (rtype == v4::RecordGroup::kRType) {
          symbol_map_.ApplyRecordGroup(metadata_, v4::RecordGroup::Parse(*record));
        }
        continue;
      }
    }
    return record;
  }
  return nullptr;
}

template class detail::DbnStore<detail::DbnFsm>;
template class detail::DbnStore<v4::detail::DbnFsm>;
}  // namespace databento
