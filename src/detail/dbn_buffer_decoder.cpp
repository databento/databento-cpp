#include "databento/detail/dbn_buffer_decoder.hpp"

#include "databento/v4/detail/dbn_fsm.hpp"
#include "detail/stream_op_helper.hpp"

namespace databento::detail {
template <typename Fsm>
KeepGoing DbnBufferDecoder<Fsm>::Process(const char* data, std::size_t length) {
  zstd_buffer_->WriteAll(data, length);
  while (true) {
    std::size_t space_length{};
    auto* space = fsm_.Space(&space_length);
    const auto read_size = zstd_stream_.ReadSome(space, space_length);
    fsm_.Fill(read_size);
    if (read_size == 0) {
      return KeepGoing::Continue;
    }
    bool read_more = false;
    while (!read_more) {
      switch (fsm_.Process()) {
        case Fsm::Status::ReadMore: {
          read_more = true;
          break;
        }
        case Fsm::Status::Metadata: {
          if (metadata_callback_) {
            metadata_callback_(fsm_.TakeMetadata());
          }
          break;
        }
        case Fsm::Status::Record: {
          if (record_callback_(fsm_.LastRecord()) == KeepGoing::Stop) {
            return KeepGoing::Stop;
          }
          break;
        }
      }
    }
  }
}

template <typename Fsm>
std::ostream& operator<<(std::ostream& stream, const DbnBufferDecoder<Fsm>& buffer) {
  return StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("DbnBufferDecoder")
      .Build()
      .AddField("unread_bytes", buffer.UnreadBytes())
      .Finish();
}

template class DbnBufferDecoder<DbnFsm>;
template class DbnBufferDecoder<v4::detail::DbnFsm>;
template std::ostream& operator<<(std::ostream&, const DbnBufferDecoder<DbnFsm>&);
template std::ostream& operator<<(std::ostream&,
                                  const DbnBufferDecoder<v4::detail::DbnFsm>&);
}  // namespace databento::detail
