#include "databento/v4.hpp"

#include <dbn/dbn.h>

#include <cstddef>
#include <sstream>
#include <string>

#include "databento/pretty.hpp"  // Px
#include "detail/stream_op_helper.hpp"

namespace databento::v4 {
std::size_t RecordHeader::Size() const {
  return DbnV4RecordHeader_record_size(
      reinterpret_cast<const DbnV4RecordHeader*>(this));
}

std::string ToString(const RecordHeader& header) { return detail::MakeString(header); }
std::ostream& operator<<(std::ostream& stream, const RecordHeader& header) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer(" ")
      .SetTypeName("RecordHeader")
      .Build()
      .AddField("length", header.length)
      .AddField("rtype", header.rtype)
      .AddField("publisher_id", header.publisher_id)
      .AddField("instrument_id", header.instrument_id)
      .AddField("ts_event", header.ts_event)
      .Finish();
}

std::string ToString(const MboMsg& mbo_msg) { return detail::MakeString(mbo_msg); }
std::ostream& operator<<(std::ostream& stream, const MboMsg& mbo_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("MboMsg")
      .Build()
      .AddField("hd", mbo_msg.hd)
      .AddField("order_id", mbo_msg.order_id)
      .AddField("price", pretty::Px{mbo_msg.price})
      .AddField("size", mbo_msg.size)
      .AddField("flags", mbo_msg.flags)
      .AddField("channel_id", mbo_msg.channel_id)
      .AddField("action", mbo_msg.action)
      .AddField("side", mbo_msg.side)
      .AddField("ts_recv", mbo_msg.ts_recv)
      .AddField("ts_in_delta", mbo_msg.ts_in_delta)
      .AddField("sequence", mbo_msg.sequence)
      .Finish();
}

std::string ToString(const TradeMsg& trade_msg) {
  return detail::MakeString(trade_msg);
}
std::ostream& operator<<(std::ostream& stream, const TradeMsg& trade_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("TradeMsg")
      .Build()
      .AddField("hd", trade_msg.hd)
      .AddField("price", pretty::Px{trade_msg.price})
      .AddField("size", trade_msg.size)
      .AddField("action", trade_msg.action)
      .AddField("side", trade_msg.side)
      .AddField("flags", trade_msg.flags)
      .AddField("ts_recv", trade_msg.ts_recv)
      .AddField("ts_in_delta", trade_msg.ts_in_delta)
      .AddField("sequence", trade_msg.sequence)
      .Finish();
}

std::string ToString(const Mbp1Msg& mbp1_msg) { return detail::MakeString(mbp1_msg); }
std::ostream& operator<<(std::ostream& stream, const Mbp1Msg& mbp1_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("Mbp1Msg")
      .Build()
      .AddField("hd", mbp1_msg.hd)
      .AddField("price", pretty::Px{mbp1_msg.price})
      .AddField("size", mbp1_msg.size)
      .AddField("action", mbp1_msg.action)
      .AddField("side", mbp1_msg.side)
      .AddField("flags", mbp1_msg.flags)
      .AddField("ts_recv", mbp1_msg.ts_recv)
      .AddField("ts_in_delta", mbp1_msg.ts_in_delta)
      .AddField("sequence", mbp1_msg.sequence)

      .AddField("levels", std::get<0>(mbp1_msg.levels))
      .Finish();
}

std::string ToString(const Mbp10Msg& mbp10_msg) {
  return detail::MakeString(mbp10_msg);
}
std::ostream& operator<<(std::ostream& stream, const Mbp10Msg& mbp10_msg) {
  std::ostringstream sub_ss;
  auto helper =
      detail::StreamOpBuilder{sub_ss}.SetSpacer("\n    ").SetIndent("    ").Build();
  for (const auto& level : mbp10_msg.levels) {
    helper.AddItem(level);
  }

  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("Mbp10Msg")
      .Build()
      .AddField("hd", mbp10_msg.hd)
      .AddField("price", pretty::Px{mbp10_msg.price})
      .AddField("size", mbp10_msg.size)
      .AddField("action", mbp10_msg.action)
      .AddField("side", mbp10_msg.side)
      .AddField("flags", mbp10_msg.flags)
      .AddField("depth", mbp10_msg.depth)
      .AddField("ts_recv", mbp10_msg.ts_recv)
      .AddField("ts_in_delta", mbp10_msg.ts_in_delta)
      .AddField("sequence", mbp10_msg.sequence)
      .AddField("levels", static_cast<std::ostringstream&>(helper.Finish()))
      .Finish();
}

