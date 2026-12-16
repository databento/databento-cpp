#include <date/date.h>
#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>  // out_of_range
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include "databento/compat.hpp"
#include "databento/constants.hpp"
#include "databento/datetime.hpp"
#include "databento/dbn.hpp"
#include "databento/dbn_encoder.hpp"
#include "databento/dbn_store.hpp"
#include "databento/detail/buffer.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"
#include "databento/ireadable.hpp"
#include "databento/log.hpp"
#include "databento/publishers.hpp"
#include "databento/record.hpp"
#include "databento/symbol_map.hpp"
#include "databento/timeseries.hpp"  // KeepGoing
#include "databento/v4.hpp"
#include "databento/v4/dbn_decoder.hpp"
#include "databento/v4/dbn_encoder.hpp"
#include "databento/v4/dbn_store.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"
#include "databento/v4/record.hpp"
#include "databento/v4/record_group.hpp"

namespace databento::tests {
Metadata GenMetadata() {
  Metadata metadata{
      kDbnVersion,
      ToString(Dataset::XnasItch),
      Schema::Trades,
      {date::sys_days{date::year{2023} / 7 / 1}},
      {date::sys_days{date::year{2023} / 8 / 1}},
      {},
      SType::RawSymbol,
      SType::InstrumentId,
      false,
      kSymbolCstrLen,
      {},
      {},
      {},
      {{"AAPL", {{date::year{2023} / 7 / 1, date::year{2023} / 8 / 1, "32"}}},
       {"TSLA",
        {{date::year{2023} / 7 / 1, date::year{2023} / 7 / 3, "10221"},
         {date::year{2023} / 7 / 3, date::year{2023} / 7 / 5, "10213"},
         {date::year{2023} / 7 / 5, date::year{2023} / 7 / 6, "10209"},
         {date::year{2023} / 7 / 6, date::year{2023} / 7 / 7, "10206"},
         {date::year{2023} / 7 / 7, date::year{2023} / 7 / 10, "10201"},
         {date::year{2023} / 7 / 10, date::year{2023} / 7 / 11, "10193"},
         {date::year{2023} / 7 / 11, date::year{2023} / 7 / 12, "10192"},
         {date::year{2023} / 7 / 12, date::year{2023} / 7 / 13, "10189"},
         {date::year{2023} / 7 / 13, date::year{2023} / 7 / 14, "10191"},
         {date::year{2023} / 7 / 14, date::year{2023} / 7 / 17, "10188"},
         {date::year{2023} / 7 / 17, date::year{2023} / 7 / 20, "10186"},
         {date::year{2023} / 7 / 20, date::year{2023} / 7 / 21, "10184"},
         {date::year{2023} / 7 / 21, date::year{2023} / 7 / 24, "10181"},
         {date::year{2023} / 7 / 24, date::year{2023} / 7 / 25, "10174"},
         {date::year{2023} / 7 / 25, date::year{2023} / 7 / 26, "10172"},
         {date::year{2023} / 7 / 26, date::year{2023} / 7 / 27, "10169"},
         {date::year{2023} / 7 / 27, date::year{2023} / 7 / 28, "10168"},
         {date::year{2023} / 7 / 28, date::year{2023} / 7 / 31, "10164"},
         {date::year{2023} / 7 / 31, date::year{2023} / 8 / 1, "10163"}}},
       {"MSFT",
        {
            {date::year{2023} / 7 / 1, date::year{2023} / 7 / 3, "6854"},
            {date::year{2023} / 7 / 3, date::year{2023} / 7 / 5, "6849"},
            {date::year{2023} / 7 / 5, date::year{2023} / 7 / 6, "6846"},
            {date::year{2023} / 7 / 6, date::year{2023} / 7 / 7, "6843"},
            {date::year{2023} / 7 / 7, date::year{2023} / 7 / 10, "6840"},
            {date::year{2023} / 7 / 10, date::year{2023} / 7 / 11, "6833"},
            {date::year{2023} / 7 / 11, date::year{2023} / 7 / 12, "6830"},
            {date::year{2023} / 7 / 12, date::year{2023} / 7 / 13, "6826"},
            {date::year{2023} / 7 / 13, date::year{2023} / 7 / 17, "6827"},
            {date::year{2023} / 7 / 17, date::year{2023} / 7 / 18, "6824"},
            {date::year{2023} / 7 / 18, date::year{2023} / 7 / 19, "6823"},
            {date::year{2023} / 7 / 19, date::year{2023} / 7 / 20, "6822"},
            {date::year{2023} / 7 / 20, date::year{2023} / 7 / 21, "6818"},
            {date::year{2023} / 7 / 21, date::year{2023} / 7 / 24, "6815"},
            {date::year{2023} / 7 / 24, date::year{2023} / 7 / 25, "6814"},
            {date::year{2023} / 7 / 25, date::year{2023} / 7 / 26, "6812"},
            {date::year{2023} / 7 / 26, date::year{2023} / 7 / 27, "6810"},
            {date::year{2023} / 7 / 27, date::year{2023} / 7 / 28, "6808"},
            {date::year{2023} / 7 / 28, date::year{2023} / 7 / 31, "6805"},
            {date::year{2023} / 7 / 31, date::year{2023} / 8 / 1, "6803"},
        }},
       {"NVDA",
        {{date::year{2023} / 7 / 1, date::year{2023} / 7 / 3, "7348"},
         {date::year{2023} / 7 / 3, date::year{2023} / 7 / 5, "7343"},
         {date::year{2023} / 7 / 5, date::year{2023} / 7 / 6, "7340"},
         {date::year{2023} / 7 / 6, date::year{2023} / 7 / 7, "7337"},
         {date::year{2023} / 7 / 7, date::year{2023} / 7 / 10, "7335"},
         {date::year{2023} / 7 / 10, date::year{2023} / 7 / 11, "7328"},
         {date::year{2023} / 7 / 11, date::year{2023} / 7 / 12, "7325"},
         {date::year{2023} / 7 / 12, date::year{2023} / 7 / 13, "7321"},
         {date::year{2023} / 7 / 13, date::year{2023} / 7 / 17, "7322"},
         {date::year{2023} / 7 / 17, date::year{2023} / 7 / 18, "7320"},
         {date::year{2023} / 7 / 18, date::year{2023} / 7 / 19, "7319"},
         {date::year{2023} / 7 / 19, date::year{2023} / 7 / 20, "7318"},
         {date::year{2023} / 7 / 20, date::year{2023} / 7 / 21, "7314"},
         {date::year{2023} / 7 / 21, date::year{2023} / 7 / 24, "7311"},
         {date::year{2023} / 7 / 24, date::year{2023} / 7 / 25, "7310"},
         {date::year{2023} / 7 / 25, date::year{2023} / 7 / 26, "7308"},
         {date::year{2023} / 7 / 26, date::year{2023} / 7 / 27, "7303"},
         {date::year{2023} / 7 / 27, date::year{2023} / 7 / 28, "7301"},
         {date::year{2023} / 7 / 28, date::year{2023} / 7 / 31, "7298"},
         {date::year{2023} / 7 / 31, date::year{2023} / 8 / 1, "7295"}}},
       {"PLTR",
        {{date::year{2023} / 7 / 1, date::year{2023} / 7 / 3, "8043"},
         {date::year{2023} / 7 / 3, date::year{2023} / 7 / 5, "8038"},
         {date::year{2023} / 7 / 5, date::year{2023} / 7 / 6, "8035"},
         {date::year{2023} / 7 / 6, date::year{2023} / 7 / 7, "8032"},
         {date::year{2023} / 7 / 7, date::year{2023} / 7 / 10, "8029"},
         {date::year{2023} / 7 / 10, date::year{2023} / 7 / 11, "8022"},
         {date::year{2023} / 7 / 11, date::year{2023} / 7 / 12, "8019"},
         {date::year{2023} / 7 / 12, date::year{2023} / 7 / 13, "8015"},
         {date::year{2023} / 7 / 13, date::year{2023} / 7 / 17, "8016"},
         {date::year{2023} / 7 / 17, date::year{2023} / 7 / 19, "8014"},
         {date::year{2023} / 7 / 19, date::year{2023} / 7 / 20, "8013"},
         {date::year{2023} / 7 / 20, date::year{2023} / 7 / 21, "8009"},
         {date::year{2023} / 7 / 21, date::year{2023} / 7 / 24, "8006"},
         {date::year{2023} / 7 / 24, date::year{2023} / 7 / 25, "8005"},
         {date::year{2023} / 7 / 25, date::year{2023} / 7 / 26, "8003"},
         {date::year{2023} / 7 / 26, date::year{2023} / 7 / 27, "7999"},
         {date::year{2023} / 7 / 27, date::year{2023} / 7 / 28, "7997"},
         {date::year{2023} / 7 / 28, date::year{2023} / 7 / 31, "7994"},
         // Test old format
         {date::year{2023} / 7 / 31, date::year{2023} / 8 / 1, ""}}}}};
  return metadata;
}

Metadata GenInverseMetadata() {
  auto metadata = GenMetadata();
  metadata.stype_in = SType::InstrumentId;
  metadata.stype_out = SType::RawSymbol;
  std::vector<SymbolMapping> new_mappings;
  for (const auto& mapping : metadata.mappings) {
    for (const auto& interval : mapping.intervals) {
      if (interval.symbol.empty()) {
        continue;
      }
      new_mappings.push_back(
          SymbolMapping{interval.symbol,
                        {MappingInterval{interval.start_date, interval.end_date,
                                         mapping.raw_symbol}}});
    }
  }
  metadata.mappings = new_mappings;
  return metadata;
}

template <typename SM>
SM GenMapping(std::uint32_t instrument_id, const char* stype_out_symbol) {
  SM res = {sizeof(SM) / RecordHeader::kLengthMultiplier,
            RType::SymbolMapping,
            1,
            instrument_id,
            {}};
  std::strncpy(res.stype_out_symbol.data(), stype_out_symbol,
               res.stype_out_symbol.size());
  return res;
}

UnixNanos Midnight(date::year_month_day date) {
  return UnixNanos{date::sys_days{date}};
}

constexpr UnixNanos kUndefTs{UnixNanos::duration{kUndefTimestamp}};

TEST(TsSymbolMapTests, TestBasic) {
  auto metadata = GenMetadata();
  TsSymbolMap target{metadata};
  EXPECT_EQ(target.At(date::year{2023} / 7 / 2, 32), "AAPL");
  EXPECT_EQ(target.At(date::year{2023} / 7 / 30, 32), "AAPL");
  EXPECT_EQ(target.At(date::year{2023} / 7 / 31, 32), "AAPL");
  EXPECT_EQ(target.Get(date::year{2023} / 8 / 1, 32), std::nullopt);
  EXPECT_EQ(target.At(date::year{2023} / 7 / 8, 8029), "PLTR");
  EXPECT_EQ(target.Get(date::year{2023} / 7 / 10, 8029), std::nullopt);
  EXPECT_EQ(target.At(date::year{2023} / 7 / 10, 8022), "PLTR");
  EXPECT_EQ(target.At(date::year{2023} / 7 / 20, 10184), "TSLA");
  EXPECT_EQ(target.At(date::year{2023} / 7 / 21, 10181), "TSLA");
  EXPECT_EQ(target.At(date::year{2023} / 7 / 24, 10174), "TSLA");
  EXPECT_EQ(target.At(date::year{2023} / 7 / 25, 10172), "TSLA");
  MboMsg record{
      RecordHeader{{},
                   RType::Mbo,
                   0,
                   10172,
                   UnixNanos{date::sys_days{date::year{2023} / 7 / 24}} +
                       std::chrono::hours{23}},
      {},
      {},
      {},
      {},
      {},
      {},
      {},
      UnixNanos{date::sys_days{date::year{2023} / 7 / 25}} + std::chrono::minutes{155},
      {},
      {}};
  EXPECT_EQ(target.At(record), "TSLA");
  EXPECT_EQ(target.Get(record), "TSLA");
  EXPECT_EQ(target.At(date::year{2023} / 7 / 25, 10172), "TSLA");

  auto inverse_metadata = GenInverseMetadata();
  TsSymbolMap inverse_target{inverse_metadata};
  EXPECT_EQ(inverse_target, target);
}

TEST(TsSymbolMapTests, TestSTypeError) {
  auto metadata = GenMetadata();
  metadata.stype_out = SType::RawSymbol;
  ASSERT_THROW(TsSymbolMap{metadata}, InvalidArgumentError);
}

TEST(TsSymbolMapTests, TestInsertStartEndDateSame) {
  TsSymbolMap target;
  ASSERT_TRUE(target.Map().empty());
  target.Insert(1, date::year{2023} / 12 / 3, date::year{2023} / 12 / 3, "test");
  ASSERT_TRUE(target.Map().empty());
}

TEST(TsSymbolMapTests, TestInsertStartEndTsSame) {
  TsSymbolMap target;
  const auto ts = Midnight(date::year{2023} / 12 / 3);
  target.Insert(1, ts, ts, "test");
  ASSERT_TRUE(target.IsEmpty());
}

TEST(TsSymbolMapTests, TestInsertEndBeforeStart) {
  TsSymbolMap target;
  const auto ts = Midnight(date::year{2023} / 12 / 3);
  ASSERT_THROW(target.Insert(1, ts, ts - std::chrono::nanoseconds{1}, "test"),
               InvalidArgumentError);
}

struct GetCase {
  const char* name;
  UnixNanos ts;
  std::uint64_t instrument_id;
  std::optional<std::string> expected;
};

class TsSymbolMapGetTests : public testing::TestWithParam<GetCase> {
 public:
  static constexpr std::uint64_t kInstrumentId = 5'482;
  static inline const UnixNanos kStart1 = Midnight(date::year{2026} / 9 / 1);
  static inline const UnixNanos kEnd1 = Midnight(date::year{2026} / 9 / 2);
  static inline const UnixNanos kStart2 = Midnight(date::year{2026} / 9 / 4);
  static inline const UnixNanos kEnd2 = Midnight(date::year{2026} / 9 / 5);
};

INSTANTIATE_TEST_SUITE_P(
    Cases, TsSymbolMapGetTests,
    testing::Values(
        GetCase{"BeforeFirst",
                TsSymbolMapGetTests::kStart1 - std::chrono::nanoseconds{1},
                TsSymbolMapGetTests::kInstrumentId, std::nullopt},
        GetCase{"FirstStart", TsSymbolMapGetTests::kStart1,
                TsSymbolMapGetTests::kInstrumentId, "ESU6"},
        GetCase{"FirstLast", TsSymbolMapGetTests::kEnd1 - std::chrono::nanoseconds{1},
                TsSymbolMapGetTests::kInstrumentId, "ESU6"},
        GetCase{"FirstEnd", TsSymbolMapGetTests::kEnd1,
                TsSymbolMapGetTests::kInstrumentId, std::nullopt},
        GetCase{"Gap", TsSymbolMapGetTests::kEnd1 + std::chrono::hours{36},
                TsSymbolMapGetTests::kInstrumentId, std::nullopt},
        GetCase{"SecondStart", TsSymbolMapGetTests::kStart2,
                TsSymbolMapGetTests::kInstrumentId, "ESZ6"},
        GetCase{"SecondEnd", TsSymbolMapGetTests::kEnd2,
                TsSymbolMapGetTests::kInstrumentId, std::nullopt},
        GetCase{"LowerInstrumentId", TsSymbolMapGetTests::kStart1,
                TsSymbolMapGetTests::kInstrumentId - 1, std::nullopt},
        GetCase{"NextInstrumentId", TsSymbolMapGetTests::kStart2,
                TsSymbolMapGetTests::kInstrumentId + 1, "NQU6"},
        GetCase{"HigherInstrumentId", TsSymbolMapGetTests::kStart2,
                TsSymbolMapGetTests::kInstrumentId + 2, std::nullopt},
        GetCase{"Undef", kUndefTs, TsSymbolMapGetTests::kInstrumentId, std::nullopt}),
    [](const testing::TestParamInfo<GetCase>& info) { return info.param.name; });

TEST_P(TsSymbolMapGetTests, TestGet) {
  TsSymbolMap target;
  target.Insert(kInstrumentId, kStart1, kEnd1, "ESU6");
  target.Insert(kInstrumentId, kStart2, kEnd2, "ESZ6");
  target.Insert(kInstrumentId + 1, kStart1, kUndefTs, "NQU6");
  ASSERT_EQ(target.Get(GetParam().ts, GetParam().instrument_id), GetParam().expected);
  if (GetParam().expected) {
    ASSERT_EQ(target.At(GetParam().ts, GetParam().instrument_id), *GetParam().expected);
  } else {
    ASSERT_THROW(target.At(GetParam().ts, GetParam().instrument_id), std::out_of_range);
  }
}

TEST(TsSymbolMapTests, TestGetHint) {
  constexpr std::uint64_t kInstrumentId = 5'482;
  const auto base = Midnight(date::year{2026} / 9 / 1);
  const std::array<const char*, 3> symbols{"ESU6", "ESZ6", "ESH7"};
  TsSymbolMap target;
  std::vector<std::tuple<UnixNanos, UnixNanos, std::string>> inserted;
  for (int day = 0; day < 10; ++day) {
    if (day % 4 == 3) {
      continue;
    }
    const auto start = base + std::chrono::hours{24 * day};
    const auto end = start + std::chrono::hours{24};
    const std::string symbol = symbols[static_cast<std::size_t>(day) % symbols.size()];
    target.Insert(kInstrumentId, start, end, symbol);
    inserted.emplace_back(start, end, symbol);
  }
  const auto expected = [&inserted](UnixNanos ts) -> std::optional<std::string> {
    for (const auto& [start, end, symbol] : inserted) {
      if (start <= ts && ts < end) {
        return symbol;
      }
    }
    return std::nullopt;
  };
  std::vector<UnixNanos> sequential;
  const auto first = base - std::chrono::hours{2};
  for (int hour = 0; hour < 24 * 11 + 2; ++hour) {
    sequential.push_back(first + std::chrono::hours{hour});
  }
  for (const auto ts : sequential) {
    ASSERT_EQ(target.Get(ts, kInstrumentId), expected(ts))
        << ts.time_since_epoch().count();
  }
  for (auto it = sequential.rbegin(); it != sequential.rend(); ++it) {
    ASSERT_EQ(target.Get(*it, kInstrumentId), expected(*it))
        << it->time_since_epoch().count();
  }
  for (std::size_t i = 0; i < sequential.size(); ++i) {
    const auto ts = sequential[(i * 97) % sequential.size()];
    ASSERT_EQ(target.Get(ts, kInstrumentId), expected(ts))
        << ts.time_since_epoch().count();
  }
}

TEST(TsSymbolMapTests, TestRetainFrom) {
  const auto d1 = Midnight(date::year{2026} / 9 / 1);
  const auto d2 = Midnight(date::year{2026} / 9 / 2);
  const auto d3 = Midnight(date::year{2026} / 9 / 3);
  const auto d4 = Midnight(date::year{2026} / 9 / 4);
  TsSymbolMap target;
  target.Insert(1, d1, d2, "ESU6");
  target.Insert(1, d2, d4, "ESZ6");
  target.Insert(2, d1, d2, "NQU6");
  target.Insert(3, d1, kUndefTs, "CLV6");
  ASSERT_EQ(target.Get(d1, 1), "ESU6");

  target.RetainFrom(d2);
  ASSERT_EQ(target.Size(), 2);
  ASSERT_EQ(target.Get(d1, 1), std::nullopt);
  ASSERT_EQ(target.Get(d3, 1), "ESZ6");
  ASSERT_EQ(target.Map().count(2), 0);
  ASSERT_EQ(target.Get(d3, 3), "CLV6");
}

TEST(TsSymbolMapTests, TestInsertMatchesPerHour) {
  const auto base = Midnight(date::year{2026} / 9 / 1);
  const auto hour_ts = [base](std::uint64_t hour) {
    return base + std::chrono::hours{static_cast<std::int64_t>(hour)};
  };
  const std::array<const char*, 3> symbols{"ESU6", "ESZ6", "ESH7"};
  std::uint64_t state = 0x9e37'79b9'7f4a'7c15;
  const auto next = [&state](std::uint64_t n) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state % n;
  };
  TsSymbolMap target;
  std::map<std::pair<std::uint64_t, std::uint64_t>, std::string> per_hour;
  for (int i = 0; i < 500; ++i) {
    const auto iid = next(3);
    const auto start_hour = next(400);
    const auto end_hour = start_hour + 1 + next(120);
    const std::string symbol = symbols[next(3)];
    target.Insert(iid, hour_ts(start_hour), hour_ts(end_hour), symbol);
    for (auto hour = start_hour; hour < end_hour; ++hour) {
      per_hour[{hour, iid}] = symbol;
    }

    TsSymbolMap hour_by_hour;
    for (std::uint64_t iid = 0; iid < 3; ++iid) {
      for (std::uint64_t hour = 0; hour < 540; ++hour) {
        const auto it = per_hour.find({hour, iid});
        const auto expected = it == per_hour.end()
                                  ? std::nullopt
                                  : std::optional<std::string>{it->second};
        const auto ts = hour_ts(hour);
        ASSERT_EQ(target.Get(ts, iid), expected);
        ASSERT_EQ(target.Get(hour_ts(hour + 1) - std::chrono::nanoseconds{1}, iid),
                  expected);
        if (expected) {
          hour_by_hour.Insert(iid, ts, hour_ts(hour + 1), *expected);
        }
      }
    }
    ASSERT_EQ(target, hour_by_hour);
  }
}

