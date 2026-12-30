#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>  // memcpy
#include <functional>
#include <memory>  // make_unique
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "databento/constants.hpp"  // kUndefPrice
#include "databento/datetime.hpp"
#include "databento/dbn.hpp"
#include "databento/dbn_decoder.hpp"
#include "databento/dbn_encoder.hpp"
#include "databento/detail/buffer.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"
#include "databento/log.hpp"
#include "databento/record.hpp"
#include "databento/v4.hpp"
#include "databento/v4/dbn_decoder.hpp"
#include "databento/v4/dbn_store.hpp"
#include "databento/v4/fields.hpp"
#include "databento/v4/record.hpp"
#include "databento/with_ts_out.hpp"
#include "mock/mock_log_receiver.hpp"
#include "zstd_file.hpp"

namespace databento::v4::tests {
namespace {
std::string FixturePath(const std::string& name) {
  return TEST_DATA_DIR "/" + name + ".dbn.zst";
}

std::string TestName(std::string name) {
  for (auto& c : name) {
    if (c == '-' || c == '.') {
      c = '_';
    }
  }
  return name;
}

template <typename T, typename U>
void ExpectField(const Record& rec, Field<T> field, const U& expected) {
  const auto value = rec.Field(field);
  ASSERT_TRUE(value.has_value()) << "field " << field.id;
  EXPECT_EQ(*value, expected) << "field " << field.id;
}

void ExpectPrice(const Record& rec, Field<Decimal> field, std::int64_t expected) {
  const auto value = rec.Field(field);
  ASSERT_TRUE(value.has_value()) << "field " << field.id;
  EXPECT_EQ(value->raw, expected) << "field " << field.id;
  EXPECT_EQ(value->scale, -9) << "field " << field.id;
}

template <typename R>
void ExpectHeader(const Record& rec, const R& v3) {
  EXPECT_EQ(rec.Header().ts_event, v3.hd.ts_event);
  EXPECT_EQ(rec.Header().publisher_id, v3.hd.publisher_id);
  EXPECT_EQ(rec.Header().instrument_id, v3.hd.instrument_id);
  EXPECT_EQ(rec.IndexTs(), v3.IndexTs());
}

std::vector<std::vector<std::byte>> RecordBytes(const std::string& path,
                                                VersionUpgradePolicy upgrade_policy) {
  DbnDecoder decoder{ILogReceiver::Default(), std::make_unique<InFileStream>(path),
                     upgrade_policy};
  decoder.DecodeMetadata();
  std::vector<std::vector<std::byte>> res;
  while (const auto* rec = decoder.DecodeRecord()) {
    const auto* begin = reinterpret_cast<const std::byte*>(&rec->Header());
    res.emplace_back(begin, begin + rec->Size());
  }
  return res;
}
}  // namespace

class V4FixtureTests : public testing::TestWithParam<std::string> {
 protected:
  databento::tests::mock::MockLogReceiver logger_ =
      databento::tests::mock::MockLogReceiver::AssertNoLogs(LogLevel::Warning);
};

INSTANTIATE_TEST_SUITE_P(
    TestFiles, V4FixtureTests,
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
      return TestName(info.param);
    });

TEST_P(V4FixtureTests, TestDecodesEveryRecordThroughTheLayout) {
  DbnStore store{&logger_, FixturePath(GetParam()), VersionUpgradePolicy::ExpectV4};
  const auto& metadata = store.GetMetadata();
  EXPECT_EQ(metadata.version, kDbnVersion);
  ASSERT_TRUE(metadata.layout.has_value());
  std::size_t count{};
  while (const auto* rec = store.NextRecord()) {
    ++count;
    const auto* record_layout =
        metadata.layout->Index().FindRecordLayout(rec->Header().rtype);
    ASSERT_NE(record_layout, nullptr);
    EXPECT_EQ(rec->Size(), record_layout->record_size);
    EXPECT_EQ(rec->Verdict(), Verdict::Compiled);
    ExpectField(*rec, fields::kHd, rec->Header());
  }
  EXPECT_EQ(count == 0, GetParam() == "test_data.ohlcv-1d.v4");
}

