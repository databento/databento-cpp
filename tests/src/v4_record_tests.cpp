#include <gtest/gtest.h>

#include <algorithm>  // fill
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>  // memcpy
#include <optional>
#include <string>
#include <type_traits>
#include <utility>  // declval
#include <vector>

#include "databento/datetime.hpp"
#include "databento/dbn.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"
#include "databento/v4.hpp"
#include "databento/v4/dbn_store.hpp"
#include "databento/v4/fields.hpp"
#include "databento/v4/record.hpp"
#include "databento/v4/stream_layout.hpp"

namespace databento::v4::tests {
namespace {
constexpr std::uint32_t kTradeId = 4'118'203;
const UnixNanos kTsEvent{std::chrono::nanoseconds{1'609'160'400'000'429'831}};
const UnixNanos kTsRecv{std::chrono::nanoseconds{1'609'160'400'000'704'060}};
}  // namespace

class V4RecordTests : public testing::Test {
 protected:
  void SetUp() override {
    DbnStore store{TEST_DATA_DIR "/opra_test_data.cmbp-1.v4.dbn.zst"};
    metadata_ = store.GetMetadata();
    ASSERT_TRUE(metadata_.layout.has_value());
    const auto* record_layout = Layout().FindRecordLayout(RType::Cmbp1);
    ASSERT_NE(record_layout, nullptr);
    record_size_ = record_layout->record_size;
    ASSERT_GT(record_size_, sizeof(Cmbp1Msg));
    buffer_.resize(record_size_ / sizeof(std::uint64_t));

    Cmbp1Msg msg{};
    msg.hd.length = static_cast<std::uint16_t>(record_size_ - sizeof(RecordHeader));
    msg.hd.rtype = RType::Cmbp1;
    msg.hd.publisher_id = 1;
    msg.hd.instrument_id = 5'482;
    msg.hd.ts_event = kTsEvent;
    msg.price = 3'720'500'000'000;
    msg.size = 3;
    msg.action = Action::Trade;
    msg.side = Side::Ask;
    msg.ts_recv = kTsRecv;
    std::memcpy(Bytes(), &msg, sizeof(msg));
    const auto trade_id = Layout().OffsetOf(RType::Cmbp1, fields::kTradeId);
    ASSERT_TRUE(trade_id.has_value());
    std::memcpy(Bytes() + trade_id->Offset(), &kTradeId, sizeof(kTradeId));
    const auto trade_condition =
        Layout().OffsetOf(RType::Cmbp1, fields::kTradeCondition);
    ASSERT_TRUE(trade_condition.has_value());
    Bytes()[trade_condition->Offset()] = std::byte{'I'};
  }

  const LayoutIndex& Layout() const { return metadata_.layout->Index(); }
  std::byte* Bytes() { return reinterpret_cast<std::byte*>(buffer_.data()); }
  RecordHeader& Header() { return *reinterpret_cast<RecordHeader*>(buffer_.data()); }
  Record View() {
    return Record::UncheckedFromHeader(&Header(), &metadata_.layout->Index());
  }

