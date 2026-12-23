#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <exception>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>  // runtime_error
#include <thread>     // this_thread
#include <variant>
#include <vector>

#include "databento/constants.hpp"
#include "databento/datetime.hpp"
#include "databento/dbn.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"
#include "databento/live.hpp"
#include "databento/live_subscription.hpp"
#include "databento/live_threaded.hpp"
#include "databento/log.hpp"
#include "databento/record.hpp"
#include "databento/symbology.hpp"
#include "databento/timeseries.hpp"
#include "databento/v4.hpp"
#include "databento/v4/dbn_store.hpp"
#include "databento/v4/live.hpp"
#include "mock/mock_log_receiver.hpp"
#include "mock/mock_lsg_server.hpp"
#include "zstd_file.hpp"

namespace databento::tests {
class LiveThreadedTests : public testing::Test {
 protected:
  template <typename T>
  static constexpr RecordHeader DummyHeader(RType rtype) {
    return {sizeof(T) / RecordHeader::kLengthMultiplier, rtype, 1, 1, UnixNanos{}};
  }

  static constexpr auto kKey = "32-character-with-lots-of-filler";
  static constexpr auto kTsOut = false;
  static constexpr auto kLocalhost = "127.0.0.1";

  mock::MockLogReceiver logger_ =
      mock::MockLogReceiver::AssertNoLogs(LogLevel::Warning);
  LiveBuilder builder_{LiveBuilder{}.SetLogReceiver(&logger_).SetKey(kKey)};
};

TEST_F(LiveThreadedTests, TestBasic) {
  const MboMsg kRec{DummyHeader<MboMsg>(RType::Mbo),
                    1,
                    2,
                    3,
                    {},
                    4,
                    Action::Add,
                    Side::Bid,
                    UnixNanos{},
                    TimeDeltaNanos{},
                    100};
  constexpr auto kHeartbeatInterval = std::chrono::seconds{5};
  const mock::MockLsgServer mock_server{dataset::kGlbxMdp3, kTsOut, kHeartbeatInterval,
                                        [&kRec](mock::MockLsgServer& self) {
                                          self.Accept();
                                          self.Authenticate();
                                          self.Start();
                                          self.SendRecord(kRec);
                                          self.SendRecord(kRec);
                                        }};

  LiveThreaded target = builder_.SetDataset(dataset::kGlbxMdp3)
                            .SetSendTsOut(kTsOut)
                            .SetHeartbeatInterval(kHeartbeatInterval)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  std::uint32_t call_count{};
  target.Start([&call_count, &kRec](const Record& rec) {
    ++call_count;
    EXPECT_TRUE(rec.Holds<MboMsg>());
    EXPECT_EQ(rec.Get<MboMsg>(), kRec);
    return call_count < 2 ? KeepGoing::Continue : KeepGoing::Stop;
  });
  target.BlockForStop();
}

TEST_F(LiveThreadedTests, TestWithZstdCompression) {
  const MboMsg kRec{DummyHeader<MboMsg>(RType::Mbo),
                    1,
                    2,
                    3,
                    {},
                    4,
                    Action::Add,
                    Side::Bid,
                    UnixNanos{},
                    TimeDeltaNanos{},
                    100};
  const mock::MockLsgServer mock_server{dataset::kGlbxMdp3, kTsOut, Compression::Zstd,
                                        [&kRec](mock::MockLsgServer& self) {
                                          self.Accept();
                                          self.Authenticate();
                                          self.StartCompressed();
                                          self.SendCompressedRecord(kRec);
                                          self.SendCompressedRecord(kRec);
                                          self.FlushCompression();
                                        }};

  LiveThreaded target = builder_.SetDataset(dataset::kGlbxMdp3)
                            .SetSendTsOut(kTsOut)
                            .SetCompression(Compression::Zstd)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  std::uint32_t call_count{};
  target.Start([&call_count, &kRec](const Record& rec) {
    ++call_count;
    EXPECT_TRUE(rec.Holds<MboMsg>());
    EXPECT_EQ(rec.Get<MboMsg>(), kRec);
    return call_count < 2 ? KeepGoing::Continue : KeepGoing::Stop;
  });
  target.BlockForStop();
}

TEST_F(LiveThreadedTests, TestTimeoutRecovery) {
  const MboMsg kRec{DummyHeader<MboMsg>(RType::Mbo),
                    1,
                    2,
                    3,
                    {},
                    4,
                    Action::Add,
                    Side::Bid,
                    UnixNanos{},
                    TimeDeltaNanos{},
                    100};
  std::atomic<std::uint32_t> call_count{};
  const mock::MockLsgServer mock_server{
      dataset::kXnasItch, kTsOut, [&kRec, &call_count](mock::MockLsgServer& self) {
        self.Accept();
        self.Authenticate();
        self.Start();
        self.SendRecord(kRec);
        while (call_count < 1) {
          std::this_thread::yield();
        }
        // 150% of live threaded timeout
        std::this_thread::sleep_for(std::chrono::milliseconds{75});
        self.SendRecord(kRec);
      }};

  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  target.Start([](Metadata&& metadata) { EXPECT_FALSE(metadata.schema.has_value()); },
               [&call_count, &kRec](const Record& rec) {
                 ++call_count;
                 EXPECT_TRUE(rec.Holds<MboMsg>());
                 EXPECT_EQ(rec.Get<MboMsg>(), kRec);
                 return databento::KeepGoing::Continue;
               });
  while (call_count < 2) {
    std::this_thread::yield();
  }
}

TEST_F(LiveThreadedTests, TestTimeoutRecoveryWithZstdCompression) {
  const MboMsg kRec{DummyHeader<MboMsg>(RType::Mbo),
                    1,
                    2,
                    3,
                    {},
                    4,
                    Action::Add,
                    Side::Bid,
                    UnixNanos{},
                    TimeDeltaNanos{},
                    100};
  std::atomic<std::uint32_t> call_count{};
  const mock::MockLsgServer mock_server{
      dataset::kXnasItch, kTsOut, Compression::Zstd,
      [&kRec, &call_count](mock::MockLsgServer& self) {
        self.Accept();
        self.Authenticate();
        self.StartCompressed();
        self.SendCompressedRecord(kRec);
        while (call_count < 1) {
          std::this_thread::yield();
        }
        // 150% of live threaded timeout
        std::this_thread::sleep_for(std::chrono::milliseconds{75});
        self.SendCompressedRecord(kRec);
        self.FlushCompression();
      }};

  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetCompression(Compression::Zstd)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  target.Start([](Metadata&& metadata) { EXPECT_FALSE(metadata.schema.has_value()); },
               [&call_count, &kRec](const Record& rec) {
                 ++call_count;
                 EXPECT_TRUE(rec.Holds<MboMsg>());
                 EXPECT_EQ(rec.Get<MboMsg>(), kRec);
                 return databento::KeepGoing::Continue;
               });
  while (call_count < 2) {
    std::this_thread::yield();
  }
}

TEST_F(LiveThreadedTests, TestUnsubscribe) {
  const MboMsg kRec{DummyHeader<MboMsg>(RType::Mbo),
                    1,
                    2,
                    3,
                    {},
                    4,
                    Action::Add,
                    Side::Bid,
                    UnixNanos{},
                    TimeDeltaNanos{},
                    100};
  const std::vector<std::string> kSymbols{"ESZ6", "NQZ6"};
  constexpr auto kSchema = Schema::Mbo;
  constexpr auto kSType = SType::RawSymbol;
  const mock::MockLsgServer mock_server{
      dataset::kGlbxMdp3, kTsOut,
      [&kRec, &kSymbols, kSchema, kSType](mock::MockLsgServer& self) {
        self.Accept();
        self.Authenticate();
        self.Start();
        self.Unsubscribe(kSymbols, kSchema, kSType, true);
        // Only sent once the unsubscribe request has been received
        self.SendRecord(kRec);
      }};

  LiveThreaded target = builder_.SetDataset(dataset::kGlbxMdp3)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  std::atomic<bool> has_started{};
  target.Start([&has_started](Metadata&&) { has_started = true; },
               [&kRec](const Record& rec) {
                 EXPECT_TRUE(rec.Holds<MboMsg>());
                 EXPECT_EQ(rec.Get<MboMsg>(), kRec);
                 return KeepGoing::Stop;
               });
  // `Start` is asynchronous, so wait for the session to start before unsubscribing
  while (!has_started) {
    std::this_thread::yield();
  }
  target.Unsubscribe(kSymbols, kSchema, kSType);
  target.BlockForStop();
}

TEST_F(LiveThreadedTests, TestStop) {
  const MboMsg kRec{DummyHeader<MboMsg>(RType::Mbo),
                    1,
                    2,
                    3,
                    {},
                    4,
                    Action::Add,
                    Side::Bid,
                    UnixNanos{},
                    TimeDeltaNanos{},
                    100};
  std::atomic<std::uint32_t> call_count{};
  auto mock_server = std::make_unique<mock::MockLsgServer>(
      dataset::kXnasItch, kTsOut, [&kRec, &call_count](mock::MockLsgServer& self) {
        self.Accept();
        self.Authenticate();
        self.Start();
        self.SendRecord(kRec);
        self.SendRecord(kRec);
        while (call_count < 1) {
          std::this_thread::yield();
        }
        const std::string rec_str{reinterpret_cast<const char*>(&kRec), sizeof(kRec)};
        while (self.UncheckedSend(rec_str) == static_cast<::ssize_t>(rec_str.size())) {
          std::this_thread::yield();
        }
      });

  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server->Port())
                            .BuildThreaded();
  target.Start([](Metadata&& metadata) { EXPECT_FALSE(metadata.schema.has_value()); },
               [&call_count, &kRec](const Record& rec) {
                 ++call_count;
                 EXPECT_EQ(call_count, 1) << "Record callback called more than once";
                 EXPECT_TRUE(rec.Holds<MboMsg>());
                 EXPECT_EQ(rec.Get<MboMsg>(), kRec);
                 return databento::KeepGoing::Stop;
               });
  // kill mock server and join thread before client goes out of scope
  // to ensure Stop is killing the connection, not the client's destructor
  mock_server.reset();
}