std::string ToString(const BboMsg& bbo_msg) { return detail::MakeString(bbo_msg); }
std::ostream& operator<<(std::ostream& stream, const BboMsg& bbo_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("BboMsg")
      .Build()
      .AddField("hd", bbo_msg.hd)
      .AddField("price", pretty::Px{bbo_msg.price})
      .AddField("size", bbo_msg.size)
      .AddField("side", bbo_msg.side)
      .AddField("flags", bbo_msg.flags)
      .AddField("ts_recv", bbo_msg.ts_recv)
      .AddField("sequence", bbo_msg.sequence)

      .AddField("levels", std::get<0>(bbo_msg.levels))
      .Finish();
}

std::string ToString(const Cmbp1Msg& cmbp1_msg) {
  return detail::MakeString(cmbp1_msg);
}
std::ostream& operator<<(std::ostream& stream, const Cmbp1Msg& cmbp1_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("Cmbp1Msg")
      .Build()
      .AddField("hd", cmbp1_msg.hd)
      .AddField("price", pretty::Px{cmbp1_msg.price})
      .AddField("size", cmbp1_msg.size)
      .AddField("action", cmbp1_msg.action)
      .AddField("side", cmbp1_msg.side)
      .AddField("flags", cmbp1_msg.flags)
      .AddField("ts_recv", cmbp1_msg.ts_recv)
      .AddField("ts_in_delta", cmbp1_msg.ts_in_delta)

      .AddField("levels", std::get<0>(cmbp1_msg.levels))
      .Finish();
}

std::string ToString(const CbboMsg& cbbo_msg) { return detail::MakeString(cbbo_msg); }
std::ostream& operator<<(std::ostream& stream, const CbboMsg& cbbo_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("CbboMsg")
      .Build()
      .AddField("hd", cbbo_msg.hd)
      .AddField("price", pretty::Px{cbbo_msg.price})
      .AddField("size", cbbo_msg.size)
      .AddField("side", cbbo_msg.side)
      .AddField("flags", cbbo_msg.flags)
      .AddField("ts_recv", cbbo_msg.ts_recv)

      .AddField("levels", std::get<0>(cbbo_msg.levels))
      .Finish();
}

std::string ToString(const OhlcvMsg& ohlcv_msg) {
  return detail::MakeString(ohlcv_msg);
}
std::ostream& operator<<(std::ostream& stream, const OhlcvMsg& ohlcv_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("OhlcvMsg")
      .Build()
      .AddField("hd", ohlcv_msg.hd)
      .AddField("open", pretty::Px{ohlcv_msg.open})
      .AddField("high", pretty::Px{ohlcv_msg.high})
      .AddField("low", pretty::Px{ohlcv_msg.low})
      .AddField("close", pretty::Px{ohlcv_msg.close})
      .AddField("volume", ohlcv_msg.volume)
      .Finish();
}

std::string ToString(const StatusMsg& status_msg) {
  return detail::MakeString(status_msg);
}
std::ostream& operator<<(std::ostream& stream, const StatusMsg& status_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("StatusMsg")
      .Build()
      .AddField("hd", status_msg.hd)
      .AddField("ts_recv", status_msg.ts_recv)
      .AddField("action", status_msg.action)
      .AddField("reason", status_msg.reason)
      .AddField("trading_event", status_msg.trading_event)
      .AddField("is_trading", status_msg.is_trading)
      .AddField("is_quoting", status_msg.is_quoting)
      .AddField("is_short_sell_restricted", status_msg.is_short_sell_restricted)
      .Finish();
}

bool operator==(const InstrumentDefMsg& lhs, const InstrumentDefMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.ts_recv == rhs.ts_recv &&
         lhs.min_price_increment == rhs.min_price_increment &&
         lhs.display_factor == rhs.display_factor &&
         lhs.raw_instrument_id == rhs.raw_instrument_id &&
         lhs.min_lot_size_round_lot == rhs.min_lot_size_round_lot &&
         lhs.security_update_action == rhs.security_update_action &&
         lhs.instrument_class == rhs.instrument_class &&
         lhs.match_algorithm == rhs.match_algorithm && lhs.channel_id == rhs.channel_id;
}

std::string ToString(const InstrumentDefMsg& instrument_def_msg) {
  return detail::MakeString(instrument_def_msg);
}
std::ostream& operator<<(std::ostream& stream,
                         const InstrumentDefMsg& instrument_def_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("InstrumentDefMsg")
      .Build()
      .AddField("hd", instrument_def_msg.hd)
      .AddField("ts_recv", instrument_def_msg.ts_recv)
      .AddField("min_price_increment",
                pretty::Px{instrument_def_msg.min_price_increment})
      .AddField("display_factor", pretty::Px{instrument_def_msg.display_factor})
      .AddField("raw_instrument_id", instrument_def_msg.raw_instrument_id)
      .AddField("min_lot_size_round_lot", instrument_def_msg.min_lot_size_round_lot)
      .AddField("security_update_action", instrument_def_msg.security_update_action)
      .AddField("instrument_class", instrument_def_msg.instrument_class)
      .AddField("match_algorithm", instrument_def_msg.match_algorithm)
      .AddField("channel_id", instrument_def_msg.channel_id)
      .Finish();
}

