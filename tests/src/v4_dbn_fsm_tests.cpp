#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "databento/constants.hpp"  // kMaxRecordLen
#include "databento/dbn.hpp"
#include "databento/detail/buffer.hpp"
#include "databento/enums.hpp"
#include "databento/v4.hpp"
#include "databento/v4/dbn_encoder.hpp"
#include "databento/v4/dbn_store.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"

namespace databento::v4::detail::tests {
class V4DbnFsmTests : public testing::TestWithParam<bool> {
 protected:
  static constexpr std::uint64_t kRecordCount = 14;

  void SetUp() override {
    DbnStore store{TEST_DATA_DIR "/test_data.mbo.v4.dbn.zst"};
    DbnEncoder encoder{store.GetMetadata(), &encoded_};
    record_ends_.push_back(encoded_.ReadCapacity());
    for (std::uint64_t i = 0; i < kRecordCount; ++i) {
      MboMsg mbo{};
      mbo.hd = {sizeof(MboMsg) - sizeof(RecordHeader), RType::Mbo, 1, {}, i, {}};
      encoder.EncodeRecord(mbo);
      record_ends_.push_back(encoded_.ReadCapacity());
    }
  }

  const std::byte* Begin() const { return encoded_.ReadBegin(); }
  const std::byte* RecordEnd(std::uint64_t count) const {
    return encoded_.ReadBegin() + record_ends_[count];
  }

  void Refill(const std::byte* begin, const std::byte* end) {
    const auto length = static_cast<std::size_t>(end - begin);
    if (GetParam()) {
      std::size_t space_len{};
      auto* space = target_.Space(&space_len);
      ASSERT_GE(space_len, length);
      std::memcpy(space, begin, length);
      target_.Fill(length);
    } else {
      target_.WriteAll(begin, length);
    }
  }

  void TakeRecord() {
    ASSERT_EQ(target_.Process(), DbnFsm::Status::Record);
    instrument_ids_.push_back(target_.LastRecord().Header().instrument_id);
  }

  void Drain() {
    while (target_.Process() == DbnFsm::Status::Record) {
      instrument_ids_.push_back(target_.LastRecord().Header().instrument_id);
    }
  }

  void StartMidBatch() {
    target_.WriteAll(Begin(), static_cast<std::size_t>(RecordEnd(4) - Begin()));
    ASSERT_EQ(target_.Process(), DbnFsm::Status::Metadata);
    Drain();
    target_.WriteAll(RecordEnd(4),
                     static_cast<std::size_t>(RecordEnd(8) - RecordEnd(4)));
    TakeRecord();
  }

  void ExpectAllRecords() {
    std::vector<std::uint64_t> expected(kRecordCount);
    for (std::uint64_t i = 0; i < kRecordCount; ++i) {
      expected[i] = i;
    }
    ASSERT_EQ(instrument_ids_, expected);
    ASSERT_EQ(target_.UnreadBytes(), 0);
  }

 private:
  databento::detail::Buffer encoded_;
  std::vector<std::size_t> record_ends_;
  DbnFsm target_{VersionUpgradePolicy::ExpectV4, kMaxRecordLen};
  std::vector<std::uint64_t> instrument_ids_;
};

INSTANTIATE_TEST_SUITE_P(Refill, V4DbnFsmTests, testing::Values(false, true),
                         [](const testing::TestParamInfo<bool>& info) {
                           return info.param ? "SpaceFill" : "WriteAll";
                         });

TEST_P(V4DbnFsmTests, TestRefillMidBatchKeepsRecords) {
  StartMidBatch();
  Refill(RecordEnd(8), RecordEnd(kRecordCount));
  Drain();
  ExpectAllRecords();
}

TEST_P(V4DbnFsmTests, TestSecondRefillMidBatchKeepsRecords) {
  StartMidBatch();
  Refill(RecordEnd(8), RecordEnd(11));
  TakeRecord();
  Refill(RecordEnd(11), RecordEnd(kRecordCount));
  Drain();
  ExpectAllRecords();
}
}  // namespace databento::v4::detail::tests
