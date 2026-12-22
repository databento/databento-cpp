#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <cstddef>
#include <optional>
#include <vector>

#include "databento/detail/http_client.hpp"
#include "databento/exceptions.hpp"
#include "databento/ireadable.hpp"
#include "databento/log.hpp"
#include "mock/mock_http_server.hpp"
#include "mock/mock_log_receiver.hpp"

namespace databento::detail::tests {
class HttpClientTests : public ::testing::Test {
 protected:
  static constexpr auto kApiKey = "HIST_SECRET";

  databento::tests::mock::MockHttpServer mock_server_{kApiKey};
};

TEST_F(HttpClientTests, TestLogWarnings) {
  const nlohmann::json warnings{"DeprecationWarning: stype product_id is deprecated",
                                "Warning: Large request"};
  mock_server_.MockGetJson("/warn", {}, {}, warnings);
  const auto port = mock_server_.ListenOnThread();
  databento::tests::mock::MockLogReceiver mock_logger{
      [](auto call_count, databento::LogLevel level, const std::string& msg) {
        EXPECT_EQ(level, LogLevel::Warning);
        if (call_count == 0) {
          EXPECT_THAT(msg,
                      testing::EndsWith(
                          "Server DeprecationWarning: stype product_id is deprecated"));
        } else {
          EXPECT_THAT(msg, testing::EndsWith("Server Warning: Large request"));
        }
      }};
  HttpClient target{&mock_logger, kApiKey, "localhost",
                    static_cast<std::uint16_t>(port), std::nullopt};
  target.GetJson("/warn", {});
  ASSERT_EQ(mock_logger.CallCount(), 2);
}

TEST_F(HttpClientTests, TestHttpClientCallbackInvoked) {
  const auto port = mock_server_.ListenOnThread();
  bool called = false;
  HttpClient target{ILogReceiver::Default(), kApiKey, "localhost",
                    static_cast<std::uint16_t>(port),
                    HttpClientCallback{[&called](httplib::Client&) { called = true; }}};
  EXPECT_TRUE(called);
}

std::size_t ReadAll(IReadable& stream) {
  std::vector<std::byte> buffer(std::size_t{1} << 20);
  std::size_t total{};
  while (const auto read_size = stream.ReadSome(buffer.data(), buffer.size())) {
    total += read_size;
  }
  return total;
}

TEST_F(HttpClientTests, TestOpenPostStreamReadsPastPayloadLimit) {
  constexpr std::size_t kSize = CPPHTTPLIB_PAYLOAD_MAX_LENGTH + (std::size_t{1} << 20);
  mock_server_.MockPostBytes("/large", kSize, kSize);
  const auto port = mock_server_.ListenOnThread();
  HttpClient target{ILogReceiver::Default(), kApiKey, "localhost",
                    static_cast<std::uint16_t>(port), std::nullopt};
  const auto stream = target.OpenPostStream("/large", {});
  EXPECT_EQ(ReadAll(*stream), kSize);
}

TEST_F(HttpClientTests, TestOpenPostStreamThrowsOnTruncatedBody) {
  mock_server_.MockPostBytes("/truncated", std::size_t{8} << 20, std::size_t{3} << 20);
  const auto port = mock_server_.ListenOnThread();
  HttpClient target{ILogReceiver::Default(), kApiKey, "localhost",
                    static_cast<std::uint16_t>(port), std::nullopt};
  const auto stream = target.OpenPostStream("/truncated", {});
  EXPECT_THROW(ReadAll(*stream), HttpRequestError);
}
}  // namespace databento::detail::tests