  Metadata metadata_{};
  std::size_t record_size_{};
  std::vector<std::uint64_t> buffer_;
};

TEST_F(V4RecordTests, TestReadsBaseAndExtensionFields) {
  const auto rec = View();
  EXPECT_EQ(rec.Size(), record_size_);
  EXPECT_EQ(rec.Verdict(), Verdict::Compiled);
  EXPECT_EQ(rec.IndexTs(), kTsRecv);
  ASSERT_NE(rec.GetIf<Cmbp1Msg>(), nullptr);
  EXPECT_EQ(rec.Get<Cmbp1Msg>().price, 3'720'500'000'000);

  const auto price = rec.Field(fields::kPrice);
  ASSERT_TRUE(price.has_value());
  EXPECT_EQ(price->raw, 3'720'500'000'000);
  EXPECT_EQ(price->scale, -9);
  EXPECT_EQ(rec.Header().instrument_id, 5'482);
  EXPECT_EQ(rec.Field(fields::kTsRecv), kTsRecv);
  EXPECT_EQ(rec.Field(fields::kAction), Action::Trade);
  EXPECT_EQ(rec.Field(fields::kTradeId), kTradeId);
  EXPECT_EQ(rec.Field(fields::kTradeCondition), 'I');

  const auto offset = Layout().OffsetOf(RType::Cmbp1, fields::kTradeId);
  ASSERT_TRUE(offset.has_value());
  EXPECT_EQ(offset->RType(), RType::Cmbp1);
  EXPECT_TRUE(offset->IsExtension());
  EXPECT_EQ(rec.FieldAt(*offset), kTradeId);
  const auto offsets = Layout().OffsetsOf(fields::kTradeId);
  ASSERT_EQ(offsets.size(), 1);
  EXPECT_EQ(rec.FieldAt(offsets), kTradeId);
}

TEST_F(V4RecordTests, TestAbsentField) {
  const auto rec = View();
  EXPECT_FALSE(rec.Field(fields::kTsOut).has_value());
  EXPECT_FALSE(rec.Field(fields::kOrderId).has_value());
  EXPECT_FALSE(Layout().OffsetOf(RType::Cmbp1, fields::kTsOut).has_value());
  EXPECT_TRUE(Layout().OffsetsOf(fields::kTsOut).empty());
}

TEST_F(V4RecordTests, TestFieldDeclaredWithAnotherType) {
  const auto rec = View();
  EXPECT_FALSE(rec.Field(fields::kInstrumentIdV1).has_value());
  EXPECT_FALSE(rec.Field(Field<std::uint64_t>{fields::kTradeId.id}).has_value());
  EXPECT_FALSE(
      rec.Field(Field<std::array<char, 4>>{fields::kTradeCondition.id}).has_value());
  EXPECT_FALSE(Layout().OffsetOf(RType::Cmbp1, fields::kInstrumentIdV1).has_value());
}

TEST_F(V4RecordTests, TestShortRecord) {
  Header().length = static_cast<std::uint16_t>(
      sizeof(Cmbp1Msg) - sizeof(std::uint64_t) - sizeof(RecordHeader));
  const auto rec = View();
  EXPECT_EQ(rec.GetIf<Cmbp1Msg>(), nullptr);
  EXPECT_THROW(rec.Get<Cmbp1Msg>(), InvalidArgumentError);
  EXPECT_EQ(rec.IndexTs(), kTsEvent);
  EXPECT_FALSE(rec.Field(fields::kTradeId).has_value());
  EXPECT_FALSE(rec.Field(fields::kConsolidatedLevels1).has_value());
  EXPECT_EQ(rec.Field(fields::kTsRecv), kTsRecv);
}

TEST_F(V4RecordTests, TestOffsetOfAnotherRType) {
  const auto trade_id = Layout().OffsetOf(RType::Cmbp1, fields::kTradeId);
  ASSERT_TRUE(trade_id.has_value());
  Header().rtype = RType::Mbp0;
  ASSERT_EQ(Layout().FindRecordLayout(RType::Mbp0), nullptr);
  const auto rec = View();
  EXPECT_EQ(rec.GetIf<Cmbp1Msg>(), nullptr);
  EXPECT_FALSE(rec.Verdict().has_value());
  EXPECT_FALSE(rec.FieldAt(*trade_id).has_value());
  EXPECT_FALSE(rec.FieldAt(Layout().OffsetsOf(fields::kTradeId)).has_value());
  EXPECT_FALSE(rec.Field(fields::kTradeId).has_value());
  EXPECT_FALSE(rec.Field(fields::kPrice).has_value());
}

TEST_F(V4RecordTests, TestToOwnedAfterSourceOverwritten) {
  const auto owned = View().ToOwned();
  std::fill(buffer_.begin(), buffer_.end(), ~std::uint64_t{});
  const auto rec = owned.View();
  EXPECT_EQ(rec.Size(), record_size_);
  EXPECT_EQ(rec.Header().instrument_id, 5'482);
  EXPECT_EQ(rec.Get<Cmbp1Msg>().price, 3'720'500'000'000);
  EXPECT_EQ(rec.Field(fields::kTradeId), kTradeId);
  EXPECT_EQ(rec.Field(fields::kTradeCondition), 'I');
}

TEST(V4RecordBufTests, TestToOwnedOutlivesStreamLayout) {
  std::optional<RecordBuf> owned;
  {
    DbnStore store{TEST_DATA_DIR "/opra_test_data.cmbp-1.v4.dbn.zst"};
    store.NextRecord();
    const auto* trade = store.NextRecord();
    ASSERT_NE(trade, nullptr);
    owned = trade->ToOwned();
  }
  EXPECT_EQ(owned->View().Field(fields::kTradeId), kTradeId);
  EXPECT_EQ(owned->View().Field(fields::kTradeCondition), 'I');
}

template <typename T, typename = void>
struct CanView : std::false_type {};
template <typename T>
struct CanView<T, std::void_t<decltype(std::declval<T>().View())>> : std::true_type {};
static_assert(CanView<const RecordBuf&>::value);
static_assert(!CanView<RecordBuf>::value);

TEST(V4FieldOffsetTests, TestOffsetFromAnotherStreamWithSameLayout) {
  DbnStore source{TEST_DATA_DIR "/opra_test_data.cmbp-1.v4.dbn.zst"};
  const auto offset =
      source.GetMetadata().layout->OffsetOf(RType::Cmbp1, fields::kTradeId);
  ASSERT_TRUE(offset.has_value());
  DbnStore store{TEST_DATA_DIR "/opra_test_data.cmbp-1.v4.dbn.zst"};
  store.NextRecord();
  const auto* trade = store.NextRecord();
  ASSERT_NE(trade, nullptr);
  EXPECT_EQ(trade->FieldAt(*offset), kTradeId);
}

TEST(V4FieldOffsetTests, TestOffsetFromAnotherStreamWithDifferentLayout) {
  DbnStore source{TEST_DATA_DIR "/opra_test_data.cmbp-1.v4.dbn.zst"};
  const auto offset =
      source.GetMetadata().layout->OffsetOf(RType::Cmbp1, fields::kTradeId);
  ASSERT_TRUE(offset.has_value());
  source.NextRecord();
  const auto* trade = source.NextRecord();
  ASSERT_NE(trade, nullptr);
  ASSERT_EQ(trade->FieldAt(*offset), kTradeId);
  std::vector<std::uint64_t> bytes(trade->Size() / sizeof(std::uint64_t));
  std::memcpy(bytes.data(), &trade->Header(), trade->Size());

  DbnStore other{TEST_DATA_DIR "/test_data.cmbp-1.v4.dbn.zst"};
  const auto& other_layout = other.GetMetadata().layout->Index();
  ASSERT_FALSE(other_layout.OffsetOf(RType::Cmbp1, fields::kTradeId).has_value());
  const auto rec = Record::UncheckedFromHeader(
      reinterpret_cast<const RecordHeader*>(bytes.data()), &other_layout);
  EXPECT_FALSE(rec.FieldAt(*offset).has_value());
}
}  // namespace databento::v4::tests