TEST(TsSymbolMapTests, TestInsertUnbounded) {
  constexpr std::uint64_t kInstrumentId = 42'140'870;
  const auto remap_ts = Midnight(date::year{2026} / 9 / 16) + std::chrono::hours{13} +
                        std::chrono::minutes{30};
  TsSymbolMap target;
  target.Insert(kInstrumentId, UnixNanos{}, kUndefTs, "ESU6");
  target.Insert(kInstrumentId, remap_ts, kUndefTs, "ESZ6");
  ASSERT_EQ(target.Size(), 2);
  ASSERT_EQ(target.Get(UnixNanos{}, kInstrumentId), "ESU6");
  ASSERT_EQ(target.Get(remap_ts - std::chrono::nanoseconds{1}, kInstrumentId), "ESU6");
  ASSERT_EQ(target.Get(remap_ts, kInstrumentId), "ESZ6");
  ASSERT_EQ(target.Get(kUndefTs - std::chrono::nanoseconds{1}, kInstrumentId), "ESZ6");
  ASSERT_EQ(target.Get(kUndefTs, kInstrumentId), std::nullopt);
}

TEST(TsSymbolMapTests, TestOverlappingContinuousMappings) {
  auto metadata = GenMetadata();
  metadata.dataset = ToString(Dataset::GlbxMdp3);
  metadata.schema = Schema::Ohlcv1D;
  metadata.stype_in = SType::Continuous;
  metadata.start = Midnight(date::year{2026} / 9 / 1);
  metadata.end = Midnight(date::year{2026} / 9 / 26);
  metadata.mappings = {
      {"ES.c.0",
       {{date::year{2026} / 9 / 1, date::year{2026} / 9 / 20, "42140870"},
        {date::year{2026} / 9 / 20, date::year{2026} / 9 / 26, "10252"}}},
      {"ES.v.0",
       {{date::year{2026} / 9 / 1, date::year{2026} / 9 / 16, "42140870"},
        {date::year{2026} / 9 / 16, date::year{2026} / 9 / 26, "10252"}}}};
  const TsSymbolMap target{metadata};
  ASSERT_EQ(target.Size(), 3);
  ASSERT_EQ(target.At(date::year{2026} / 9 / 10, 42140870), "ES.v.0");
  ASSERT_EQ(target.At(date::year{2026} / 9 / 17, 42140870), "ES.c.0");
  ASSERT_EQ(target.Get(date::year{2026} / 9 / 20, 42140870), std::nullopt);
  ASSERT_EQ(target.Get(date::year{2026} / 9 / 15, 10252), std::nullopt);
  ASSERT_EQ(target.At(date::year{2026} / 9 / 17, 10252), "ES.v.0");
  ASSERT_EQ(target.At(date::year{2026} / 9 / 22, 10252), "ES.v.0");
  ASSERT_THROW(target.At(date::year{2026} / 9 / 15, 10252), std::out_of_range);
}