using FieldCheck = std::function<void(const databento::Record&, const Record&)>;

struct SchemaCase {
  std::string schema;
  FieldCheck check;
};

class V4SchemaTests : public testing::TestWithParam<SchemaCase> {
 protected:
  databento::tests::mock::MockLogReceiver logger_ =
      databento::tests::mock::MockLogReceiver::AssertNoLogs(LogLevel::Warning);
};

template <typename R, std::size_t N>
FieldCheck CheckMbp(Field<std::array<BidAskPair, N>> levels) {
  return [levels](const databento::Record& v3_rec, const Record& rec) {
    const auto& v3 = v3_rec.Get<R>();
    ExpectHeader(rec, v3);
    ExpectPrice(rec, fields::kPrice, v3.price);
    ExpectField(rec, fields::kSize, v3.size);
    ExpectField(rec, fields::kAction, v3.action);
    ExpectField(rec, fields::kSide, v3.side);
    ExpectField(rec, fields::kFlags, v3.flags);
    ExpectField(rec, fields::kTsRecv, v3.ts_recv);
    ExpectField(rec, fields::kTsInDelta, v3.ts_in_delta);
    ExpectField(rec, fields::kSequence, v3.sequence);
    ExpectField(rec, levels, v3.levels);
  };
}

template <typename R>
FieldCheck CheckOhlcv() {
  return [](const databento::Record& v3_rec, const Record& rec) {
    const auto& v3 = v3_rec.Get<R>();
    ExpectHeader(rec, v3);
    ExpectPrice(rec, fields::kOpen, v3.open);
    ExpectPrice(rec, fields::kHigh, v3.high);
    ExpectPrice(rec, fields::kLow, v3.low);
    ExpectPrice(rec, fields::kClose, v3.close);
    ExpectField(rec, fields::kVolume, v3.volume);
  };
}