TEST_F(LiveThreadedTests, TestExceptionCallbackReconnectAndResubscribe) {
  constexpr auto kSchema = Schema::Trades;
  constexpr auto kSType = SType::RawSymbol;
  constexpr TradeMsg kRec{DummyHeader<TradeMsg>(RType::Mbp0),
                          1,
                          2,
                          Action::Add,
                          Side::Ask,
                          {},
                          1,
                          {},
                          {},
                          2};

  const auto kUseSnapshot = true;
  bool should_close{};
  std::mutex should_close_mutex;
  std::condition_variable should_close_cv;
  const mock::MockLsgServer mock_server{
      dataset::kXnasItch, kTsOut,
      [&should_close, &should_close_mutex, &should_close_cv, kRec, kSchema, kSType,
       kUseSnapshot](mock::MockLsgServer& self) {
        self.Accept();
        self.Authenticate();
        self.Subscribe(kAllSymbols, kSchema, kSType, "0", true);
        self.Start();
        self.SendRecord(kRec);
        {
          std::unique_lock<std::mutex> shutdown_lock{should_close_mutex};
          should_close_cv.wait(shutdown_lock, [&should_close] { return should_close; });
        }
        self.Close();
        self.Accept();
        self.Authenticate();
        self.Subscribe(kAllSymbols, kSchema, kSType, true);
        self.Start();
        self.SendRecord(kRec);
      }};
  logger_ = mock::MockLogReceiver{
      LogLevel::Warning,
      [](auto count, databento::LogLevel level, const std::string& msg) {
        EXPECT_THAT(msg,
                    testing::EndsWith(
                        "Gateway closed the session. Attempting to restart session."));
      }};
  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  std::atomic<std::int32_t> metadata_calls{};
  const auto metadata_cb = [&metadata_calls](Metadata&& metadata) {
    ++metadata_calls;
    EXPECT_FALSE(metadata.schema.has_value());
  };
  std::atomic<std::int32_t> record_calls{};
  const auto record_cb = [&record_calls, kRec, &should_close_mutex, &should_close,
                          &should_close_cv](const Record& record) {
    ++record_calls;
    EXPECT_EQ(record.Get<TradeMsg>(), kRec);
    if (record_calls == 1) {  // close server
      const std::lock_guard<std::mutex> _lock{should_close_mutex};
      should_close = true;
      should_close_cv.notify_one();
      return KeepGoing::Continue;
    }
    return KeepGoing::Stop;
  };
  std::atomic<std::int32_t> exception_calls{};
  const auto exception_cb = [&exception_calls, &target, kSchema,
                             kSType](const std::exception& exc) {
    ++exception_calls;
    if (exception_calls == 1) {
      EXPECT_NE(dynamic_cast<const databento::LiveApiError*>(&exc), nullptr)
          << "Unexpected exception type";
      target.Reconnect();
      target.Resubscribe();
      EXPECT_EQ(target.Subscriptions().size(), 1);
      EXPECT_TRUE(std::holds_alternative<LiveSubscription::NoStart>(
          target.Subscriptions()[0].start));
      return LiveThreaded::ExceptionAction::Restart;
    } else {
      GTEST_NONFATAL_FAILURE_("Exception callback called more than expected");
      return LiveThreaded::ExceptionAction::Stop;
    }
  };

  ASSERT_TRUE(target.Subscriptions().empty());
  target.Subscribe(kAllSymbols, kSchema, kSType, "0");
  ASSERT_EQ(target.Subscriptions().size(), 1);
  target.Start(metadata_cb, record_cb, exception_cb);
  target.BlockForStop();
  EXPECT_EQ(metadata_calls, 2);
  EXPECT_EQ(exception_calls, 1);
  EXPECT_EQ(record_calls, 2);
  EXPECT_EQ(logger_.CallCount(), 1);
}