TEST(TsSymbolMapTests, TestInstrumentIdAboveU32Max) {
  constexpr std::uint64_t kLow = 5'482;
  constexpr std::uint64_t kHigh = kLow + (std::uint64_t{1} << 32);
  const auto date = date::year{2023} / 7 / 3;
  const auto ts = Midnight(date);
  const auto next_ts = Midnight(date::year{2023} / 7 / 4);
  auto metadata = GenMetadata();
  metadata.mappings.clear();
  metadata.intervals = {{ts, next_ts, kLow, "ESU3", std::to_string(kLow)},
                        {ts, next_ts, kHigh, "NQU3", std::to_string(kHigh)}};
  const TsSymbolMap target{metadata};
  ASSERT_EQ(target.Size(), 2);
  ASSERT_EQ(target.Get(ts, kLow), "ESU3");
  ASSERT_EQ(target.Get(ts, kHigh), "NQU3");
  ASSERT_EQ(target.At(date, kHigh), "NQU3");
  const PitSymbolMap pit_map{metadata, date};
  ASSERT_EQ(pit_map.Get(kLow), "ESU3");
  ASSERT_EQ(pit_map.Get(kHigh), "NQU3");
}

Metadata UpgradeToV4(const Metadata& metadata) {
  auto buffer = std::make_unique<detail::Buffer>();
  DbnEncoder encoder{metadata, buffer.get()};
  v4::DbnDecoder decoder{ILogReceiver::Default(), std::move(buffer),
                         VersionUpgradePolicy::UpgradeToV4};
  return decoder.DecodeMetadata();
}

