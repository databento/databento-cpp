#include "databento/live_threaded.hpp"

#include <algorithm>  // min
#include <atomic>
#include <chrono>  // milliseconds
#include <condition_variable>
#include <exception>
#include <mutex>
#include <optional>
#include <sstream>
#include <string_view>
#include <thread>
#include <utility>  // forward, move, swap

#include "databento/detail/scoped_thread.hpp"  // ScopedThread
#include "databento/live.hpp"                  // LiveBuilder
#include "databento/live_blocking.hpp"         // LiveBlocking
#include "databento/log.hpp"                   // ILogReceiver
#include "databento/v4/live.hpp"

using databento::detail::LiveThreaded;

namespace {
class Backoff {
 public:
  std::chrono::milliseconds Next() {
    const auto delay = delay_;
    delay_ =
        delay_ == std::chrono::milliseconds{} ? kInitial : std::min(delay_ * 2, kMax);
    return delay;
  }
  void ResetIfHealthy(std::chrono::steady_clock::duration streamed) {
    if (streamed >= kResetAfter) {
      delay_ = {};
    }
  }

 private:
  static constexpr std::chrono::milliseconds kInitial{std::chrono::seconds{1}};
  static constexpr std::chrono::milliseconds kMax{std::chrono::seconds{30}};
  static constexpr std::chrono::seconds kResetAfter{60};

  std::chrono::milliseconds delay_{};
};
}  // namespace

template <typename Fsm>
struct LiveThreaded<Fsm>::Impl {
  template <typename... A>
  explicit Impl(ILogReceiver* log_recv, A&&... args)
      : log_receiver{log_recv}, blocking{log_receiver, std::forward<A>(args)...} {}

  void NotifyOfStop() {
    const std::lock_guard<std::mutex> lock{last_cb_ret_mutex};
    last_cb_ret = KeepGoing::Stop;
    last_cb_ret_cv.notify_all();
  }

  void RequestStop() {
    {
      const std::lock_guard<std::mutex> lock{keep_going_mutex};
      keep_going.store(false, std::memory_order_relaxed);
    }
    keep_going_cv.notify_all();
  }

  bool IsStoppedDuring(std::chrono::milliseconds delay) {
    std::unique_lock<std::mutex> lock{keep_going_mutex};
    return keep_going_cv.wait_for(
        lock, delay, [this] { return !keep_going.load(std::memory_order_relaxed); });
  }

  bool IsDisconnected() {
    const std::lock_guard<std::mutex> lock{blocking_mutex};
    return is_disconnected;
  }

  void SetDisconnected() {
    const std::lock_guard<std::mutex> lock{blocking_mutex};
    is_disconnected = true;
  }

  Metadata Start() {
    const std::lock_guard<std::mutex> lock{blocking_mutex};
    return blocking.Start();
  }

  void Stop() {
    const std::lock_guard<std::mutex> lock{blocking_mutex};
    blocking.Stop();
  }

  void ReconnectAndResubscribe() {
    const std::lock_guard<std::mutex> lock{blocking_mutex};
    blocking.Reconnect();
    is_disconnected = false;
    blocking.Resubscribe();
  }

  ILogReceiver* log_receiver;
  std::atomic<std::thread::id> thread_id_{};
  std::atomic<bool> keep_going{true};
  std::mutex keep_going_mutex;
  std::condition_variable keep_going_cv;
  bool is_disconnected{};
  KeepGoing last_cb_ret{KeepGoing::Continue};
  std::mutex last_cb_ret_mutex;
  std::condition_variable last_cb_ret_cv;
  LiveBlocking<Fsm> blocking;
  std::mutex blocking_mutex;
};

template <typename Fsm>
databento::detail::LiveBuilder<Fsm> LiveThreaded<Fsm>::Builder() {
  return databento::detail::LiveBuilder<Fsm>{};
}

template <typename Fsm>
LiveThreaded<Fsm>::LiveThreaded(LiveThreaded&& other) noexcept
    : impl_{std::move(other.impl_)}, thread_{std::move(other.thread_)} {}