std::vector<SchemaCase> SchemaCases() {
  return {
      {"mbo",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::MboMsg>();
         ExpectHeader(rec, v3);
         ExpectField(rec, fields::kOrderId, v3.order_id);
         ExpectPrice(rec, fields::kPrice, v3.price);
         ExpectField(rec, fields::kSize, v3.size);
         ExpectField(rec, fields::kFlags, v3.flags);
         ExpectField(rec, fields::kChannelId, v3.channel_id);
         ExpectField(rec, fields::kAction, v3.action);
         ExpectField(rec, fields::kSide, v3.side);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectField(rec, fields::kTsInDelta, v3.ts_in_delta);
         ExpectField(rec, fields::kSequence, v3.sequence);
       }},
      {"trades",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::TradeMsg>();
         ExpectHeader(rec, v3);
         ExpectPrice(rec, fields::kPrice, v3.price);
         ExpectField(rec, fields::kSize, v3.size);
         ExpectField(rec, fields::kAction, v3.action);
         ExpectField(rec, fields::kSide, v3.side);
         ExpectField(rec, fields::kFlags, v3.flags);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectField(rec, fields::kTsInDelta, v3.ts_in_delta);
         ExpectField(rec, fields::kSequence, v3.sequence);
       }},
      {"tbbo", CheckMbp<databento::Mbp1Msg>(fields::kLevels1)},
      {"mbp-1", CheckMbp<databento::Mbp1Msg>(fields::kLevels1)},
      {"mbp-10", CheckMbp<databento::Mbp10Msg>(fields::kLevels10)},
      {"cmbp-1",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::Cmbp1Msg>();
         ExpectHeader(rec, v3);
         ExpectPrice(rec, fields::kPrice, v3.price);
         ExpectField(rec, fields::kSize, v3.size);
         ExpectField(rec, fields::kAction, v3.action);
         ExpectField(rec, fields::kSide, v3.side);
         ExpectField(rec, fields::kFlags, v3.flags);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectField(rec, fields::kTsInDelta, v3.ts_in_delta);
         ExpectField(rec, fields::kConsolidatedLevels1, v3.levels);
       }},
      {"cbbo-1s",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::CbboMsg>();
         ExpectHeader(rec, v3);
         ExpectPrice(rec, fields::kPrice, v3.price);
         ExpectField(rec, fields::kSize, v3.size);
         ExpectField(rec, fields::kSide, v3.side);
         ExpectField(rec, fields::kFlags, v3.flags);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectField(rec, fields::kConsolidatedLevels1, v3.levels);
       }},
      {"bbo-1s",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::BboMsg>();
         ExpectHeader(rec, v3);
         ExpectPrice(rec, fields::kPrice, v3.price);
         ExpectField(rec, fields::kSize, v3.size);
         ExpectField(rec, fields::kSide, v3.side);
         ExpectField(rec, fields::kFlags, v3.flags);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectField(rec, fields::kSequence, v3.sequence);
         ExpectField(rec, fields::kLevels1, v3.levels);
       }},
      {"bbo-1m",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::BboMsg>();
         ExpectHeader(rec, v3);
         ExpectPrice(rec, fields::kPrice, v3.price);
         ExpectField(rec, fields::kLevels1, v3.levels);
       }},
      {"ohlcv-1d", CheckOhlcv<databento::OhlcvMsg>()},
      {"ohlcv-1h", CheckOhlcv<databento::OhlcvMsg>()},
      {"ohlcv-1m", CheckOhlcv<databento::OhlcvMsg>()},
      {"ohlcv-1s", CheckOhlcv<databento::OhlcvMsg>()},
      {"definition",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::InstrumentDefMsg>();
         ExpectHeader(rec, v3);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectPrice(rec, fields::kMinPriceIncrement, v3.min_price_increment);
         ExpectField(rec, fields::kRawInstrumentId, v3.raw_instrument_id);
         ExpectField(rec, fields::kMinLotSizeRoundLot, v3.min_lot_size_round_lot);
         ExpectField(rec, fields::kSecurityUpdateAction, v3.security_update_action);
         ExpectField(rec, fields::kInstrumentClass, v3.instrument_class);
         ExpectField(rec, fields::kRawSymbol, std::string_view{v3.RawSymbol()});
         ExpectField(rec, fields::kExchange, std::string_view{v3.Exchange()});
         ExpectField(rec, fields::kCurrency, std::string_view{v3.Currency()});
         ExpectField(rec, fields::kExpiration, v3.expiration);
         ExpectPrice(rec, fields::kStrikePrice, v3.strike_price);
         ExpectField(rec, fields::kMarketDepthImplied, v3.market_depth_implied);
       }},
      {"imbalance",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::ImbalanceMsg>();
         ExpectHeader(rec, v3);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectPrice(rec, fields::kRefPrice, v3.ref_price);
         ExpectPrice(rec, fields::kContBookClrPrice, v3.cont_book_clr_price);
         ExpectPrice(rec, fields::kAuctInterestClrPrice, v3.auct_interest_clr_price);
         ExpectField(rec, fields::kPairedQty, v3.paired_qty);
         ExpectField(rec, fields::kTotalImbalanceQty, v3.total_imbalance_qty);
         ExpectField(rec, fields::kAuctionType, v3.auction_type);
         ExpectField(rec, fields::kSide, v3.side);
         ExpectField(rec, fields::kAuctionTime, v3.auction_time);
         ExpectPrice(rec, fields::kUpperCollar, v3.upper_collar);
         ExpectField(rec, fields::kUnpairedSide, v3.unpaired_side);
         ExpectField(rec, fields::kSignificantImbalance, v3.significant_imbalance);
       }},
      {"statistics",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::StatMsg>();
         ExpectHeader(rec, v3);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectField(rec, fields::kTsRef, v3.ts_ref);
         ExpectPrice(rec, fields::kPrice, v3.price);
         ExpectField(rec, fields::kQuantity, v3.quantity);
         ExpectField(rec, fields::kSequence, v3.sequence);
         ExpectField(rec, fields::kTsInDelta, v3.ts_in_delta);
         ExpectField(rec, fields::kStatType, v3.stat_type);
         ExpectField(rec, fields::kUpdateAction, v3.update_action);
         ExpectField(rec, fields::kStatFlags, v3.stat_flags);
       }},
      {"status",
       [](const databento::Record& v3_rec, const Record& rec) {
         const auto& v3 = v3_rec.Get<databento::StatusMsg>();
         ExpectHeader(rec, v3);
         ExpectField(rec, fields::kTsRecv, v3.ts_recv);
         ExpectField(rec, fields::kStatusAction, v3.action);
         ExpectField(rec, fields::kReason, v3.reason);
         ExpectField(rec, fields::kTradingEvent, v3.trading_event);
         ExpectField(rec, fields::kIsTrading, v3.is_trading);
         ExpectField(rec, fields::kIsQuoting, v3.is_quoting);
         ExpectField(rec, fields::kIsShortSellRestricted, v3.is_short_sell_restricted);
       }},
  };
}