class SymbolMapUpgradeTests : public testing::TestWithParam<bool> {
 protected:
  static Metadata GenParamMetadata() {
    return GetParam() ? GenInverseMetadata() : GenMetadata();
  }
};

INSTANTIATE_TEST_SUITE_P(Inverse, SymbolMapUpgradeTests, testing::Bool());

TEST_P(SymbolMapUpgradeTests, TestV4SymbolMapsMatchV3) {
  const auto metadata = GenParamMetadata();
  const auto upgraded = UpgradeToV4(metadata);
  ASSERT_TRUE(upgraded.mappings.empty());
  ASSERT_FALSE(upgraded.intervals.empty());
  ASSERT_EQ(TsSymbolMap{upgraded}, TsSymbolMap{metadata});
  for (const auto date : {date::year{2023} / 7 / 3, date::year{2023} / 7 / 31}) {
    ASSERT_EQ(PitSymbolMap(upgraded, date).Map(), PitSymbolMap(metadata, date).Map());
  }
}

TEST(PitSymbolMapTests, TestFromMetadata) {
  auto metadata = GenMetadata();
  auto target = metadata.CreateSymbolMapForDate(date::year{2023} / 7 / 31);
  EXPECT_EQ(target.Size(), 4);
  EXPECT_EQ(target[32], "AAPL");
  EXPECT_EQ(target[7295], "NVDA");
  // NVDA from previous day
  EXPECT_EQ(target.Get(7298), std::nullopt);
  EXPECT_EQ(target[10163], "TSLA");
  EXPECT_EQ(target[6803], "MSFT");
  auto inverse_target = GenMetadata().CreateSymbolMapForDate(date::year{2023} / 7 / 31);
  EXPECT_EQ(inverse_target.Map(), target.Map());
}