template <typename Fsm>
LiveThreaded<Fsm>& LiveThreaded<Fsm>::operator=(LiveThreaded&& rhs) noexcept {
  if (impl_) {
    impl_->RequestStop();
  }
  std::swap(impl_, rhs.impl_);
  std::swap(thread_, rhs.thread_);
  return *this;
}

template <typename Fsm>
LiveThreaded<Fsm>::~LiveThreaded() {
  if (impl_) {
    impl_->RequestStop();
  }
}

template <typename Fsm>
LiveThreaded<Fsm>::LiveThreaded(
    ILogReceiver* log_receiver, std::string key, std::string dataset, bool send_ts_out,
    VersionUpgradePolicy upgrade_policy,
    std::optional<std::chrono::seconds> heartbeat_interval, std::size_t buffer_size,
    std::string user_agent_ext, databento::Compression compression,
    std::optional<databento::SlowReaderBehavior> slow_reader_behavior,
    databento::TimeoutConf timeout_conf)
    : impl_{std::make_unique<Impl>(log_receiver, std::move(key), std::move(dataset),
                                   send_ts_out, upgrade_policy, heartbeat_interval,
                                   buffer_size, std::move(user_agent_ext), compression,
                                   slow_reader_behavior, timeout_conf)} {}

template <typename Fsm>
LiveThreaded<Fsm>::LiveThreaded(
    ILogReceiver* log_receiver, std::string key, std::string dataset,
    std::string gateway, std::uint16_t port, bool send_ts_out,
    VersionUpgradePolicy upgrade_policy,
    std::optional<std::chrono::seconds> heartbeat_interval, std::size_t buffer_size,
    std::string user_agent_ext, databento::Compression compression,
    std::optional<databento::SlowReaderBehavior> slow_reader_behavior,
    databento::TimeoutConf timeout_conf)
    : impl_{std::make_unique<Impl>(
          log_receiver, std::move(key), std::move(dataset), std::move(gateway), port,
          send_ts_out, upgrade_policy, heartbeat_interval, buffer_size,
          std::move(user_agent_ext), compression, slow_reader_behavior, timeout_conf)} {
}

template <typename Fsm>
const std::string& LiveThreaded<Fsm>::Key() const {
  return impl_->blocking.Key();
}

template <typename Fsm>
const std::string& LiveThreaded<Fsm>::Dataset() const {
  return impl_->blocking.Dataset();
}

template <typename Fsm>
const std::string& LiveThreaded<Fsm>::Gateway() const {
  return impl_->blocking.Gateway();
}

template <typename Fsm>
std::uint16_t LiveThreaded<Fsm>::Port() const {
  return impl_->blocking.Port();
}

template <typename Fsm>
bool LiveThreaded<Fsm>::SendTsOut() const {
  return impl_->blocking.SendTsOut();
}

template <typename Fsm>
databento::VersionUpgradePolicy LiveThreaded<Fsm>::UpgradePolicy() const {
  return impl_->blocking.UpgradePolicy();
}

template <typename Fsm>
std::optional<std::chrono::seconds> LiveThreaded<Fsm>::HeartbeatInterval() const {
  return impl_->blocking.HeartbeatInterval();
}

template <typename Fsm>
databento::Compression LiveThreaded<Fsm>::Compression() const {
  return impl_->blocking.Compression();
}

template <typename Fsm>
std::optional<databento::SlowReaderBehavior> LiveThreaded<Fsm>::SlowReaderBehavior()
    const {
  return impl_->blocking.SlowReaderBehavior();
}

template <typename Fsm>
const databento::TimeoutConf& LiveThreaded<Fsm>::TimeoutConf() const {
  return impl_->blocking.TimeoutConf();
}

template <typename Fsm>
std::uint64_t LiveThreaded<Fsm>::SessionId() const {
  return impl_->blocking.SessionId();
}

template <typename Fsm>
const std::vector<databento::LiveSubscription>& LiveThreaded<Fsm>::Subscriptions()
    const {
  return impl_->blocking.Subscriptions();
}

template <typename Fsm>
std::vector<databento::LiveSubscription>& LiveThreaded<Fsm>::Subscriptions() {
  return impl_->blocking.Subscriptions();
}

template <typename Fsm>
const std::vector<databento::LiveUnsubscription>& LiveThreaded<Fsm>::Unsubscriptions()
    const {
  return impl_->blocking.Unsubscriptions();
}