TEST_F(LiveThreadedTests, TestRestartReconnectsAndResubscribes) {
  constexpr auto kSchema = Schema::Trades;
  constexpr auto kSType = SType::RawSymbol;
  const std::vector<std::string> kSymbols{"ESZ6"};
  constexpr TradeMsg kRec{DummyHeader<TradeMsg>(RType::Mbp0),
                          1,
                          2,
                          Action::Add,
                          Side::Ask,
                          {},
                          1,
                          {},
                          {},
                          2};
  const mock::MockLsgServer mock_server{
      dataset::kXnasItch, kTsOut,
      [&kSymbols, kSchema, kSType, kRec](mock::MockLsgServer& self) {
        self.Accept();
        self.Authenticate();
        self.Subscribe(kSymbols, kSchema, kSType, true);
        self.Start();
        self.SendRecord(kRec);
        self.Close();
        self.Accept();
        self.Authenticate();
        self.Subscribe(kSymbols, kSchema, kSType, true);
        self.Start();
        self.SendRecord(kRec);
      }};
  logger_ = mock::MockLogReceiver{
      LogLevel::Warning, [](auto, databento::LogLevel, const std::string& msg) {
        EXPECT_THAT(msg,
                    testing::EndsWith(
                        "Gateway closed the session. Attempting to restart session."));
      }};
  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  target.Subscribe(kSymbols, kSchema, kSType);
  std::atomic<std::int32_t> record_calls{};
  std::atomic<std::int32_t> exception_calls{};
  target.Start(
      {},
      [&record_calls, kRec](const Record& record) {
        EXPECT_EQ(record.Get<TradeMsg>(), kRec);
        return ++record_calls == 2 ? KeepGoing::Stop : KeepGoing::Continue;
      },
      [&exception_calls](const std::exception&) {
        ++exception_calls;
        return LiveThreaded::ExceptionAction::Restart;
      });
  target.BlockForStop();
  EXPECT_EQ(record_calls, 2);
  EXPECT_EQ(exception_calls, 1);
}

