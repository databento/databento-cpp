#include "databento/live.hpp"

#include <chrono>
#include <utility>  // move

#include "databento/constants.hpp"      // kApiKeyLength
#include "databento/detail/buffer.hpp"  // kDefaultBufSize
#include "databento/exceptions.hpp"     // InvalidArgumentError, LiveApiError
#include "databento/live_blocking.hpp"  // LiveBlocking
#include "databento/live_threaded.hpp"  // LiveThreaded
#include "databento/log.hpp"
#include "databento/v4/live.hpp"

using databento::detail::LiveBuilder;

template <typename Fsm>
LiveBuilder<Fsm>::LiveBuilder() : buffer_size_{detail::Buffer::kDefaultBufSize} {}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetKeyFromEnv() {
  char const* env_key = std::getenv("DATABENTO_API_KEY");
  if (env_key == nullptr) {
    throw Exception{"Expected environment variable DATABENTO_API_KEY to be set"};
  }
  return this->SetKey(env_key);
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetKey(std::string key) {
  if (key.length() != kApiKeyLength) {
    throw InvalidArgumentError{
        "LiveBuilder::SetKey", "key",
        "Must contain " + std::to_string(kApiKeyLength) + " characters"};
  }
  key_ = std::move(key);
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetDataset(std::string dataset) {
  dataset_ = std::move(dataset);
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetDataset(Dataset dataset) {
  dataset_ = ToString(dataset);
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetSendTsOut(bool send_ts_out) {
  send_ts_out_ = send_ts_out;
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetUpgradePolicy(
    VersionUpgradePolicy upgrade_policy) {
  upgrade_policy_ = upgrade_policy;
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetLogReceiver(
    databento::ILogReceiver* log_receiver) {
  log_receiver_ = log_receiver;
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetHeartbeatInterval(
    std::chrono::seconds heartbeat_interval) {
  heartbeat_interval_ = heartbeat_interval;
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetCompression(Compression compression) {
  compression_ = compression;
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetSlowReaderBehavior(
    SlowReaderBehavior slow_reader_behavior) {
  slow_reader_behavior_ = slow_reader_behavior;
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetAddress(std::string gateway,
                                               std::uint16_t port) {
  gateway_ = std::move(gateway);
  port_ = port;
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetBufferSize(std::size_t size) {
  buffer_size_ = size;
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::ExtendUserAgent(std::string extension) {
  user_agent_ext_ = std::move(extension);
  return *this;
}

template <typename Fsm>
LiveBuilder<Fsm>& LiveBuilder<Fsm>::SetTimeoutConf(TimeoutConf timeout_conf) {
  timeout_conf_ = timeout_conf;
  return *this;
}

template <typename Fsm>
databento::detail::LiveBlocking<Fsm> LiveBuilder<Fsm>::BuildBlocking() {
  Validate();
  const auto upgrade_policy = upgrade_policy_.value_or(Fsm::kDefaultUpgradePolicy);
  if (gateway_.empty()) {
    return databento::detail::LiveBlocking<Fsm>{log_receiver_,  key_,
                                                dataset_,       send_ts_out_,
                                                upgrade_policy, heartbeat_interval_,
                                                buffer_size_,   user_agent_ext_,
                                                compression_,   slow_reader_behavior_,
                                                timeout_conf_};
  }
  return databento::detail::LiveBlocking<Fsm>{log_receiver_,  key_,
                                              dataset_,       gateway_,
                                              port_,          send_ts_out_,
                                              upgrade_policy, heartbeat_interval_,
                                              buffer_size_,   user_agent_ext_,
                                              compression_,   slow_reader_behavior_,
                                              timeout_conf_};
}

template <typename Fsm>
databento::detail::LiveThreaded<Fsm> LiveBuilder<Fsm>::BuildThreaded() {
  Validate();
  const auto upgrade_policy = upgrade_policy_.value_or(Fsm::kDefaultUpgradePolicy);
  if (gateway_.empty()) {
    return databento::detail::LiveThreaded<Fsm>{log_receiver_,  key_,
                                                dataset_,       send_ts_out_,
                                                upgrade_policy, heartbeat_interval_,
                                                buffer_size_,   user_agent_ext_,
                                                compression_,   slow_reader_behavior_,
                                                timeout_conf_};
  }
  return databento::detail::LiveThreaded<Fsm>{log_receiver_,  key_,
                                              dataset_,       gateway_,
                                              port_,          send_ts_out_,
                                              upgrade_policy, heartbeat_interval_,
                                              buffer_size_,   user_agent_ext_,
                                              compression_,   slow_reader_behavior_,
                                              timeout_conf_};
}

template <typename Fsm>
void LiveBuilder<Fsm>::Validate() {
  if (key_.empty()) {
    throw Exception{"'key' is unset"};
  }
  if (dataset_.empty()) {
    throw Exception{"'dataset' is unset"};
  }
  if (log_receiver_ == nullptr) {
    log_receiver_ = databento::ILogReceiver::Default();
  }
}

namespace databento {
template class detail::LiveBuilder<detail::DbnFsm>;
template class detail::LiveBuilder<v4::detail::DbnFsm>;
}  // namespace databento