INSTANTIATE_TEST_SUITE_P(TestFiles, V4SchemaTests, testing::ValuesIn(SchemaCases()),
                         [](const testing::TestParamInfo<SchemaCase>& info) {
                           return TestName(info.param.schema);
                         });

TEST_P(V4SchemaTests, TestFieldsMatchV3) {
  const auto& schema = GetParam().schema;
  databento::DbnDecoder v3_decoder{
      &logger_,
      std::make_unique<InFileStream>(FixturePath("test_data." + schema + ".v3")),
      VersionUpgradePolicy::AsIs};
  DbnDecoder decoder{
      &logger_,
      std::make_unique<InFileStream>(FixturePath("test_data." + schema + ".v4")),
      VersionUpgradePolicy::ExpectV4};
  v3_decoder.DecodeMetadata();
  decoder.DecodeMetadata();
  std::size_t count{};
  while (const auto* rec = decoder.DecodeRecord()) {
    const auto* v3_rec = v3_decoder.DecodeRecord();
    ASSERT_NE(v3_rec, nullptr);
    GetParam().check(*v3_rec, *rec);
    ++count;
  }
  EXPECT_EQ(v3_decoder.DecodeRecord(), nullptr);
  EXPECT_EQ(count == 0, schema == "ohlcv-1d");
}

TEST_P(V4SchemaTests, TestUpgradedV3MatchesV4) {
  const auto& schema = GetParam().schema;
  ASSERT_EQ(RecordBytes(FixturePath("test_data." + schema + ".v3"),
                        VersionUpgradePolicy::UpgradeToV4),
            RecordBytes(FixturePath("test_data." + schema + ".v4"),
                        VersionUpgradePolicy::ExpectV4));
}

TEST(V4DbnDecoderTests, TestOpraCmbp1ExtensionFields) {
  DbnStore store{FixturePath("opra_test_data.cmbp-1.v4")};
  const auto& layout = store.GetMetadata().layout;
  ASSERT_TRUE(layout.has_value());
  const auto trade_id = layout->OffsetOf(RType::Cmbp1, fields::kTradeId);
  const auto trade_condition = layout->OffsetOf(RType::Cmbp1, fields::kTradeCondition);
  ASSERT_TRUE(trade_id.has_value());
  ASSERT_TRUE(trade_condition.has_value());
  EXPECT_TRUE(trade_id->IsExtension());
  EXPECT_EQ(trade_id->Offset(), sizeof(Cmbp1Msg));
  EXPECT_FALSE(layout->OffsetOf(RType::Cmbp1, fields::kPrice)->IsExtension());
  EXPECT_FALSE(layout->OffsetOf(RType::Cmbp1, fields::kTsOut).has_value());
  EXPECT_TRUE(layout->OffsetsOf(fields::kTsOut).empty());

  const auto* quote = store.NextRecord();
  ASSERT_NE(quote, nullptr);
  EXPECT_EQ(quote->Get<Cmbp1Msg>().action, Action::Add);
  EXPECT_EQ(quote->FieldAt(*trade_id), 0);
  EXPECT_EQ(quote->Field(fields::kTradeCondition), '\0');
  EXPECT_EQ(quote->FieldAt(*trade_condition), '\0');
  EXPECT_FALSE(quote->Field(fields::kTsOut).has_value());

  const auto* trade = store.NextRecord();
  ASSERT_NE(trade, nullptr);
  const auto& trade_msg = trade->Get<Cmbp1Msg>();
  EXPECT_EQ(trade_msg.action, Action::Trade);
  ExpectPrice(*trade, fields::kPrice, trade_msg.price);
  EXPECT_EQ(trade->FieldAt(*trade_id), 4'118'203);
  EXPECT_EQ(trade->FieldAt(layout->OffsetsOf(fields::kTradeId)), 4'118'203);
  EXPECT_EQ(trade->FieldAt(*trade_condition), 'I');
  EXPECT_EQ(store.NextRecord(), nullptr);
}

