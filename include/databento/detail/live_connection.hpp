#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "databento/detail/tcp_client.hpp"
#include "databento/detail/zstd_stream.hpp"
#include "databento/enums.hpp"
#include "databento/ireadable.hpp"
#include "databento/iwritable.hpp"

// Forward declare
namespace databento {
class ILogReceiver;
}

namespace databento::detail {
// Manages the TCP connection to the live gateway with optionally compressed reads for
// the DBN data.
class LiveConnection : IWritable {
 public:
  LiveConnection(ILogReceiver* log_receiver, const std::string& gateway,
                 std::uint16_t port);
  LiveConnection(ILogReceiver* log_receiver, const std::string& gateway,
                 std::uint16_t port, TcpClient::RetryConf retry_conf);

  void WriteAll(std::string_view str);
  void WriteAll(const std::byte* buffer, std::size_t size);
  void ReadExact(std::byte* buffer, std::size_t size);
  IReadable::Result ReadSome(std::byte* buffer, std::size_t max_size);
  IReadable::Result ReadSome(std::byte* buffer, std::size_t max_size,
                             std::chrono::milliseconds timeout);
  // Closes the socket.
  void Close();
  // Sets compression for subsequent reads.
  void SetCompression(Compression compression);

 private:
  // Heap-allocated so the pointer `zstd_stream_` holds stays valid when the
  // connection is moved.
  std::unique_ptr<TcpClient> client_;
  std::optional<ZstdDecodeStream> zstd_stream_;
};
}  // namespace databento::detail
