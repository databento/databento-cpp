#pragma once

#include <chrono>
#include <cstdint>
#include <functional>  // function
#include <memory>      // unique_ptr
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "databento/datetime.hpp"              // UnixNanos
#include "databento/detail/scoped_thread.hpp"  // ScopedThread
#include "databento/enums.hpp"                 // Schema, SType
#include "databento/live_blocking.hpp"         // TimeoutConf
#include "databento/live_subscription.hpp"
#include "databento/timeseries.hpp"  // MetadataCallback, RecordCallback

namespace databento {
// Forward declaration
class ILogReceiver;

namespace detail {
template <typename Fsm>
class LiveBuilder;

// A client for interfacing with Databento's real-time and intraday replay
// market data API. This client provides a threaded event-driven API for
// receiving the next record. Unlike Historical, each instance of LiveThreaded
// is associated with a particular dataset.
template <typename Fsm>
class LiveThreaded {
 public:
  using RecordType = typename Fsm::RecordType;
  using RecordCallback = std::function<KeepGoing(const RecordType&)>;

  enum class ExceptionAction : std::uint8_t {
    // Reconnect, resubscribe, and start a new session. Return this instead of
    // calling `Start`.
    Restart,
    // Close the connection and stop the callback thread.
    Stop,
  };
  // Called from the processing thread when starting a session, reading a record, or
  // reconnecting throws. If the callback throws, the client logs the exception and
  // stops as if the callback returned `Stop`.
  using ExceptionCallback = std::function<ExceptionAction(const std::exception&)>;

  static LiveBuilder<Fsm> Builder();

  LiveThreaded(const LiveThreaded&) = delete;
  LiveThreaded& operator=(const LiveThreaded&) = delete;
  LiveThreaded(LiveThreaded&& other) noexcept;
  LiveThreaded& operator=(LiveThreaded&& rhs) noexcept;
  ~LiveThreaded();

  /*
   * Getters
   */

  const std::string& Key() const;
  const std::string& Dataset() const;
  const std::string& Gateway() const;
  std::uint16_t Port() const;
  bool SendTsOut() const;
  VersionUpgradePolicy UpgradePolicy() const;
  std::optional<std::chrono::seconds> HeartbeatInterval() const;
  databento::Compression Compression() const;
  std::optional<databento::SlowReaderBehavior> SlowReaderBehavior() const;
  const databento::TimeoutConf& TimeoutConf() const;
  // After `Start`, read the session ID and subscriptions only from the callbacks,
  // because a restart replaces them.
  std::uint64_t SessionId() const;
  const std::vector<LiveSubscription>& Subscriptions() const;
  std::vector<LiveSubscription>& Subscriptions();
  const std::vector<LiveUnsubscription>& Unsubscriptions() const;
  std::vector<LiveUnsubscription>& Unsubscriptions();

  /*
   * Methods
   */

  // Add a new subscription. A single client instance supports multiple
  // subscriptions. Subscriptions end when the client disconnects when it's
  // destroyed or when their symbols are removed with `Unsubscribe`.
  void Subscribe(const std::vector<std::string>& symbols, Schema schema,
                 SType stype_in);
  void Subscribe(const std::vector<std::string>& symbols, Schema schema, SType stype_in,
                 UnixNanos start);
  void Subscribe(const std::vector<std::string>& symbols, Schema schema, SType stype_in,
                 const std::string& start);
  void SubscribeWithSnapshot(const std::vector<std::string>& symbols, Schema schema,
                             SType stype_in);
  // Removes the specified symbols from the session's subscriptions for `schema`.
  void Unsubscribe(const std::vector<std::string>& symbols, Schema schema,
                   SType stype_in);
  // Notifies the gateway to start sending messages for all subscriptions.
  // `metadata_callback` will be called once per session, before any calls to
  // `record_callback` for that session. Each restart starts a new session.
  // `record_callback` will be called for records from all subscriptions.
  //
  // This method should only be called once per instance.
  void Start(RecordCallback record_callback);
  void Start(MetadataCallback metadata_callback, RecordCallback record_callback);
  void Start(MetadataCallback metadata_callback, RecordCallback record_callback,
             ExceptionCallback exception_callback);
  // Closes the current connection, and attempts to reconnect to the gateway. After
  // `Start`, call it and `Resubscribe` only from the callbacks. Returning `Restart`
  // from the exception callback reconnects and resubscribes without them.
  void Reconnect();
  void Resubscribe();
  // Blocking wait with an optional timeout for the session to close when the
  // record_callback or the exception_callback return Stop.
  void BlockForStop();
  KeepGoing BlockForStop(std::chrono::milliseconds timeout);

 private:
  friend LiveBuilder<Fsm>;

  struct Impl;

  static void ProcessingThread(Impl* impl, MetadataCallback&& metadata_callback,
                               RecordCallback&& record_callback,
                               ExceptionCallback&& exception_callback);
  static ExceptionAction ExceptionHandler(Impl* impl,
                                          const ExceptionCallback& exception_callback,
                                          const std::exception& exc,
                                          std::string_view pretty_function_name,
                                          std::string_view message);

  LiveThreaded(ILogReceiver* log_receiver, std::string key, std::string dataset,
               bool send_ts_out, VersionUpgradePolicy upgrade_policy,
               std::optional<std::chrono::seconds> heartbeat_interval,
               std::size_t buffer_size, std::string user_agent_ext,
               databento::Compression compression,
               std::optional<databento::SlowReaderBehavior> slow_reader_behavior,
               databento::TimeoutConf timeout_conf);
  LiveThreaded(ILogReceiver* log_receiver, std::string key, std::string dataset,
               std::string gateway, std::uint16_t port, bool send_ts_out,
               VersionUpgradePolicy upgrade_policy,
               std::optional<std::chrono::seconds> heartbeat_interval,
               std::size_t buffer_size, std::string user_agent_ext,
               databento::Compression compression,
               std::optional<databento::SlowReaderBehavior> slow_reader_behavior,
               databento::TimeoutConf timeout_conf);

  // unique_ptr to be movable
  std::unique_ptr<Impl> impl_;
  detail::ScopedThread thread_;
};

extern template class LiveThreaded<DbnFsm>;
}  // namespace detail

using LiveThreaded = detail::LiveThreaded<detail::DbnFsm>;
}  // namespace databento