TEST_F(LiveThreadedTests, TestRestartBacksOffAndStopsPromptly) {
  constexpr auto kSchema = Schema::Trades;
  constexpr auto kSType = SType::RawSymbol;
  const std::vector<std::string> kSymbols{"ESZ6"};
  constexpr auto kSessions = 3;
  std::mutex accept_times_mutex;
  std::vector<std::chrono::steady_clock::time_point> accept_times;
  const mock::MockLsgServer mock_server{
      dataset::kXnasItch, kTsOut,
      [&kSymbols, kSchema, kSType, &accept_times_mutex,
       &accept_times](mock::MockLsgServer& self) {
        for (int i = 0; i < kSessions; ++i) {
          self.Accept();
          {
            const std::lock_guard<std::mutex> lock{accept_times_mutex};
            accept_times.emplace_back(std::chrono::steady_clock::now());
          }
          self.Authenticate();
          self.Subscribe(kSymbols, kSchema, kSType, true);
          self.Start();
          self.Close();
        }
      }};
  logger_ = mock::MockLogReceiver{LogLevel::Warning,
                                  [](auto, databento::LogLevel, const std::string&) {}};
  std::optional<LiveThreaded> target{builder_.SetDataset(dataset::kXnasItch)
                                         .SetSendTsOut(kTsOut)
                                         .SetAddress(kLocalhost, mock_server.Port())
                                         .BuildThreaded()};
  target->Subscribe(kSymbols, kSchema, kSType);
  std::mutex mutex;
  std::condition_variable cv;
  std::int32_t exception_calls{};
  target->Start(
      {}, [](const Record&) { return KeepGoing::Continue; },
      [&mutex, &cv, &exception_calls](const std::exception&) {
        {
          const std::lock_guard<std::mutex> lock{mutex};
          ++exception_calls;
        }
        cv.notify_one();
        return LiveThreaded::ExceptionAction::Restart;
      });
  {
    std::unique_lock<std::mutex> lock{mutex};
    cv.wait(lock, [&exception_calls] { return exception_calls == kSessions; });
  }
  const auto destroy_start = std::chrono::steady_clock::now();
  target.reset();
  EXPECT_LT(std::chrono::steady_clock::now() - destroy_start, std::chrono::seconds{1});
  const std::lock_guard<std::mutex> lock{accept_times_mutex};
  ASSERT_EQ(accept_times.size(), kSessions);
  EXPECT_LT(accept_times[1] - accept_times[0], std::chrono::seconds{1});
  EXPECT_GE(accept_times[2] - accept_times[1], std::chrono::seconds{1});
}

