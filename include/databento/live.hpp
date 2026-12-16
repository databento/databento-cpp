#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "databento/enums.hpp"  // VersionUpgradePolicy
#include "databento/live_blocking.hpp"
#include "databento/live_threaded.hpp"
#include "databento/publishers.hpp"

namespace databento {
// Forward declarations
class ILogReceiver;

namespace detail {
// A helper class for constructing a Live client, either an instance of
// LiveBlocking or LiveThreaded.
template <typename Fsm>
class LiveBuilder {
 public:
  LiveBuilder();

  /*
   * Required setters
   */

  // Sets `key_` based on the environment variable DATABENTO_API_KEY.
  //
  // NOTE: This is not thread-safe if `std::setenv` is used elsewhere in the
  // program.
  LiveBuilder& SetKeyFromEnv();
  LiveBuilder& SetKey(std::string key);
  LiveBuilder& SetDataset(Dataset dataset);
  LiveBuilder& SetDataset(std::string dataset);

  /*
   * Optional setters
   */

  // Whether to append the gateway send timestamp after each DBN message.
  LiveBuilder& SetSendTsOut(bool send_ts_out);
  // Set the version upgrade policy for when receiving DBN data from a prior
  // version. Defaults to upgrading to the record type's version.
  LiveBuilder& SetUpgradePolicy(VersionUpgradePolicy upgrade_policy);
  // Sets the receiver of the logs to be used by the client.
  LiveBuilder& SetLogReceiver(ILogReceiver* log_receiver);
  // Overrides the heartbeat interval. Must be between 5 and 1800 seconds. If unset,
  // the gateway's default interval is used.
  LiveBuilder& SetHeartbeatInterval(std::chrono::seconds heartbeat_interval);
  // Sets the compression mode for the read stream.
  LiveBuilder& SetCompression(Compression compression);
  // Sets the behavior of the gateway when the client falls behind real time.
  LiveBuilder& SetSlowReaderBehavior(SlowReaderBehavior slow_reader_behavior);

  /*
   * Advanced methods
   */

  // Overrides the gateway and port.
  LiveBuilder& SetAddress(std::string gateway, std::uint16_t port);
  // Overrides the size of the buffer used for reading data from the TCP socket.
  LiveBuilder& SetBufferSize(std::size_t size);
  // Appends to the default user agent.
  LiveBuilder& ExtendUserAgent(std::string extension);
  // Sets the timeouts for connecting and authenticating with the gateway.
  // Defaults to 10 seconds for connect and 30 seconds for auth.
  LiveBuilder& SetTimeoutConf(TimeoutConf timeout_conf);

  /*
   * Build a live client instance
   */

  // Attempts to construct an instance of a blocking live client or throws
  // an exception. Throws a LiveApiError if the gateway rejects authentication.
  LiveBlocking<Fsm> BuildBlocking();
  // Attempts to construct an instance of a threaded live client or throws an
  // exception. Throws a LiveApiError if the gateway rejects authentication.
  LiveThreaded<Fsm> BuildThreaded();

 private:
  void Validate();

  ILogReceiver* log_receiver_{};
  std::string gateway_{};
  std::uint16_t port_{};
  std::string key_;
  std::string dataset_;

  bool send_ts_out_{false};
  std::optional<VersionUpgradePolicy> upgrade_policy_;
  std::optional<std::chrono::seconds> heartbeat_interval_{};
  std::size_t buffer_size_;
  std::string user_agent_ext_;
  Compression compression_{Compression::None};
  std::optional<SlowReaderBehavior> slow_reader_behavior_{};
  TimeoutConf timeout_conf_{};
};

extern template class LiveBuilder<DbnFsm>;
}  // namespace detail

using LiveBuilder = detail::LiveBuilder<detail::DbnFsm>;
}  // namespace databento