TEST(PitSymbolMapTests, TestFromMetadataOutOfRange) {
  auto metadata = GenMetadata();
  ASSERT_EQ(metadata.start, UnixNanos{std::chrono::seconds{1688169600}});
  ASSERT_EQ(metadata.end, UnixNanos{std::chrono::seconds{1690848000}});
  ASSERT_THROW(PitSymbolMap(metadata, date::year{2023} / 8 / 1), InvalidArgumentError);
  ASSERT_THROW(PitSymbolMap(metadata, date::year{2023} / 6 / 30), InvalidArgumentError);
  metadata.end =
      UnixNanos{date::sys_days{date::year{2023} / 7 / 1}} + std::chrono::hours{8};
  ASSERT_NE(metadata.end, UnixNanos{date::sys_days{date::year{2023} / 7 / 1}});
  ASSERT_NO_THROW(PitSymbolMap(metadata, date::year{2023} / 7 / 1));
  ASSERT_THROW(PitSymbolMap(metadata, date::year{2023} / 7 / 2), InvalidArgumentError);
  metadata.end = UnixNanos{date::sys_days{date::year{2023} / 7 / 2}};
  ASSERT_THROW(PitSymbolMap(metadata, date::year{2023} / 7 / 2), InvalidArgumentError);
  metadata.end += std::chrono::nanoseconds{1};
  ASSERT_NO_THROW(PitSymbolMap(metadata, date::year{2023} / 7 / 2));
}

