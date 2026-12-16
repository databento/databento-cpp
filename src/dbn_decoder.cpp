#include "databento/dbn_decoder.hpp"

#include <array>
#include <cstring>  // strncmp
#include <string>

#include "databento/detail/buffer.hpp"
#include "databento/detail/zstd_stream.hpp"
#include "databento/exceptions.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"
#include "dbn_constants.hpp"

namespace databento {

template <typename Fsm>
detail::DbnDecoder<Fsm>::DbnDecoder(ILogReceiver* log_receiver,
                                    InFileStream file_stream)
    : DbnDecoder(log_receiver, std::make_unique<InFileStream>(std::move(file_stream))) {
}

template <typename Fsm>
detail::DbnDecoder<Fsm>::DbnDecoder(ILogReceiver* log_receiver,
                                    std::unique_ptr<IReadable> input)
    : DbnDecoder(log_receiver, std::move(input), Fsm::kDefaultUpgradePolicy) {}

template <typename Fsm>
detail::DbnDecoder<Fsm>::DbnDecoder(ILogReceiver* log_receiver,
                                    std::unique_ptr<IReadable> input,
                                    VersionUpgradePolicy upgrade_policy)
    : log_receiver_{log_receiver}, input_{std::move(input)}, fsm_{upgrade_policy} {
  DetectCompression();
}

template <typename Fsm>
Metadata detail::DbnDecoder<Fsm>::DecodeMetadata() {
  while (true) {
    switch (fsm_.Process()) {
      case Fsm::Status::Metadata: {
        return fsm_.TakeMetadata();
      }
      case Fsm::Status::Record: {
        throw DbnResponseError{"Found a record before the metadata"};
      }
      case Fsm::Status::ReadMore: {
        if (FillBuffer() == 0) {
          throw DbnResponseError{"Unexpected end of input before the metadata"};
        }
      }
    }
  }
}

template <typename Fsm>
auto detail::DbnDecoder<Fsm>::DecodeRecord() -> const RecordType* {
  while (true) {
    switch (fsm_.Process()) {
      case Fsm::Status::Record: {
        return &fsm_.LastRecord();
      }
      case Fsm::Status::Metadata: {
        break;
      }
      case Fsm::Status::ReadMore: {
        if (FillBuffer() == 0) {
          if (fsm_.UnreadBytes() > 0) {
            log_receiver_->Receive(LogLevel::Warning,
                                   "Unexpected partial record remaining in stream: " +
                                       std::to_string(fsm_.UnreadBytes()) + " bytes");
          }
          return nullptr;
        }
      }
    }
  }
}

template <typename Fsm>
std::size_t detail::DbnDecoder<Fsm>::FillBuffer() {
  std::size_t length{};
  auto* space = fsm_.Space(&length);
  const auto fill_size = input_->ReadSome(space, length);
  fsm_.Fill(fill_size);
  return fill_size;
}

template <typename Fsm>
void detail::DbnDecoder<Fsm>::DetectCompression() {
  std::array<std::byte, kMagicSize> magic{};
  input_->ReadExact(magic.data(), magic.size());
  if (std::strncmp(reinterpret_cast<const char*>(magic.data()), kDbnPrefix, 3) == 0) {
    fsm_.WriteAll(magic.data(), magic.size());
    return;
  }
  const auto first_word = *reinterpret_cast<const std::uint32_t*>(magic.data());
  // Zstandard skippable frames begin with 0x184D2A5? where the last 8 bits
  // can be set to any value
  constexpr auto kZstdSkippableFrame = 0x184D2A50U;
  if (first_word != kZstdMagicNumber) {
    if ((first_word & kZstdSkippableFrame) == kZstdSkippableFrame) {
      throw DbnResponseError{
          "Legacy DBZ encoding is not supported. Please use the dbn CLI tool "
          "to convert it to DBN."};
    }
    throw DbnResponseError{
        "Couldn't detect input type. It doesn't appear to be Zstd or DBN."};
  }
  detail::Buffer zstd_magic{kMagicSize};
  zstd_magic.WriteAll(magic.data(), magic.size());
  input_ = std::make_unique<detail::ZstdDecodeStream>(std::move(input_), zstd_magic);
  input_->ReadExact(magic.data(), magic.size());
  if (std::strncmp(reinterpret_cast<const char*>(magic.data()), kDbnPrefix, 3) != 0) {
    throw DbnResponseError{"Found Zstd input, but not DBN prefix"};
  }
  fsm_.WriteAll(magic.data(), magic.size());
}

template class detail::DbnDecoder<detail::DbnFsm>;
template class detail::DbnDecoder<v4::detail::DbnFsm>;
}  // namespace databento
