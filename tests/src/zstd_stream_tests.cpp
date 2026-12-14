#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "databento/compat.hpp"
#include "databento/detail/buffer.hpp"
#include "databento/detail/zstd_stream.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"
#include "databento/file_stream.hpp"

namespace databento::detail::tests {
TEST(ZstdStreamTests, TestMultiFrameFiles) {
  constexpr auto kRecordCount = 8;
  const std::string file_path = TEST_DATA_DIR "/multi-frame.definition.v1.dbn.frag.zst";

  databento::detail::ZstdDecodeStream target{
      std::make_unique<databento::InFileStream>(file_path)};
  for (std::size_t i = 0; i < kRecordCount; ++i) {
    databento::InstrumentDefMsgV1 def_msg;
    target.ReadExact(reinterpret_cast<std::byte*>(&def_msg), sizeof(def_msg));
    EXPECT_EQ(def_msg.hd.rtype, databento::RType::InstrumentDef);
  }
}

TEST(ZstdStreamTests, TestIdentity) {
  std::vector<std::int64_t> source_data;
  for (std::int64_t i = 0; i < 100000; ++i) {
    source_data.emplace_back(i);
  }
  auto size = source_data.size() * sizeof(std::int64_t);
  detail::Buffer mock_io;
  {
    ZstdCompressStream compressor{&mock_io};
    for (auto it = source_data.begin(); it != source_data.end(); it += 100) {
      compressor.WriteAll(reinterpret_cast<const std::byte*>(&*it),
                          100 * sizeof(std::int64_t));
    }
  }
  std::vector<std::byte> res(size);
  ZstdDecodeStream decode{std::make_unique<detail::Buffer>(std::move(mock_io))

  };
  decode.ReadExact(res.data(), size);
}

TEST(ZstdStreamTests, TestFlush) {
  // Test that Flush() makes data available for reading without ending the stream
  const std::string kTestData = "DBN\x01\x00\x00\x00TestData123";
  detail::Buffer mock_io;
  {
    ZstdCompressStream compressor{&mock_io};
    // Write small data that would normally be buffered
    compressor.WriteAll(reinterpret_cast<const std::byte*>(kTestData.data()),
                        kTestData.size());
    compressor.Flush();
    // At this point, data should be in mock_io even though compressor isn't destroyed

    // Write more data after flush
    compressor.WriteAll(reinterpret_cast<const std::byte*>(kTestData.data()),
                        kTestData.size());
    compressor.Flush();
  }

  // Verify we can decode both chunks
  std::vector<std::byte> res(kTestData.size() * 2);
  ZstdDecodeStream decode{std::make_unique<detail::Buffer>(std::move(mock_io))};
  decode.ReadExact(res.data(), kTestData.size() * 2);

  std::string result(reinterpret_cast<const char*>(res.data()), res.size());
  EXPECT_EQ(result, kTestData + kTestData);
}

// Mock IReadable that always returns a timeout
class TimeoutReader : public IReadable {
 public:
  void ReadExact(std::byte*, std::size_t) override {
    throw std::runtime_error{"TimeoutReader does not support ReadExact"};
  }
  std::size_t ReadSome(std::byte*, std::size_t) override { return 0; }
  Result ReadSome(std::byte*, std::size_t, std::chrono::milliseconds) override {
    return {0, Status::Timeout};
  }
};

TEST(ZstdStreamTests, TestDecodeTimeout) {
  ZstdDecodeStream target{std::make_unique<TimeoutReader>()};

  std::vector<std::byte> buffer(100);
  auto result =
      target.ReadSome(buffer.data(), buffer.size(), std::chrono::milliseconds{100});

  EXPECT_EQ(result.read_size, 0);
  EXPECT_EQ(result.status, IReadable::Status::Timeout);
}

// Mock IReadable that serves a truncated zstd frame and then reports EOF
class TruncatedStreamReader : public IReadable {
 public:
  explicit TruncatedStreamReader(std::vector<std::byte> data)
      : data_{std::move(data)} {}

  void ReadExact(std::byte*, std::size_t) override {
    throw std::runtime_error{"TruncatedStreamReader does not support ReadExact"};
  }
  std::size_t ReadSome(std::byte* buffer, std::size_t max_length) override {
    const auto read_size = std::min(max_length, data_.size() - pos_);
    std::copy(data_.begin() + static_cast<std::ptrdiff_t>(pos_),
              data_.begin() + static_cast<std::ptrdiff_t>(pos_ + read_size), buffer);
    pos_ += read_size;
    return read_size;
  }
  Result ReadSome(std::byte* buffer, std::size_t max_length,
                  std::chrono::milliseconds) override {
    const auto read_size = ReadSome(buffer, max_length);
    return {read_size, read_size > 0 ? Status::Ok : Status::Closed};
  }

 private:
  std::vector<std::byte> data_;
  std::size_t pos_ = 0;
};

TEST(ZstdStreamTests, TestReadExactTruncatedStream) {
  // Compress enough data that the first few frame bytes can't end the frame
  detail::Buffer compressed;
  {
    const std::string test_data(4096, 'x');
    ZstdCompressStream compressor{&compressed};
    compressor.WriteAll(reinterpret_cast<const std::byte*>(test_data.data()),
                        test_data.size());
  }
  std::vector<std::byte> full_frame(compressed.ReadCapacity());
  std::copy(compressed.ReadBegin(), compressed.ReadEnd(), full_frame.begin());

  // Serve only a small prefix of the frame, then EOF
  constexpr std::size_t kTruncatedLen = 8;
  ZstdDecodeStream target{
      std::make_unique<TruncatedStreamReader>(std::vector<std::byte>{
          full_frame.begin(),
          full_frame.begin() + static_cast<std::ptrdiff_t>(kTruncatedLen)})};

  std::vector<std::byte> out(4096);
  EXPECT_THROW(target.ReadExact(out.data(), out.size()), databento::DbnResponseError);
}
}  // namespace databento::detail::tests
