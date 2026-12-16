#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>  // memcpy
#include <string>
#include <vector>

#include "databento/constants.hpp"  // dataset, kSymbolCstrLen
#include "databento/datetime.hpp"
#include "databento/dbn.hpp"
#include "databento/detail/buffer.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"
#include "databento/v4.hpp"
#include "databento/v4/dbn_encoder.hpp"
#include "databento/v4/dbn_store.hpp"
#include "databento/v4/record.hpp"
#include "zstd_file.hpp"

namespace databento::v4::tests {
namespace {
std::string FixturePath(const std::string& name) {
  return TEST_DATA_DIR "/" + name + ".dbn.zst";
}

std::vector<std::byte> Written(const databento::detail::Buffer& buffer) {
  return {buffer.ReadBegin(), buffer.ReadBegin() + buffer.ReadCapacity()};
}

Metadata MetadataOf(const std::string& name) {
  return DbnStore{FixturePath(name)}.GetMetadata();
}

MboMsg Mbo() {
  MboMsg mbo{};
  mbo.hd = {sizeof(MboMsg) - sizeof(RecordHeader), RType::Mbo, 1, {}, 5'482, {}};
  mbo.price = 3'722'750'000'000;
  return mbo;
}
}  // namespace

class V4DbnEncoderFixtureTests : public testing::TestWithParam<std::string> {};

INSTANTIATE_TEST_SUITE_P(
    TestFiles, V4DbnEncoderFixtureTests,
    testing::Values("opra_test_data.cmbp-1.v4", "opra_test_data.definition.v4",
                    "test_data.bbo-1m.v4", "test_data.bbo-1s.v4",
                    "test_data.cbbo-1s.v4", "test_data.cmbp-1.v4",
                    "test_data.definition.v4", "test_data.imbalance.v4",
                    "test_data.mbo.v4", "test_data.mbp-10.v4", "test_data.mbp-1.v4",
                    "test_data.ohlcv-1d.v4", "test_data.ohlcv-1h.v4",
                    "test_data.ohlcv-1m.v4", "test_data.ohlcv-1s.v4",
                    "test_data.statistics.v4", "test_data.status.v4",
                    "test_data.tbbo.v4", "test_data.trades.v4"),
    [](const testing::TestParamInfo<std::string>& info) {
      auto name = info.param;
      for (auto& c : name) {
        if (c == '-' || c == '.') {
          c = '_';
        }
      }
      return name;
    });

TEST_P(V4DbnEncoderFixtureTests, TestReencodesInputBytes) {
  const auto path = FixturePath(GetParam());
  DbnStore store{path};
  databento::detail::Buffer output;
  DbnEncoder encoder{store.GetMetadata(), &output};
  while (const auto* rec = store.NextRecord()) {
    encoder.EncodeRecord(*rec);
  }
  ASSERT_EQ(Written(output), databento::tests::ReadZstdFile(path)) << path;
}

TEST(V4DbnEncoderTests, TestRequiresLayout) {
  databento::detail::Buffer output;
  const Metadata metadata{3,
                          dataset::kXnasItch,
                          Schema::Trades,
                          {},
                          {},
                          0,
                          SType::RawSymbol,
                          SType::InstrumentId,
                          false,
                          kSymbolCstrLen,
                          {},
                          {},
                          {},
                          {}};
  EXPECT_THROW((DbnEncoder{metadata, &output}), InvalidArgumentError);
}

TEST(V4DbnEncoderTests, TestEncodesStruct) {
  databento::detail::Buffer output;
  DbnEncoder encoder{MetadataOf("test_data.mbo.v4"), &output};
  const auto metadata_len = output.ReadCapacity();
  const auto mbo = Mbo();
  encoder.EncodeRecord(mbo);
  ASSERT_EQ(output.ReadCapacity(), metadata_len + sizeof(mbo));
  EXPECT_EQ(std::memcmp(output.ReadBegin() + metadata_len, &mbo, sizeof(mbo)), 0);
}

TEST(V4DbnEncoderTests, TestRecordSizeMustMatchLayout) {
  databento::detail::Buffer output;
  const auto metadata = MetadataOf("test_data.mbo.v4");
  DbnEncoder encoder{metadata, &output};
  std::vector<std::uint64_t> buffer((sizeof(MboMsg) + 8) / sizeof(std::uint64_t));
  auto mbo = Mbo();
  mbo.hd.length += 8;
  std::memcpy(buffer.data(), &mbo, sizeof(mbo));
  const auto rec = Record::UncheckedFromHeader(
      reinterpret_cast<const RecordHeader*>(buffer.data()), &metadata.layout->Index());
  EXPECT_THROW(encoder.EncodeRecord(rec), InvalidArgumentError);
}

TEST(V4DbnEncoderTests, TestRTypeMustBeInLayout) {
  databento::detail::Buffer output;
  const auto metadata = MetadataOf("test_data.mbo.v4");
  DbnEncoder encoder{metadata, &output};
  TradeMsg trade{};
  trade.hd = {sizeof(TradeMsg) - sizeof(RecordHeader), RType::Mbp0, 1, {}, 5'482, {}};
  const auto rec = Record::UncheckedFromHeader(&trade.hd, &metadata.layout->Index());
  EXPECT_THROW(encoder.EncodeRecord(rec), InvalidArgumentError);
  EXPECT_THROW(encoder.EncodeRecord(trade), InvalidArgumentError);
}

TEST(V4DbnEncoderTests, TestStructHeaderMustMatchStructSize) {
  databento::detail::Buffer output;
  DbnEncoder encoder{MetadataOf("test_data.mbo.v4"), &output};
  auto mbo = Mbo();
  mbo.hd.length += 8;
  EXPECT_THROW(encoder.EncodeRecord(mbo), InvalidArgumentError);
}

TEST(V4DbnEncoderTests, TestStructLayoutMustBeCompiled) {
  DbnStore store{FixturePath("test_data.trades.v4")};
  databento::detail::Buffer output;
  DbnEncoder encoder{store.GetMetadata(), &output};
  const auto* rec = store.NextRecord();
  ASSERT_NE(rec, nullptr);
  auto trade = rec->Get<TradeMsg>();
  trade.hd.length = sizeof(TradeMsg) - sizeof(RecordHeader);
  EXPECT_THROW(encoder.EncodeRecord(trade), InvalidArgumentError);
  encoder.EncodeRecord(*rec);
}

TEST(V4DbnEncoderTests, TestRecordGroupPassesThrough) {
  const auto metadata = MetadataOf("test_data.trades.v4");
  const UnixNanos start_ts{std::chrono::nanoseconds{1'609'160'400'000'000'000}};
  const std::vector<SymbolInterval> intervals{
      {start_ts, UnixNanos{std::chrono::nanoseconds{kUndefTimestamp}}, 5'482, "ESH1",
       "5482"}};
  databento::detail::Buffer group;
  DbnEncoder group_encoder{metadata, &group};
  const auto metadata_len = group.ReadCapacity();
  group_encoder.EncodeRecordGroup(start_ts, intervals);
  const auto group_len = group.ReadCapacity() - metadata_len;
  std::vector<std::uint64_t> aligned(group_len / sizeof(std::uint64_t));
  std::memcpy(aligned.data(), group.ReadBegin() + metadata_len, group_len);
  const auto rec = Record::UncheckedFromHeader(
      reinterpret_cast<const RecordHeader*>(aligned.data()), &metadata.layout->Index());
  EXPECT_EQ(rec.Size(), group_len);

  databento::detail::Buffer output;
  DbnEncoder encoder{metadata, &output};
  encoder.EncodeRecord(rec);
  ASSERT_EQ(Written(output), Written(group));
}

TEST(V4DbnEncoderTests, TestRecordGroupRequiresStartTs) {
  databento::detail::Buffer output;
  DbnEncoder encoder{MetadataOf("test_data.trades.v4"), &output};
  EXPECT_THROW(encoder.EncodeRecordGroup(
                   UnixNanos{std::chrono::nanoseconds{kUndefTimestamp}}, {}),
               InvalidArgumentError);
}
}  // namespace databento::v4::tests