TEST(PitSymbolMapTests, TestOnSymbolMapping) {
  PitSymbolMap target;
  target.OnSymbolMapping(GenMapping<SymbolMappingMsgV1>(1, "AAPL"));
  target.OnSymbolMapping(GenMapping<SymbolMappingMsgV2>(2, "TSLA"));
  target.OnSymbolMapping(GenMapping<SymbolMappingMsgV1>(3, "MSFT"));
  std::unordered_map<std::uint64_t, std::string> exp{
      {1, "AAPL"}, {2, "TSLA"}, {3, "MSFT"}};
  ASSERT_EQ(target.Map(), exp);
  target.OnSymbolMapping(GenMapping<SymbolMappingMsgV1>(10, "AAPL"));
  target.OnSymbolMapping(GenMapping<SymbolMappingMsgV2>(1, "MSFT"));
  ASSERT_EQ(target[1], "MSFT");
}

TEST(PitSymbolMapTests, TestOnRecord) {
  PitSymbolMap target;
  auto sm1 = GenMapping<SymbolMappingMsgV1>(1, "AAPL");
  target.OnRecord(Record{&sm1.hd});
  auto sm2 = GenMapping<SymbolMappingMsgV2>(2, "TSLA");
  target.OnRecord(Record{&sm2.hd});
  sm1 = GenMapping<SymbolMappingMsgV1>(3, "MSFT");
  target.OnRecord(Record{&sm1.hd});
  std::unordered_map<std::uint64_t, std::string> exp{
      {1, "AAPL"}, {2, "TSLA"}, {3, "MSFT"}};
  ASSERT_EQ(target.Map(), exp);
  sm1 = GenMapping<SymbolMappingMsgV1>(10, "AAPL");
  target.OnRecord(Record{&sm1.hd});
  sm2 = GenMapping<SymbolMappingMsgV2>(1, "MSFT");
  target.OnRecord(Record{&sm2.hd});
  ASSERT_EQ(target[1], "MSFT");
}

class PitSymbolMapV4Tests : public testing::Test {
 protected:
  void SetUp() override {
    auto metadata = GenMetadata();
    metadata.schema = std::nullopt;
    metadata.mappings.clear();
    auto buffer = std::make_unique<detail::Buffer>();
    DbnEncoder encoder{metadata, buffer.get()};
    for (const auto& [iid, symbol] : std::vector<std::pair<std::uint32_t, const char*>>{
             {1, "AAPL"}, {2, "TSLA"}, {3, "MSFT"}, {1, "MSFT"}}) {
      encoder.EncodeRecord(GenMapping<SymbolMappingMsg>(iid, symbol));
    }
    decoder_ = std::make_unique<v4::DbnDecoder>(
        ILogReceiver::Default(), std::move(buffer), VersionUpgradePolicy::UpgradeToV4);
    metadata_ = decoder_->DecodeMetadata();
  }

  v4::Record WithInstrumentId(const v4::Record& rec, std::uint64_t instrument_id) {
    copy_.resize(rec.Size() / sizeof(std::uint64_t));
    std::memcpy(copy_.data(), &rec.Header(), rec.Size());
    auto* header = reinterpret_cast<v4::RecordHeader*>(copy_.data());
    header->instrument_id = instrument_id;
    return v4::Record::UncheckedFromHeader(header, &metadata_.layout->Index());
  }

  std::unique_ptr<v4::DbnDecoder> decoder_;
  Metadata metadata_;
  std::vector<std::uint64_t> copy_;
};

TEST_F(PitSymbolMapV4Tests, TestOnRecord) {
  PitSymbolMap target;
  const v4::Record* last{};
  while (const auto* rec = decoder_->DecodeRecord()) {
    ASSERT_TRUE(rec->Holds<v4::SymbolMappingMsg>());
    target.OnRecord(*rec);
    last = rec;
  }
  ASSERT_NE(last, nullptr);
  const std::unordered_map<std::uint64_t, std::string> exp{
      {1, "MSFT"}, {2, "TSLA"}, {3, "MSFT"}};
  ASSERT_EQ(target.Map(), exp);
  ASSERT_EQ(target.At(*last), "MSFT");
  ASSERT_EQ(target.Get(*last), "MSFT");
}

