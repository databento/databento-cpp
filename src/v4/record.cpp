#include "databento/v4/record.hpp"

#include <cstring>  // memcpy
#include <utility>  // move

#include "databento/v4.hpp"

namespace databento::v4 {
namespace {
template <typename R, typename... Rs>
UnixNanos IndexTsOf(const Record& rec) {
  if (const auto* typed = rec.GetIf<R>()) {
    return typed->IndexTs();
  }
  if constexpr (sizeof...(Rs) > 0) {
    return IndexTsOf<Rs...>(rec);
  } else {
    return rec.Header().ts_event;
  }
}
}  // namespace

UnixNanos Record::IndexTs() const {
  return IndexTsOf<MboMsg, TradeMsg, Mbp1Msg, Mbp10Msg, BboMsg, Cmbp1Msg, CbboMsg,
                   OhlcvMsg, StatusMsg, InstrumentDefMsg, ImbalanceMsg, StatMsg,
                   ErrorMsg, SymbolMappingMsg, SystemMsg>(*this);
}

std::optional<Verdict> Record::Verdict() const {
  if (layout_ == nullptr) {
    return std::nullopt;
  }
  if (const auto* record_layout = layout_->FindRecordLayout(header_->rtype)) {
    return record_layout->verdict;
  }
  return std::nullopt;
}

RecordBuf Record::ToOwned() const { return RecordBuf{*this}; }

RecordBuf::RecordBuf(const Record& rec)
    : buffer_((rec.Size() + sizeof(std::uint64_t) - 1) / sizeof(std::uint64_t)),
      layout_{rec.Layout() == nullptr ? nullptr : rec.Layout()->shared_from_this()} {
  std::memcpy(buffer_.data(), &rec.Header(), rec.Size());
}
}  // namespace databento::v4