TEST_F(LiveThreadedTests, TestBlockForStopReturnsWhenStartFails) {
  const mock::MockLsgServer mock_server{dataset::kXnasItch, kTsOut,
                                        [](mock::MockLsgServer& self) {
                                          self.Accept();
                                          self.Authenticate();
                                          EXPECT_EQ(self.Receive(), "start_session\n");
                                          self.Close();
                                        }};
  logger_ = mock::MockLogReceiver{
      LogLevel::Warning, [](auto, LogLevel level, const std::string& msg) {
        EXPECT_EQ(level, LogLevel::Error);
        EXPECT_THAT(msg, testing::HasSubstr("Caught exception starting session"));
      }};
  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  target.Start([](const Record&) { return KeepGoing::Continue; });
  EXPECT_EQ(target.BlockForStop(std::chrono::seconds{5}), KeepGoing::Stop);
  EXPECT_EQ(logger_.CallCount(), 1);
}

TEST_F(LiveThreadedTests, TestThrowingExceptionCallbackStops) {
  const mock::MockLsgServer mock_server{dataset::kXnasItch, kTsOut,
                                        [](mock::MockLsgServer& self) {
                                          self.Accept();
                                          self.Authenticate();
                                          self.Start();
                                          self.Close();
                                        }};
  logger_ = mock::MockLogReceiver{
      LogLevel::Warning, [](auto count, LogLevel level, const std::string& msg) {
        EXPECT_EQ(level, LogLevel::Error);
        if (count == 0) {
          EXPECT_THAT(msg, testing::HasSubstr("reconnect failed"));
        }
      }};
  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  std::atomic<std::int32_t> exception_calls{};
  target.Start(
      {}, [](const Record&) { return KeepGoing::Continue; },
      [&exception_calls](const std::exception&) -> LiveThreaded::ExceptionAction {
        ++exception_calls;
        throw std::runtime_error{"reconnect failed"};
      });
  EXPECT_EQ(target.BlockForStop(std::chrono::seconds{5}), KeepGoing::Stop);
  EXPECT_EQ(exception_calls, 1);
}