TEST_F(PitSymbolMapV4Tests, TestOnSymbolMapping) {
  PitSymbolMap target;
  const auto* rec = decoder_->DecodeRecord();
  ASSERT_NE(rec, nullptr);
  target.OnSymbolMapping(*rec);
  ASSERT_EQ(target[1], "AAPL");

  v4::MboMsg mbo{};
  mbo.hd = {sizeof(v4::MboMsg) - sizeof(v4::RecordHeader), RType::Mbo, 1, {}, 1, {}};
  const auto mbo_rec = v4::Record::UncheckedFromHeader(&mbo.hd, nullptr);
  ASSERT_THROW(target.OnSymbolMapping(mbo_rec), InvalidArgumentError);
  target.OnRecord(mbo_rec);
  ASSERT_EQ(target.Size(), 1);
}

TEST_F(PitSymbolMapV4Tests, TestInstrumentIdAboveU32Max) {
  const auto* rec = decoder_->DecodeRecord();
  ASSERT_NE(rec, nullptr);
  constexpr auto kWideId = std::uint64_t{1} << 32;
  const auto wide = WithInstrumentId(*rec, kWideId);
  PitSymbolMap pit_map;
  ASSERT_EQ(pit_map.Get(wide), std::nullopt);
  pit_map.OnRecord(wide);
  ASSERT_EQ(pit_map.Size(), 1);
  ASSERT_EQ(pit_map.Get(wide), pit_map.At(wide));
  ASSERT_EQ(pit_map.Get(*rec), std::nullopt);
  TsSymbolMap ts_map;
  ASSERT_EQ(ts_map.Get(wide), std::nullopt);
  ts_map.Insert(kWideId, UnixNanos{}, kUndefTs, "ESU3");
  ts_map.Insert(kWideId - 1, UnixNanos{}, kUndefTs, "NQU3");
  ASSERT_EQ(ts_map.Get(wide), "ESU3");
  ASSERT_EQ(ts_map.At(wide), "ESU3");
}

class DbnStoreSymbolMapTests : public testing::Test {
 protected:
  static constexpr auto kPath = TEST_DATA_DIR "/test_data.mbo.v3.dbn.zst";

  void Check(const Record& rec, const TsSymbolMap& symbol_map) {
    const auto& mbo = rec.Get<MboMsg>();
    ASSERT_EQ(symbol_map.Get(mbo), expected_.At(mbo));
    ++checked_;
  }

  const TsSymbolMap expected_ = DbnStore{kPath}.GetMetadata().CreateSymbolMap();
  std::size_t checked_{};
};

TEST_F(DbnStoreSymbolMapTests, TestUseSymbolMapReplay) {
  DbnStore store{kPath};
  const auto& symbol_map = store.UseSymbolMap();
  store.Replay([this, &symbol_map](const Record& rec) {
    Check(rec, symbol_map);
    return KeepGoing::Continue;
  });
  ASSERT_EQ(checked_, 2);
}

TEST_F(DbnStoreSymbolMapTests, TestUseSymbolMapNextRecord) {
  DbnStore store{kPath};
  const auto& symbol_map = store.UseSymbolMap();
  while (const auto* rec = store.NextRecord()) {
    Check(*rec, symbol_map);
  }
  ASSERT_EQ(checked_, 2);
}

class RecordGroupStreamTests : public testing::Test {
 protected:
  static constexpr std::uint64_t kEsz3Id = 5'482;
  static constexpr std::uint64_t kNqz3Id = 42'140'870;
  static constexpr std::chrono::hours kDay{24};
  static inline const UnixNanos kDay1 = Midnight(date::year{2023} / 12 / 1);
  static inline const UnixNanos kDay2 = kDay1 + kDay;

  struct Expected {
    std::uint64_t instrument_id;
    UnixNanos ts;
    std::optional<std::string> symbol;
  };

  void SetUp() override {
    metadata_ = v4::DbnStore{TEST_DATA_DIR "/test_data.mbo.v4.dbn.zst"}.GetMetadata();
    metadata_.stype_in = SType::RawSymbol;
    metadata_.stype_out = SType::InstrumentId;
    metadata_.start = kDay1;
    metadata_.end = kDay2 + kDay;
    metadata_.intervals = {Interval(kDay1, kDay2, kEsz3Id, "ESZ3")};
    v4::DbnEncoder encoder{metadata_, &encoded_};
    encoder.EncodeRecordGroup(kDay1, {});
    encoder.EncodeRecord(Mbo(expected_[0]));
    encoder.EncodeRecordGroup(kDay2, {Interval(kDay2, kDay2 + kDay, kEsz3Id, "ESH4"),
                                      Interval(kDay2, kDay2 + kDay, kNqz3Id, "NQZ3")});
    for (std::size_t i = 1; i < expected_.size(); ++i) {
      encoder.EncodeRecord(Mbo(expected_[i]));
    }
  }

  static SymbolInterval Interval(UnixNanos start_ts, UnixNanos end_ts,
                                 std::uint64_t instrument_id, const char* symbol) {
    return {start_ts, end_ts, instrument_id, symbol, std::to_string(instrument_id)};
  }

  static v4::MboMsg Mbo(const Expected& expected) {
    v4::MboMsg mbo{};
    mbo.hd = {sizeof(v4::MboMsg) - sizeof(v4::RecordHeader),
              RType::Mbo,
              1,
              {},
              expected.instrument_id,
              expected.ts};
    mbo.ts_recv = expected.ts;
    return mbo;
  }

  std::unique_ptr<IReadable> Input() const {
    auto input = std::make_unique<detail::Buffer>();
    input->WriteAll(encoded_.ReadBegin(), encoded_.ReadCapacity());
    return input;
  }

  void Check(const v4::Record& rec, const TsSymbolMap& symbol_map) {
    ASSERT_LT(checked_, expected_.size());
    const auto& expected = expected_[checked_++];
    ASSERT_EQ(rec.Get<v4::MboMsg>().hd.instrument_id, expected.instrument_id);
    ASSERT_EQ(symbol_map.Get(rec), expected.symbol);
  }