TEST(V4DbnDecoderTests, TestDynamicLayoutBlocksCast) {
  DbnStore store{FixturePath("test_data.trades-dynamic.v4")};
  const auto* rec = store.NextRecord();
  ASSERT_NE(rec, nullptr);
  EXPECT_TRUE(rec->Holds<TradeMsg>());
  EXPECT_EQ(rec->Verdict(), Verdict::Dynamic);
  EXPECT_EQ(rec->GetIf<TradeMsg>(), nullptr);
  EXPECT_THROW(rec->Get<TradeMsg>(), InvalidArgumentError);
  EXPECT_EQ(rec->IndexTs(), rec->Header().ts_event);
  EXPECT_TRUE(rec->Field(fields::kPrice).has_value());
  EXPECT_FALSE(rec->Field(fields::kSize).has_value());
}

TEST(V4DbnDecoderTests, TestOpraDefinitionExtensionFields) {
  DbnStore store{FixturePath("opra_test_data.definition.v4")};
  const auto& layout = store.GetMetadata().layout;
  ASSERT_TRUE(layout.has_value());
  const auto raw_symbol = layout->OffsetOf(RType::InstrumentDef, fields::kRawSymbol);
  ASSERT_TRUE(raw_symbol.has_value());
  EXPECT_FALSE(raw_symbol->IsExtension());
  EXPECT_EQ(raw_symbol->Size(), 22);
  const auto expiration = layout->OffsetOf(RType::InstrumentDef, fields::kExpiration);
  ASSERT_TRUE(expiration.has_value());
  EXPECT_TRUE(expiration->IsExtension());

  for (const auto& [instrument_id, symbol] :
       {std::pair<std::uint64_t, std::string_view>{1'358'954'914,
                                                   "SPY   251219P00670000"},
        {1'291'846'498, "SPY   251219C00670000"}}) {
    const auto* rec = store.NextRecord();
    ASSERT_NE(rec, nullptr);
    EXPECT_EQ(rec->Header().instrument_id, instrument_id);
    EXPECT_EQ(rec->FieldAt(*raw_symbol), symbol);
    EXPECT_EQ(rec->FieldAt(*expiration),
              UnixNanos{std::chrono::nanoseconds{1'766'102'400'000'000'000}});
    ExpectPrice(*rec, fields::kStrikePrice, 670'000'000'000);
    EXPECT_EQ(rec->Field(fields::kUnderlyingId), 13);
    EXPECT_EQ(rec->Field(fields::kAsset), "SPY");
    EXPECT_EQ(rec->Field(fields::kUnderlying), "SPY");
    EXPECT_EQ(rec->Field(fields::kSecurityType), "OPT");
    EXPECT_EQ(rec->Field(fields::kExchange), "OPRA");
    EXPECT_FALSE(rec->Field(fields::kTsOut).has_value());
  }
  EXPECT_EQ(store.NextRecord(), nullptr);
}

TEST(V4DbnDecoderTests, TestUpgradesV3TsOutToExtensionField) {
  const UnixNanos ts_out{std::chrono::nanoseconds{1'697'240'529'000'000'200}};
  auto buffer = std::make_unique<databento::detail::Buffer>();
  const databento::Metadata metadata{3,
                                     dataset::kXnasItch,
                                     Schema::Trades,
                                     {},
                                     {},
                                     0,
                                     SType::RawSymbol,
                                     SType::InstrumentId,
                                     true,
                                     kSymbolCstrLen,
                                     {},
                                     {},
                                     {},
                                     {}};
  databento::DbnEncoder encoder{metadata, buffer.get()};
  databento::TradeMsg trade{};
  trade.hd = {sizeof(trade) / databento::RecordHeader::kLengthMultiplier,
              RType::Mbp0,
              1,
              7,
              {}};
  trade.price = 4'500'250'000'000;
  encoder.EncodeRecord(WithTsOut<databento::TradeMsg>{trade, ts_out});

  DbnDecoder decoder{ILogReceiver::Default(), std::move(buffer),
                     VersionUpgradePolicy::UpgradeToV4};
  const auto upgraded = decoder.DecodeMetadata();
  EXPECT_EQ(upgraded.version, kDbnVersion);
  ASSERT_TRUE(upgraded.layout.has_value());
  const auto offsets = upgraded.layout->OffsetsOf(fields::kTsOut);
  ASSERT_EQ(offsets.size(), 1);
  EXPECT_TRUE(offsets[0].IsExtension());
  const auto* rec = decoder.DecodeRecord();
  ASSERT_NE(rec, nullptr);
  EXPECT_EQ(rec->Get<TradeMsg>().price, trade.price);
  EXPECT_EQ(rec->Get<TradeMsg>().hd.instrument_id, 7);
  EXPECT_EQ(rec->Field(fields::kTsOut), ts_out);
  EXPECT_EQ(rec->FieldAt(offsets), ts_out);
  EXPECT_EQ(decoder.DecodeRecord(), nullptr);
}

TEST(V4DbnDecoderTests, TestExpectV4RejectsV3) {
  DbnDecoder decoder{ILogReceiver::Default(),
                     std::make_unique<InFileStream>(FixturePath("test_data.trades.v3")),
                     VersionUpgradePolicy::ExpectV4};
  EXPECT_THROW(decoder.DecodeMetadata(), DbnResponseError);
}

TEST(V4DbnDecoderTests, TestPreV4PolicyRejectsV4) {
  DbnDecoder decoder{ILogReceiver::Default(),
                     std::make_unique<InFileStream>(FixturePath("test_data.trades.v4")),
                     VersionUpgradePolicy::UpgradeToV3};
  EXPECT_THROW(decoder.DecodeMetadata(), DbnResponseError);
}

TEST(V4DbnDecoderTests, TestRecordLengthMustKeepAlignment) {
  auto stream = databento::tests::ReadZstdFile(FixturePath("test_data.trades.v4"));
  std::uint32_t metadata_len{};
  std::memcpy(&metadata_len, &stream[4], sizeof(metadata_len));
  const auto first_record = std::size_t{8} + metadata_len;
  RecordHeader header{};
  std::memcpy(&header, &stream[first_record], sizeof(header));
  const auto first_end = first_record + header.Size();
  ++header.length;
  std::memcpy(&stream[first_record], &header, sizeof(header));
  stream.insert(stream.begin() + static_cast<std::ptrdiff_t>(first_end), std::byte{});

  auto buffer = std::make_unique<databento::detail::Buffer>();
  buffer->WriteAll(stream.data(), stream.size());
  DbnDecoder decoder{ILogReceiver::Default(), std::move(buffer),
                     VersionUpgradePolicy::ExpectV4};
  decoder.DecodeMetadata();
  EXPECT_THROW(decoder.DecodeRecord(), DbnResponseError);
}
}  // namespace databento::v4::tests