TEST_F(LiveThreadedTests, TestDeadlockPrevention) {
  const auto kSchema = Schema::Trades;
  const auto kSType = SType::Parent;
  const std::vector<std::string> kSymbols = {"LO.OPT", "6E.FUT"};

  bool should_close{};
  std::mutex should_close_mutex;
  std::condition_variable should_close_cv;
  logger_ = mock::MockLogReceiver{
      LogLevel::Warning,
      [](auto count, databento::LogLevel level, const std::string& msg) {
        if (count == 0) {
          EXPECT_THAT(msg, testing::HasSubstr("which would cause a deadlock"))
              << "Got unexpected log message " << level << ": " << msg;
        }
      }};
  const mock::MockLsgServer mock_server{
      dataset::kXnasItch, kTsOut,
      [&kSymbols, &should_close, &should_close_mutex, &should_close_cv, kSchema,
       kSType](mock::MockLsgServer& self) {
        self.Accept();
        self.Authenticate();
        self.Start();
        {
          std::unique_lock<std::mutex> shutdown_lock{should_close_mutex};
          should_close_cv.wait(shutdown_lock, [&should_close] { return should_close; });
        }
        self.Close();
        self.Accept();
        self.Authenticate();
        self.Subscribe(kSymbols, kSchema, kSType, true);
      }};
  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  std::atomic<std::int32_t> metadata_calls{};
  const auto metadata_cb = [&metadata_calls, &should_close, &should_close_cv,
                            &should_close_mutex](Metadata&&) {
    ++metadata_calls;
    // close server
    const std::lock_guard<std::mutex> _lock{should_close_mutex};
    should_close = true;
    should_close_cv.notify_one();
  };
  std::atomic<std::int32_t> record_calls{};
  const auto record_cb = [&record_calls](const Record&) {
    ++record_calls;
    return KeepGoing::Continue;
  };
  const auto exception_cb = [&target, &metadata_cb, &record_cb, &kSymbols, kSchema,
                             kSType](const std::exception& exc) {
    EXPECT_NE(dynamic_cast<const databento::LiveApiError*>(&exc), nullptr)
        << "Unexpected exception type";
    target.Reconnect();
    target.Subscribe(kSymbols, kSchema, kSType);
    // Not supposed to do this
    target.Start(metadata_cb, record_cb, [](const std::exception&) {
      GTEST_NONFATAL_FAILURE_("Unexpectedly called exception callback");
      return LiveThreaded::ExceptionAction::Stop;
    });
    return LiveThreaded::ExceptionAction::Stop;
  };
  target.Start(metadata_cb, record_cb, exception_cb);
  target.BlockForStop();
  EXPECT_GE(logger_.CallCount(), 1);
}

TEST_F(LiveThreadedTests, TestBlockForStopTimeout) {
  constexpr OhlcvMsg kRec{DummyHeader<OhlcvMsg>(RType::Ohlcv1S), 1, 2, 3, 4, 5};
  const mock::MockLsgServer mock_server{dataset::kXnasItch, kTsOut,
                                        [&kRec](mock::MockLsgServer& self) {
                                          self.Accept();
                                          self.Authenticate();
                                          self.Start();
                                          self.SendRecord(kRec);
                                        }};
  LiveThreaded target = builder_.SetDataset(dataset::kXnasItch)
                            .SetSendTsOut(kTsOut)
                            .SetAddress(kLocalhost, mock_server.Port())
                            .BuildThreaded();
  target.Start([](const Record&) { return KeepGoing::Continue; });
  ASSERT_EQ(target.BlockForStop(std::chrono::milliseconds{100}), KeepGoing::Continue);
}
TEST_F(LiveThreadedTests, TestV4Basic) {
  constexpr auto kFixture = TEST_DATA_DIR "/test_data.trades.v4.dbn.zst";
  std::vector<v4::TradeMsg> expected;
  v4::DbnStore store{kFixture};
  while (const auto* record = store.NextRecord()) {
    expected.emplace_back(record->Get<v4::TradeMsg>());
  }
  ASSERT_EQ(expected.size(), 2);
  const mock::MockLsgServer mock_server{
      dataset::kGlbxMdp3, kTsOut, [kFixture](mock::MockLsgServer& self) {
        self.Accept();
        self.Authenticate();
        EXPECT_EQ(self.Receive(), "start_session\n");
        const auto stream = ReadZstdFile(kFixture);
        self.Send(
            std::string{reinterpret_cast<const char*>(stream.data()), stream.size()});
      }};

  v4::LiveThreaded target = v4::LiveBuilder{}
                                .SetLogReceiver(&logger_)
                                .SetKey(kKey)
                                .SetDataset(dataset::kGlbxMdp3)
                                .SetSendTsOut(kTsOut)
                                .SetAddress(kLocalhost, mock_server.Port())
                                .BuildThreaded();
  std::optional<Metadata> metadata;
  std::vector<v4::TradeMsg> trades;
  target.Start([&metadata](Metadata&& md) { metadata = std::move(md); },
               [&trades, &expected](const v4::Record& rec) {
                 trades.emplace_back(rec.Get<v4::TradeMsg>());
                 return trades.size() < expected.size() ? KeepGoing::Continue
                                                        : KeepGoing::Stop;
               });
  target.BlockForStop();
  ASSERT_TRUE(metadata.has_value());
  EXPECT_EQ(metadata->version, 4);
  EXPECT_TRUE(metadata->layout.has_value());
  EXPECT_EQ(trades, expected);
}
}  // namespace databento::tests