  void ExpectAllChecked(const TsSymbolMap& symbol_map) const {
    ASSERT_EQ(checked_, expected_.size());
    ASSERT_EQ(symbol_map.Size(), 2);
  }

  const std::vector<Expected> expected_{
      {kEsz3Id, kDay1 + std::chrono::nanoseconds{1}, "ESZ3"},
      {kEsz3Id, kDay2 + std::chrono::nanoseconds{1}, "ESH4"},
      {kNqz3Id, kDay2 + std::chrono::nanoseconds{2}, "NQZ3"},
      {7, kDay2 + std::chrono::nanoseconds{3}, std::nullopt}};
  Metadata metadata_;
  detail::Buffer encoded_;
  std::size_t checked_{};
};

TEST_F(RecordGroupStreamTests, TestApplyRecordGroup) {
  v4::DbnDecoder decoder{ILogReceiver::Default(), Input(),
                         VersionUpgradePolicy::ExpectV4};
  decoder.SetSkipFramingRecords(false);
  const auto metadata = decoder.DecodeMetadata();
  TsSymbolMap target{metadata};
  std::size_t group_count{};
  while (const auto* rec = decoder.DecodeRecord()) {
    if (rec->Header().rtype == v4::RecordGroup::kRType) {
      target.ApplyRecordGroup(metadata, v4::RecordGroup::Parse(*rec));
      ++group_count;
    } else {
      Check(*rec, target);
    }
  }
  ASSERT_EQ(group_count, 2);
  ExpectAllChecked(target);
}

TEST_F(RecordGroupStreamTests, TestParseRecordGroup) {
  v4::DbnDecoder decoder{ILogReceiver::Default(), Input(),
                         VersionUpgradePolicy::ExpectV4};
  decoder.SetSkipFramingRecords(false);
  decoder.DecodeMetadata();
  std::vector<v4::RecordGroup> groups;
  while (const auto* rec = decoder.DecodeRecord()) {
    if (rec->Header().rtype == v4::RecordGroup::kRType) {
      groups.emplace_back(v4::RecordGroup::Parse(*rec));
    } else {
      ASSERT_THROW(v4::RecordGroup::Parse(*rec), DbnResponseError);
    }
  }
  ASSERT_EQ(groups.size(), 2);
  ASSERT_EQ(groups[0].start_ts, kDay1);
  ASSERT_TRUE(groups[0].intervals.empty());
  ASSERT_EQ(groups[1].start_ts, kDay2);
  const std::vector<SymbolInterval> exp{Interval(kDay2, kDay2 + kDay, kEsz3Id, "ESH4"),
                                        Interval(kDay2, kDay2 + kDay, kNqz3Id, "NQZ3")};
  ASSERT_EQ(groups[1].intervals, exp);
}

TEST_F(RecordGroupStreamTests, TestStoreUseSymbolMapReplay) {
  v4::DbnStore store{ILogReceiver::Default(), Input(), VersionUpgradePolicy::ExpectV4};
  const auto& symbol_map = store.UseSymbolMap();
  store.Replay([this, &symbol_map](const v4::Record& rec) {
    Check(rec, symbol_map);
    return KeepGoing::Continue;
  });
  ExpectAllChecked(symbol_map);
}

TEST_F(RecordGroupStreamTests, TestStoreUseSymbolMapAfterMetadata) {
  v4::DbnStore store{ILogReceiver::Default(), Input(), VersionUpgradePolicy::ExpectV4};
  store.GetMetadata();
  const auto& symbol_map = store.UseSymbolMap();
  while (const auto* rec = store.NextRecord()) {
    Check(*rec, symbol_map);
  }
  ExpectAllChecked(symbol_map);
}

class SkipFramingRecordsTests : public RecordGroupStreamTests,
                                public testing::WithParamInterface<bool> {};

INSTANTIATE_TEST_SUITE_P(SkipFramingRecords, SkipFramingRecordsTests, testing::Bool());

TEST_P(SkipFramingRecordsTests, TestFramingRecordsInline) {
  v4::detail::DbnFsm fsm{VersionUpgradePolicy::ExpectV4};
  fsm.SetSkipFramingRecords(GetParam());
  fsm.WriteAll(encoded_.ReadBegin(), encoded_.ReadCapacity());
  ASSERT_EQ(fsm.Process(), v4::detail::DbnFsm::Status::Metadata);
  std::vector<std::uint16_t> rtypes;
  while (fsm.Process() == v4::detail::DbnFsm::Status::Record) {
    rtypes.push_back(fsm.LastRecord().Header().rtype);
  }
  constexpr std::uint16_t kMbo = RType::Mbo;
  constexpr auto kGroup = v4::RecordGroup::kRType;
  const auto exp =
      GetParam() ? std::vector<std::uint16_t>{kMbo, kMbo, kMbo, kMbo}
                 : std::vector<std::uint16_t>{kGroup, kMbo, kGroup, kMbo, kMbo, kMbo};
  ASSERT_EQ(rtypes, exp);
  ASSERT_EQ(fsm.UnreadBytes(), 0);
}

TEST_F(RecordGroupStreamTests, TestSetSkipFramingRecordsMidStream) {
  v4::detail::DbnFsm fsm{VersionUpgradePolicy::ExpectV4};
  fsm.WriteAll(encoded_.ReadBegin(), encoded_.ReadCapacity());
  ASSERT_EQ(fsm.Process(), v4::detail::DbnFsm::Status::Metadata);
  fsm.SetSkipFramingRecords(false);
  ASSERT_EQ(fsm.Process(), v4::detail::DbnFsm::Status::Record);
  ASSERT_EQ(fsm.LastRecord().Header().rtype, v4::RecordGroup::kRType);
}
}  // namespace databento::tests
