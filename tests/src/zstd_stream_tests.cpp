#include <gtest/gtest.h>
#include <zstd.h>

#include <algorithm>  // copy_n, min
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>  // memcmp
#include <memory>
#include <numeric>  // iota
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

class QuietReader : public IReadable {
 public:
  explicit QuietReader(std::vector<std::byte> data) : data_{std::move(data)} {}

  void ReadExact(std::byte*, std::size_t) override {
    throw std::runtime_error{"QuietReader does not support ReadExact"};
  }
  std::size_t ReadSome(std::byte* buffer, std::size_t max_size) override {
    const auto size = std::min(max_size, data_.size() - pos_);
    std::copy_n(data_.begin() + static_cast<std::ptrdiff_t>(pos_), size, buffer);
    pos_ += size;
    return size;
  }
  Result ReadSome(std::byte* buffer, std::size_t max_size,
                  std::chrono::milliseconds) override {
    const auto size = ReadSome(buffer, max_size);
    return {size, size > 0 ? Status::Ok : Status::Timeout};
  }

 private:
  std::vector<std::byte> data_;
  std::size_t pos_{};
};

TEST(ZstdStreamTests, TestReadSomeReturnsDecodedDataWithoutNewInput) {
  std::vector<std::int64_t> burst(1 << 17);
  std::iota(burst.begin(), burst.end(), 0);
  const auto burst_size = burst.size() * sizeof(std::int64_t);
  std::vector<std::byte> compressed(::ZSTD_compressBound(burst_size));
  const std::unique_ptr<ZSTD_CCtx, std::size_t (*)(ZSTD_CCtx*)> cctx{
      ::ZSTD_createCCtx(), ::ZSTD_freeCCtx};
  ZSTD_inBuffer z_in{burst.data(), burst_size, 0};
  ZSTD_outBuffer z_out{compressed.data(), compressed.size(), 0};
  ASSERT_EQ(::ZSTD_compressStream2(cctx.get(), &z_out, &z_in, ::ZSTD_e_flush), 0);
  compressed.resize(z_out.pos);

  ZstdDecodeStream target{std::make_unique<QuietReader>(std::move(compressed))};
  std::vector<std::byte> res(burst_size);
  std::size_t total{};
  while (total < res.size()) {
    const auto result =
        target.ReadSome(&res[total], std::min<std::size_t>(1024, res.size() - total),
                        std::chrono::milliseconds{1});
    if (result.read_size == 0) {
      break;
    }
    total += result.read_size;
  }
  ASSERT_EQ(total, burst_size);
  EXPECT_EQ(std::memcmp(res.data(), burst.data(), burst_size), 0);
}

TEST(ZstdStreamTests, TestReadExactTruncatedFrame) {
  const std::string data(4096, 'x');
  detail::Buffer compressed;
  {
    ZstdCompressStream compressor{&compressed};
    compressor.WriteAll(reinterpret_cast<const std::byte*>(data.data()), data.size());
  }
  auto truncated = std::make_unique<detail::Buffer>();
  truncated->WriteAll(compressed.ReadBegin(), 8);
  ZstdDecodeStream target{std::move(truncated)};

  std::vector<std::byte> res(data.size());
  EXPECT_THROW(target.ReadExact(res.data(), res.size()), DbnResponseError);
}

TEST(ZstdStreamTests, TestReadExactAcrossFramesWithoutChecksum) {
  const std::string data = "DBNframe";
  std::vector<std::byte> frames(2 * ::ZSTD_compressBound(data.size() / 2));
  std::size_t frames_size{};
  for (std::size_t offset = 0; offset < data.size(); offset += data.size() / 2) {
    frames_size += ::ZSTD_compress(&frames[frames_size], frames.size() - frames_size,
                                   &data[offset], data.size() / 2, 1);
  }
  auto input = std::make_unique<detail::Buffer>();
  input->WriteAll(frames.data(), frames_size);
  ZstdDecodeStream target{std::move(input)};

  std::string res(data.size(), '\0');
  target.ReadExact(reinterpret_cast<std::byte*>(res.data()), res.size());
  EXPECT_EQ(res, data);
}
}  // namespace databento::detail::tests