bool operator==(const ImbalanceMsg& lhs, const ImbalanceMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.ts_recv == rhs.ts_recv &&
         lhs.ref_price == rhs.ref_price &&
         lhs.cont_book_clr_price == rhs.cont_book_clr_price &&
         lhs.auct_interest_clr_price == rhs.auct_interest_clr_price &&
         lhs.paired_qty == rhs.paired_qty &&
         lhs.total_imbalance_qty == rhs.total_imbalance_qty &&
         lhs.auction_type == rhs.auction_type && lhs.side == rhs.side;
}

std::string ToString(const ImbalanceMsg& imbalance_msg) {
  return detail::MakeString(imbalance_msg);
}
std::ostream& operator<<(std::ostream& stream, const ImbalanceMsg& imbalance_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("ImbalanceMsg")
      .Build()
      .AddField("hd", imbalance_msg.hd)
      .AddField("ts_recv", imbalance_msg.ts_recv)
      .AddField("ref_price", pretty::Px{imbalance_msg.ref_price})
      .AddField("cont_book_clr_price", pretty::Px{imbalance_msg.cont_book_clr_price})
      .AddField("auct_interest_clr_price",
                pretty::Px{imbalance_msg.auct_interest_clr_price})
      .AddField("paired_qty", imbalance_msg.paired_qty)
      .AddField("total_imbalance_qty", imbalance_msg.total_imbalance_qty)
      .AddField("auction_type", imbalance_msg.auction_type)
      .AddField("side", imbalance_msg.side)
      .Finish();
}

std::string ToString(const StatMsg& stat_msg) { return detail::MakeString(stat_msg); }
std::ostream& operator<<(std::ostream& stream, const StatMsg& stat_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("StatMsg")
      .Build()
      .AddField("hd", stat_msg.hd)
      .AddField("ts_recv", stat_msg.ts_recv)
      .AddField("ts_ref", stat_msg.ts_ref)
      .AddField("price", pretty::Px{stat_msg.price})
      .AddField("quantity", stat_msg.quantity)
      .AddField("sequence", stat_msg.sequence)
      .AddField("ts_in_delta", stat_msg.ts_in_delta)
      .AddField("stat_type", stat_msg.stat_type)
      .AddField("channel_id", stat_msg.channel_id)
      .AddField("update_action", stat_msg.update_action)
      .AddField("stat_flags", stat_msg.stat_flags)
      .Finish();
}

std::string ToString(const ErrorMsg& error_msg) {
  return detail::MakeString(error_msg);
}
std::ostream& operator<<(std::ostream& stream, const ErrorMsg& error_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("ErrorMsg")
      .Build()
      .AddField("hd", error_msg.hd)
      .AddField("subscription_id", error_msg.subscription_id)
      .AddField("schema", error_msg.schema)
      .AddField("code", error_msg.code)
      .AddField("is_last", error_msg.is_last)
      .AddField("err", error_msg.err)
      .Finish();
}

std::string ToString(const SymbolMappingMsg& symbol_mapping_msg) {
  return detail::MakeString(symbol_mapping_msg);
}
std::ostream& operator<<(std::ostream& stream,
                         const SymbolMappingMsg& symbol_mapping_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("SymbolMappingMsg")
      .Build()
      .AddField("hd", symbol_mapping_msg.hd)
      .AddField("start_ts", symbol_mapping_msg.start_ts)
      .AddField("end_ts", symbol_mapping_msg.end_ts)
      .AddField("stype_in", symbol_mapping_msg.stype_in)
      .AddField("stype_out", symbol_mapping_msg.stype_out)
      .Finish();
}

std::string ToString(const SystemMsg& system_msg) {
  return detail::MakeString(system_msg);
}
std::ostream& operator<<(std::ostream& stream, const SystemMsg& system_msg) {
  return detail::StreamOpBuilder{stream}
      .SetSpacer("\n    ")
      .SetTypeName("SystemMsg")
      .Build()
      .AddField("hd", system_msg.hd)
      .AddField("subscription_id", system_msg.subscription_id)
      .AddField("schema", system_msg.schema)
      .AddField("code", system_msg.code)
      .AddField("msg", system_msg.msg)
      .Finish();
}
}  // namespace databento::v4