template <typename Fsm>
std::vector<databento::LiveUnsubscription>& LiveThreaded<Fsm>::Unsubscriptions() {
  return impl_->blocking.Unsubscriptions();
}

template <typename Fsm>
void LiveThreaded<Fsm>::Subscribe(const std::vector<std::string>& symbols,
                                  Schema schema, SType stype_in) {
  const std::lock_guard<std::mutex> lock{impl_->blocking_mutex};
  impl_->blocking.Subscribe(symbols, schema, stype_in);
}

template <typename Fsm>
void LiveThreaded<Fsm>::Subscribe(const std::vector<std::string>& symbols,
                                  Schema schema, SType stype_in, UnixNanos start) {
  const std::lock_guard<std::mutex> lock{impl_->blocking_mutex};
  impl_->blocking.Subscribe(symbols, schema, stype_in, start);
}

template <typename Fsm>
void LiveThreaded<Fsm>::Subscribe(const std::vector<std::string>& symbols,
                                  Schema schema, SType stype_in,
                                  const std::string& start) {
  const std::lock_guard<std::mutex> lock{impl_->blocking_mutex};
  impl_->blocking.Subscribe(symbols, schema, stype_in, start);
}

template <typename Fsm>
void LiveThreaded<Fsm>::SubscribeWithSnapshot(const std::vector<std::string>& symbols,
                                              Schema schema, SType stype_in) {
  const std::lock_guard<std::mutex> lock{impl_->blocking_mutex};
  impl_->blocking.SubscribeWithSnapshot(symbols, schema, stype_in);
}

template <typename Fsm>
void LiveThreaded<Fsm>::Unsubscribe(const std::vector<std::string>& symbols,
                                    Schema schema, SType stype_in) {
  const std::lock_guard<std::mutex> lock{impl_->blocking_mutex};
  impl_->blocking.Unsubscribe(symbols, schema, stype_in);
}

template <typename Fsm>
void LiveThreaded<Fsm>::Start(RecordCallback callback) {
  Start({}, std::move(callback), {});
}

template <typename Fsm>
void LiveThreaded<Fsm>::Start(databento::MetadataCallback metadata_callback,
                              RecordCallback record_callback) {
  Start(std::move(metadata_callback), std::move(record_callback), {});
}

template <typename Fsm>
void LiveThreaded<Fsm>::Start(MetadataCallback metadata_callback,
                              RecordCallback record_callback,
                              ExceptionCallback exception_callback) {
  // Deadlock check
  if (std::this_thread::get_id() == impl_->thread_id_) {
    std::ostringstream log_ss;
    log_ss << "[LiveThreaded::Start] Called Start from callback thread, which "
              "would cause a deadlock. Ignoring.";
    impl_->log_receiver->Receive(LogLevel::Warning, log_ss.str());
    return;
  }
  // Safe to pass raw pointer because `thread_` cannot outlive `impl_`
  thread_ = detail::ScopedThread{
      &LiveThreaded::ProcessingThread, impl_.get(), std::move(metadata_callback),
      std::move(record_callback), std::move(exception_callback)};
}

template <typename Fsm>
void LiveThreaded<Fsm>::Reconnect() {
  const std::lock_guard<std::mutex> lock{impl_->blocking_mutex};
  impl_->blocking.Reconnect();
  impl_->is_disconnected = false;
}

template <typename Fsm>
void LiveThreaded<Fsm>::Resubscribe() {
  const std::lock_guard<std::mutex> lock{impl_->blocking_mutex};
  impl_->blocking.Resubscribe();
}

template <typename Fsm>
void LiveThreaded<Fsm>::BlockForStop() {
  std::unique_lock<std::mutex> lock{impl_->last_cb_ret_mutex};
  auto* impl = impl_.get();
  // wait for stop
  impl_->last_cb_ret_cv.wait(lock,
                             [impl] { return impl->last_cb_ret == KeepGoing::Stop; });
}

