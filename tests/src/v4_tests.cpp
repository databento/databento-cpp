#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>  // memcpy
#include <string_view>
#include <type_traits>

#include "databento/datetime.hpp"  // TimeDeltaNanos, UnixNanos
#include "databento/enums.hpp"
#include "databento/record.hpp"  // BidAskPair
#include "databento/v4.hpp"
#include "databento/v4/fields.hpp"

namespace databento::v4::tests {
TEST(V4Tests, TestHasRType) {
  EXPECT_TRUE(Mbp1Msg::HasRType(RType::Mbp1));
  EXPECT_TRUE(Mbp1Msg::HasRType(RType::Tbbo));
  EXPECT_TRUE(TbboMsg::HasRType(RType::Tbbo));
  EXPECT_FALSE(Mbp1Msg::HasRType(RType::Mbp0));
  EXPECT_TRUE(MboMsg::HasRType(RType::Mbo));
  EXPECT_FALSE(MboMsg::HasRType(0x01A0));
}

TEST(V4Tests, TestRecordHeaderSize) {
  const RecordHeader hd{
      sizeof(MboMsg) - sizeof(RecordHeader), RType::Mbo, 1, {}, 5482, UnixNanos{}};
  EXPECT_EQ(hd.Size(), sizeof(MboMsg));
}

TEST(V4Tests, TestFramingRecordSizeCountsTrailer) {
  constexpr std::uint16_t kLength = 8;
  constexpr std::uint16_t kRecordGroupHeader = 0xFE;
  constexpr std::uint32_t kTrailerLength = 48;
  alignas(RecordHeader) std::array<std::byte, 32> frame{};
  std::memcpy(frame.data(), &kLength, sizeof(kLength));
  std::memcpy(&frame[2], &kRecordGroupHeader, sizeof(kRecordGroupHeader));
  std::memcpy(&frame[4], &kTrailerLength, sizeof(kTrailerLength));
  const auto* hd = reinterpret_cast<const RecordHeader*>(frame.data());
  EXPECT_EQ(hd->Size(), 24 + kLength + kTrailerLength);
}

template <typename T>
constexpr FieldTraits<T> TraitsOf(Field<T> /*field*/) {
  return {};
}

TEST(V4Tests, TestFieldTraits) {
  using PriceTraits = decltype(TraitsOf(fields::kPrice));
  EXPECT_EQ(PriceTraits::kTypeId, 0x0B);
  EXPECT_EQ(PriceTraits::kArrayWireSize, 0);
  EXPECT_TRUE(PriceTraits::kLabelName.empty());

  using SideTraits = decltype(TraitsOf(fields::kSide));
  EXPECT_EQ(SideTraits::kTypeId, 0x20);
  EXPECT_EQ(SideTraits::kLabelName, "Side");

  using StatTypeTraits = decltype(TraitsOf(fields::kStatType));
  EXPECT_EQ(StatTypeTraits::kTypeId, 0x22);
  EXPECT_EQ(StatTypeTraits::kLabelName, "StatType");

  using LevelsTraits = decltype(TraitsOf(fields::kLevels10));
  EXPECT_TRUE((std::is_same_v<LevelsTraits, FieldTraits<std::array<BidAskPair, 10>>>));
  EXPECT_EQ(LevelsTraits::kTypeId, 0x40);
  EXPECT_EQ(LevelsTraits::kArrayWireSize, 320);

  EXPECT_EQ(fields::kRawSymbol.id, 0x2F);
  EXPECT_TRUE(
      (std::is_same_v<decltype(fields::kRawSymbol), const Field<std::string_view>>));
}

TEST(V4Tests, TestMboMsgToString) {
  const MboMsg target{
      RecordHeader{sizeof(MboMsg) - sizeof(RecordHeader),
                   RType::Mbo,
                   1,
                   {},
                   5482,
                   UnixNanos{std::chrono::nanoseconds{1'609'160'400'000'000'000}}},
      16,
      5'500'000'000,
      3,
      {},
      14,
      Action::Add,
      Side::Ask,
      UnixNanos{std::chrono::nanoseconds{1'609'160'400'000'000'100}},
      TimeDeltaNanos{22'000},
      1'002'375};
  EXPECT_EQ(ToString(target), R"(MboMsg {
    hd = RecordHeader { length = 40, rtype = 160, publisher_id = 1, instrument_id = 5482, ts_event = 2020-12-28T13:00:00.000000000Z },
    order_id = 16,
    price = 5.500000000,
    size = 3,
    flags = 0,
    channel_id = 14,
    action = Add,
    side = Ask,
    ts_recv = 2020-12-28T13:00:00.000000100Z,
    ts_in_delta = 22000,
    sequence = 1002375
})");
}
}  // namespace databento::v4::tests