template <typename Fsm>
databento::KeepGoing LiveThreaded<Fsm>::BlockForStop(
    std::chrono::milliseconds timeout) {
  std::unique_lock<std::mutex> lock{impl_->last_cb_ret_mutex};
  auto* impl = impl_.get();
  // wait for stop
  if (impl_->last_cb_ret_cv.wait_for(
          lock, timeout, [impl] { return impl->last_cb_ret == KeepGoing::Stop; })) {
    return KeepGoing::Stop;
  }
  return KeepGoing::Continue;
}

template <typename Fsm>
void LiveThreaded<Fsm>::ProcessingThread(Impl* impl,
                                         MetadataCallback&& metadata_callback,
                                         RecordCallback&& record_callback,
                                         ExceptionCallback&& exception_callback) {
  static constexpr auto kMethodName = "LiveThreaded::ProcessingThread";
  constexpr std::chrono::milliseconds kTimeout{50};

  impl->thread_id_ = std::this_thread::get_id();
  const auto metadata_cb{std::move(metadata_callback)};
  const auto record_cb{std::move(record_callback)};
  const auto exception_cb{std::move(exception_callback)};
  Backoff backoff;
  while (impl->keep_going.load(std::memory_order_relaxed)) {
    std::string_view message = "Caught exception starting session: ";
    std::optional<std::chrono::steady_clock::time_point> streaming_since;
    try {
      if (impl->IsDisconnected()) {
        if (impl->IsStoppedDuring(backoff.Next())) {
          return;
        }
        message = "Caught exception reconnecting: ";
        impl->ReconnectAndResubscribe();
        message = "Caught exception starting session: ";
        if (!impl->keep_going.load(std::memory_order_relaxed)) {
          return;
        }
      }
      auto metadata = impl->Start();
      if (metadata_cb) {
        metadata_cb(std::move(metadata));
      }
      message = "Caught exception reading next record: ";
      streaming_since = std::chrono::steady_clock::now();
      while (impl->keep_going.load(std::memory_order_relaxed)) {
        const RecordType* rec = impl->blocking.NextRecord(kTimeout);
        if (rec) {
          if (record_cb(*rec) == KeepGoing::Stop) {
            impl->Stop();
            impl->NotifyOfStop();
            return;
          }
        }  // else timeout
      }
    } catch (const std::exception& exc) {
      if (streaming_since) {
        backoff.ResetIfHealthy(std::chrono::steady_clock::now() - *streaming_since);
      }
      if (ExceptionHandler(impl, exception_cb, exc, kMethodName, message) ==
          ExceptionAction::Stop) {
        return;
      }
    }
  }
}

template <typename Fsm>
typename LiveThreaded<Fsm>::ExceptionAction LiveThreaded<Fsm>::ExceptionHandler(
    Impl* impl, const ExceptionCallback& exception_callback, const std::exception& exc,
    std::string_view pretty_function_name, std::string_view message) {
  impl->SetDisconnected();
  if (exception_callback) {
    // An exception escaping the processing thread would call `std::terminate`
    try {
      if (exception_callback(exc) == ExceptionAction::Restart) {
        std::ostringstream log_ss;
        log_ss << pretty_function_name << ' ' << message << exc.what()
               << ". Attempting to restart session.";
        impl->log_receiver->Receive(LogLevel::Warning, log_ss.str());
        return ExceptionAction::Restart;
      }
    } catch (const std::exception& cb_exc) {
      std::ostringstream log_ss;
      log_ss << pretty_function_name << " Exception callback threw: " << cb_exc.what();
      impl->log_receiver->Receive(LogLevel::Error, log_ss.str());
    } catch (...) {
      std::ostringstream log_ss;
      log_ss << pretty_function_name
             << " Exception callback threw an unknown exception";
      impl->log_receiver->Receive(LogLevel::Error, log_ss.str());
    }
  }
  impl->Stop();
  std::ostringstream log_ss;
  log_ss << pretty_function_name << ' ' << message << exc.what()
         << ". Stopping thread.";
  impl->log_receiver->Receive(LogLevel::Error, log_ss.str());
  impl->NotifyOfStop();
  return ExceptionAction::Stop;
}

namespace databento {
template class detail::LiveThreaded<detail::DbnFsm>;
template class detail::LiveThreaded<v4::detail::DbnFsm>;
}  // namespace databento
