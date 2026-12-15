#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>  // strncmp
#include <iosfwd>
#include <limits>
#include <string>

#include "databento/datetime.hpp"  // UnixNanos
#include "databento/enums.hpp"
#include "databento/flag_set.hpp"    // FlagSet
#include "databento/publishers.hpp"  // Publisher
#include "databento/record.hpp"      // BidAskPair, ConsolidatedBidAskPair

namespace databento::v4 {
static constexpr std::uint8_t kDbnVersion = 4;

// Common data for all Databento Records. Always found at the beginning of the
// record.
struct RecordHeader {
  // The number of bytes following the header.
  std::uint16_t length;
  // The record type.
  std::uint16_t rtype;
  // The publisher ID assigned by Databento, which denotes the dataset and
  // venue.
  std::uint16_t publisher_id;
  std::array<std::byte, 2> _reserved{};
  // The numeric ID assigned to the instrument.
  std::uint64_t instrument_id;
  // The exchange timestamp in UNIX epoch nanoseconds.
  UnixNanos ts_event;

  // The size of the entire record in bytes. A framing record's size also
  // counts its trailer.
  std::size_t Size() const;
  // Retrieve the publisher based on the publisher ID.
  enum Publisher Publisher() const { return static_cast<enum Publisher>(publisher_id); }
};
static_assert(sizeof(RecordHeader) == 24, "RecordHeader size must match Rust");
static_assert(alignof(RecordHeader) == 8, "RecordHeader must have 8-byte alignment");

// A market-by-order (MBO) tick message. The record of the MBO schema.
struct MboMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::Mbo; }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  std::uint64_t order_id;
  std::int64_t price;
  std::uint32_t size;
  FlagSet flags;
  std::uint8_t channel_id;
  Action action;
  Side side;
  UnixNanos ts_recv;
  TimeDeltaNanos ts_in_delta;
  std::uint32_t sequence;
};
static_assert(sizeof(MboMsg) == 64, "MboMsg size must match Rust");
static_assert(alignof(MboMsg) == 8, "MboMsg must have 8-byte alignment");

// Market-by-price implementation with a book depth of 0. Equivalent to MBP-0. The
// record of the Trades schema.
struct TradeMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::Mbp0; }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  std::int64_t price;
  std::uint32_t size;
  Action action;
  Side side;
  FlagSet flags;
  std::uint8_t _reserved{};
  UnixNanos ts_recv;
  TimeDeltaNanos ts_in_delta;
  std::uint32_t sequence;
};
static_assert(sizeof(TradeMsg) == 56, "TradeMsg size must match Rust");
static_assert(alignof(TradeMsg) == 8, "TradeMsg must have 8-byte alignment");

// Market-by-price implementation with a known book depth of 1. The record of the MBP-1
// and TBBO schemas.
struct Mbp1Msg {
  static bool HasRType(std::uint16_t rtype) {
    return rtype == RType::Mbp1 || rtype == RType::Tbbo;
  }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  std::int64_t price;
  std::uint32_t size;
  Action action;
  Side side;
  FlagSet flags;
  std::uint8_t _reserved{};
  UnixNanos ts_recv;
  TimeDeltaNanos ts_in_delta;
  std::uint32_t sequence;
  std::array<BidAskPair, 1> levels;
};
static_assert(sizeof(Mbp1Msg) == 88, "Mbp1Msg size must match Rust");
static_assert(alignof(Mbp1Msg) == 8, "Mbp1Msg must have 8-byte alignment");

// Market-by-price implementation with a known book depth of 10. The record of the
// MBP-10
// schema.
struct Mbp10Msg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::Mbp10; }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  std::int64_t price;
  std::uint32_t size;
  Action action;
  Side side;
  FlagSet flags;
  std::uint8_t depth;
  UnixNanos ts_recv;
  TimeDeltaNanos ts_in_delta;
  std::uint32_t sequence;
  std::array<BidAskPair, 10> levels;
};
static_assert(sizeof(Mbp10Msg) == 376, "Mbp10Msg size must match Rust");
static_assert(alignof(Mbp10Msg) == 8, "Mbp10Msg must have 8-byte alignment");

// Subsampled market by price with a known book depth of 1. The record of the BBO-1s and
// BBO-1m schemas.
struct BboMsg {
  static bool HasRType(std::uint16_t rtype) {
    return rtype == RType::Bbo1S || rtype == RType::Bbo1M;
  }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  std::int64_t price;
  std::uint32_t size;
  std::uint8_t _reserved1{};
  Side side;
  FlagSet flags;
  std::uint8_t _reserved2{};
  UnixNanos ts_recv;
  std::array<std::byte, 4> _reserved3{};
  std::uint32_t sequence;
  std::array<BidAskPair, 1> levels;
};
static_assert(sizeof(BboMsg) == 88, "BboMsg size must match Rust");
static_assert(alignof(BboMsg) == 8, "BboMsg must have 8-byte alignment");

// Consolidated market-by-price implementation with a known book depth of 1. The record
// of
// the CMBP-1 schema.
struct Cmbp1Msg {
  static bool HasRType(std::uint16_t rtype) {
    return rtype == RType::Cmbp1 || rtype == RType::Tcbbo;
  }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  std::int64_t price;
  std::uint32_t size;
  Action action;
  Side side;
  FlagSet flags;
  std::array<std::byte, 1> _reserved1{};
  UnixNanos ts_recv;
  TimeDeltaNanos ts_in_delta;
  std::array<std::byte, 4> _reserved2{};
  std::array<ConsolidatedBidAskPair, 1> levels;
};
static_assert(sizeof(Cmbp1Msg) == 88, "Cmbp1Msg size must match Rust");
static_assert(alignof(Cmbp1Msg) == 8, "Cmbp1Msg must have 8-byte alignment");

// Subsampled consolidated market by price with a known book depth of 1. The record of
// the CBBO-1s and CBBO-1m schemas.
struct CbboMsg {
  static bool HasRType(std::uint16_t rtype) {
    return rtype == RType::Cbbo1S || rtype == RType::Cbbo1M;
  }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  std::int64_t price;
  std::uint32_t size;
  std::uint8_t _reserved1{};
  Side side;
  FlagSet flags;
  std::uint8_t _reserved2{};
  UnixNanos ts_recv;
  std::array<std::byte, 8> _reserved3{};
  std::array<ConsolidatedBidAskPair, 1> levels;
};
static_assert(sizeof(CbboMsg) == 88, "CbboMsg size must match Rust");
static_assert(alignof(CbboMsg) == 8, "CbboMsg must have 8-byte alignment");

// The record of the TBBO schema.
using TbboMsg = Mbp1Msg;
// The record of the BBO-1s schema.
using Bbo1SMsg = BboMsg;
// The record of the BBO-1m schema.
using Bbo1MMsg = BboMsg;
// The record of the TCBBO schema.
using TcbboMsg = Cmbp1Msg;
// The record of the CBBO-1s schema.
using Cbbo1SMsg = CbboMsg;
// The record of the CBBO-1m schema.
using Cbbo1MMsg = CbboMsg;
// Open, high, low, close, and volume. The record of the following schemas:
// - OHLCV-1s
// - OHLCV-1m
// - OHLCV-1h
// - OHLCV-1d
// - OHLCV-eod
struct OhlcvMsg {
  static bool HasRType(std::uint16_t rtype) {
    return rtype == RType::Ohlcv1S || rtype == RType::Ohlcv1M ||
           rtype == RType::Ohlcv1H || rtype == RType::Ohlcv1D ||
           rtype == RType::OhlcvEod;
  }

  UnixNanos IndexTs() const { return hd.ts_event; }

  RecordHeader hd;
  std::int64_t open;
  std::int64_t high;
  std::int64_t low;
  std::int64_t close;
  std::uint64_t volume;
};
static_assert(sizeof(OhlcvMsg) == 64, "OhlcvMsg size must match Rust");
static_assert(alignof(OhlcvMsg) == 8, "OhlcvMsg must have 8-byte alignment");

// A trading status update message. The record of the status schema.
struct StatusMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::Status; }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  UnixNanos ts_recv;
  StatusAction action;
  StatusReason reason;
  TradingEvent trading_event;
  TriState is_trading;
  TriState is_quoting;
  TriState is_short_sell_restricted;
  std::array<std::byte, 7> _reserved{};
};
static_assert(sizeof(StatusMsg) == 48, "StatusMsg size must match Rust");
static_assert(alignof(StatusMsg) == 8, "StatusMsg must have 8-byte alignment");

// A definition of an instrument. The record of the definition schema.
struct InstrumentDefMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::InstrumentDef; }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  UnixNanos ts_recv;
  std::int64_t min_price_increment;
  std::int64_t display_factor;
  std::uint64_t raw_instrument_id;
  std::int32_t min_lot_size_round_lot;
  SecurityUpdateAction security_update_action;
  InstrumentClass instrument_class;
  MatchAlgorithm match_algorithm;
  std::uint8_t channel_id;
};
static_assert(sizeof(InstrumentDefMsg) == 64, "InstrumentDefMsg size must match Rust");
static_assert(alignof(InstrumentDefMsg) == 8,
              "InstrumentDefMsg must have 8-byte alignment");

// An auction imbalance message.
struct ImbalanceMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::Imbalance; }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  UnixNanos ts_recv;
  std::int64_t ref_price;
  std::int64_t cont_book_clr_price;
  std::int64_t auct_interest_clr_price;
  std::uint32_t paired_qty;
  std::uint32_t total_imbalance_qty;
  char auction_type;
  Side side;
  std::array<std::byte, 6> _reserved{};
};
static_assert(sizeof(ImbalanceMsg) == 72, "ImbalanceMsg size must match Rust");
static_assert(alignof(ImbalanceMsg) == 8, "ImbalanceMsg must have 8-byte alignment");

// A statistics message. A catchall for various data disseminated by publishers. The
// `stat_type` indicates the statistic contained in the message.
struct StatMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::Statistics; }

  UnixNanos IndexTs() const { return ts_recv; }

  RecordHeader hd;
  UnixNanos ts_recv;
  UnixNanos ts_ref;
  std::int64_t price;
  std::int64_t quantity;
  std::uint32_t sequence;
  TimeDeltaNanos ts_in_delta;
  StatType stat_type;
  std::uint8_t channel_id;
  StatUpdateAction update_action;
  std::uint8_t stat_flags;
  std::array<std::byte, 3> _reserved{};
};
static_assert(sizeof(StatMsg) == 72, "StatMsg size must match Rust");
static_assert(alignof(StatMsg) == 8, "StatMsg must have 8-byte alignment");

// An error message from the Databento Live Subscription Gateway (LSG).
struct ErrorMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::Error; }

  UnixNanos IndexTs() const { return hd.ts_event; }

  const char* Err() const { return err.data(); }

  RecordHeader hd;
  std::uint32_t subscription_id;
  Schema schema;
  ErrorCode code;
  std::uint8_t is_last;
  std::array<std::byte, 2> _reserved{};
  std::array<char, 302> err;
};
static_assert(sizeof(ErrorMsg) == 336, "ErrorMsg size must match Rust");
static_assert(alignof(ErrorMsg) == 8, "ErrorMsg must have 8-byte alignment");

// A symbol mapping message from the live API which maps a symbol from one `SType` to
// another.
struct SymbolMappingMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::SymbolMapping; }

  UnixNanos IndexTs() const { return hd.ts_event; }

  RecordHeader hd;
  UnixNanos start_ts;
  UnixNanos end_ts;
  SType stype_in;
  SType stype_out;
  std::array<std::byte, 6> _reserved{};
};
static_assert(sizeof(SymbolMappingMsg) == 48, "SymbolMappingMsg size must match Rust");
static_assert(alignof(SymbolMappingMsg) == 8,
              "SymbolMappingMsg must have 8-byte alignment");

// A non-error message from the Databento Live Subscription Gateway (LSG). Also used
// for heartbeating.
struct SystemMsg {
  static bool HasRType(std::uint16_t rtype) { return rtype == RType::System; }

  UnixNanos IndexTs() const { return hd.ts_event; }

  const char* Msg() const { return msg.data(); }
  bool IsHeartbeat() const {
    // Check if code is unset
    if (static_cast<std::uint8_t>(code) == std::numeric_limits<std::uint8_t>::max()) {
      return std::strncmp(msg.data(), "Heartbeat", 9) == 0;
    }
    return code == SystemCode::Heartbeat;
  }

  RecordHeader hd;
  std::uint32_t subscription_id;
  Schema schema;
  SystemCode code;
  std::array<std::byte, 2> _reserved{};
  std::array<char, 303> msg;
};
static_assert(sizeof(SystemMsg) == 336, "SystemMsg size must match Rust");
static_assert(alignof(SystemMsg) == 8, "SystemMsg must have 8-byte alignment");

inline bool operator==(const RecordHeader& lhs, const RecordHeader& rhs) {
  return lhs.length == rhs.length && lhs.rtype == rhs.rtype &&
         lhs.publisher_id == rhs.publisher_id &&
         lhs.instrument_id == rhs.instrument_id && lhs.ts_event == rhs.ts_event;
}
inline bool operator!=(const RecordHeader& lhs, const RecordHeader& rhs) {
  return !(lhs == rhs);
}

inline bool operator==(const MboMsg& lhs, const MboMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.order_id == rhs.order_id && lhs.price == rhs.price &&
         lhs.size == rhs.size && lhs.flags == rhs.flags &&
         lhs.channel_id == rhs.channel_id && lhs.action == rhs.action &&
         lhs.side == rhs.side && lhs.ts_recv == rhs.ts_recv &&
         lhs.ts_in_delta == rhs.ts_in_delta && lhs.sequence == rhs.sequence;
}
inline bool operator!=(const MboMsg& lhs, const MboMsg& rhs) { return !(lhs == rhs); }
inline bool operator==(const TradeMsg& lhs, const TradeMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.price == rhs.price && lhs.size == rhs.size &&
         lhs.action == rhs.action && lhs.side == rhs.side && lhs.flags == rhs.flags &&
         lhs.ts_recv == rhs.ts_recv && lhs.ts_in_delta == rhs.ts_in_delta &&
         lhs.sequence == rhs.sequence;
}
inline bool operator!=(const TradeMsg& lhs, const TradeMsg& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const Mbp1Msg& lhs, const Mbp1Msg& rhs) {
  return lhs.hd == rhs.hd && lhs.price == rhs.price && lhs.size == rhs.size &&
         lhs.action == rhs.action && lhs.side == rhs.side && lhs.flags == rhs.flags &&
         lhs.ts_recv == rhs.ts_recv && lhs.ts_in_delta == rhs.ts_in_delta &&
         lhs.sequence == rhs.sequence && lhs.levels == rhs.levels;
}
inline bool operator!=(const Mbp1Msg& lhs, const Mbp1Msg& rhs) { return !(lhs == rhs); }
inline bool operator==(const Mbp10Msg& lhs, const Mbp10Msg& rhs) {
  return lhs.hd == rhs.hd && lhs.price == rhs.price && lhs.size == rhs.size &&
         lhs.action == rhs.action && lhs.side == rhs.side && lhs.flags == rhs.flags &&
         lhs.depth == rhs.depth && lhs.ts_recv == rhs.ts_recv &&
         lhs.ts_in_delta == rhs.ts_in_delta && lhs.sequence == rhs.sequence &&
         lhs.levels == rhs.levels;
}
inline bool operator!=(const Mbp10Msg& lhs, const Mbp10Msg& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const BboMsg& lhs, const BboMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.price == rhs.price && lhs.size == rhs.size &&
         lhs.side == rhs.side && lhs.flags == rhs.flags && lhs.ts_recv == rhs.ts_recv &&
         lhs.sequence == rhs.sequence && lhs.levels == rhs.levels;
}
inline bool operator!=(const BboMsg& lhs, const BboMsg& rhs) { return !(lhs == rhs); }
inline bool operator==(const Cmbp1Msg& lhs, const Cmbp1Msg& rhs) {
  return lhs.hd == rhs.hd && lhs.price == rhs.price && lhs.size == rhs.size &&
         lhs.action == rhs.action && lhs.side == rhs.side && lhs.flags == rhs.flags &&
         lhs.ts_recv == rhs.ts_recv && lhs.ts_in_delta == rhs.ts_in_delta &&
         lhs.levels == rhs.levels;
}
inline bool operator!=(const Cmbp1Msg& lhs, const Cmbp1Msg& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const CbboMsg& lhs, const CbboMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.price == rhs.price && lhs.size == rhs.size &&
         lhs.side == rhs.side && lhs.flags == rhs.flags && lhs.ts_recv == rhs.ts_recv &&
         lhs.levels == rhs.levels;
}
inline bool operator!=(const CbboMsg& lhs, const CbboMsg& rhs) { return !(lhs == rhs); }
inline bool operator==(const OhlcvMsg& lhs, const OhlcvMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.open == rhs.open && lhs.high == rhs.high &&
         lhs.low == rhs.low && lhs.close == rhs.close && lhs.volume == rhs.volume;
}
inline bool operator!=(const OhlcvMsg& lhs, const OhlcvMsg& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const StatusMsg& lhs, const StatusMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.ts_recv == rhs.ts_recv && lhs.action == rhs.action &&
         lhs.reason == rhs.reason && lhs.trading_event == rhs.trading_event &&
         lhs.is_trading == rhs.is_trading && lhs.is_quoting == rhs.is_quoting &&
         lhs.is_short_sell_restricted == rhs.is_short_sell_restricted;
}
inline bool operator!=(const StatusMsg& lhs, const StatusMsg& rhs) {
  return !(lhs == rhs);
}

bool operator==(const InstrumentDefMsg& lhs, const InstrumentDefMsg& rhs);
inline bool operator!=(const InstrumentDefMsg& lhs, const InstrumentDefMsg& rhs) {
  return !(lhs == rhs);
}

bool operator==(const ImbalanceMsg& lhs, const ImbalanceMsg& rhs);
inline bool operator!=(const ImbalanceMsg& lhs, const ImbalanceMsg& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const StatMsg& lhs, const StatMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.ts_recv == rhs.ts_recv && lhs.ts_ref == rhs.ts_ref &&
         lhs.price == rhs.price && lhs.quantity == rhs.quantity &&
         lhs.sequence == rhs.sequence && lhs.ts_in_delta == rhs.ts_in_delta &&
         lhs.stat_type == rhs.stat_type && lhs.channel_id == rhs.channel_id &&
         lhs.update_action == rhs.update_action && lhs.stat_flags == rhs.stat_flags;
}
inline bool operator!=(const StatMsg& lhs, const StatMsg& rhs) { return !(lhs == rhs); }
inline bool operator==(const ErrorMsg& lhs, const ErrorMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.subscription_id == rhs.subscription_id &&
         lhs.schema == rhs.schema && lhs.code == rhs.code &&
         lhs.is_last == rhs.is_last && lhs.err == rhs.err;
}
inline bool operator!=(const ErrorMsg& lhs, const ErrorMsg& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const SymbolMappingMsg& lhs, const SymbolMappingMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.start_ts == rhs.start_ts && lhs.end_ts == rhs.end_ts &&
         lhs.stype_in == rhs.stype_in && lhs.stype_out == rhs.stype_out;
}
inline bool operator!=(const SymbolMappingMsg& lhs, const SymbolMappingMsg& rhs) {
  return !(lhs == rhs);
}
inline bool operator==(const SystemMsg& lhs, const SystemMsg& rhs) {
  return lhs.hd == rhs.hd && lhs.subscription_id == rhs.subscription_id &&
         lhs.schema == rhs.schema && lhs.code == rhs.code && lhs.msg == rhs.msg;
}
inline bool operator!=(const SystemMsg& lhs, const SystemMsg& rhs) {
  return !(lhs == rhs);
}

std::string ToString(const RecordHeader& header);
std::ostream& operator<<(std::ostream& stream, const RecordHeader& header);

std::string ToString(const MboMsg& mbo_msg);
std::ostream& operator<<(std::ostream& stream, const MboMsg& mbo_msg);
std::string ToString(const TradeMsg& trade_msg);
std::ostream& operator<<(std::ostream& stream, const TradeMsg& trade_msg);
std::string ToString(const Mbp1Msg& mbp1_msg);
std::ostream& operator<<(std::ostream& stream, const Mbp1Msg& mbp1_msg);
std::string ToString(const Mbp10Msg& mbp10_msg);
std::ostream& operator<<(std::ostream& stream, const Mbp10Msg& mbp10_msg);
std::string ToString(const BboMsg& bbo_msg);
std::ostream& operator<<(std::ostream& stream, const BboMsg& bbo_msg);
std::string ToString(const Cmbp1Msg& cmbp1_msg);
std::ostream& operator<<(std::ostream& stream, const Cmbp1Msg& cmbp1_msg);
std::string ToString(const CbboMsg& cbbo_msg);
std::ostream& operator<<(std::ostream& stream, const CbboMsg& cbbo_msg);
std::string ToString(const OhlcvMsg& ohlcv_msg);
std::ostream& operator<<(std::ostream& stream, const OhlcvMsg& ohlcv_msg);
std::string ToString(const StatusMsg& status_msg);
std::ostream& operator<<(std::ostream& stream, const StatusMsg& status_msg);
std::string ToString(const InstrumentDefMsg& instrument_def_msg);
std::ostream& operator<<(std::ostream& stream,
                         const InstrumentDefMsg& instrument_def_msg);
std::string ToString(const ImbalanceMsg& imbalance_msg);
std::ostream& operator<<(std::ostream& stream, const ImbalanceMsg& imbalance_msg);
std::string ToString(const StatMsg& stat_msg);
std::ostream& operator<<(std::ostream& stream, const StatMsg& stat_msg);
std::string ToString(const ErrorMsg& error_msg);
std::ostream& operator<<(std::ostream& stream, const ErrorMsg& error_msg);
std::string ToString(const SymbolMappingMsg& symbol_mapping_msg);
std::ostream& operator<<(std::ostream& stream,
                         const SymbolMappingMsg& symbol_mapping_msg);
std::string ToString(const SystemMsg& system_msg);
std::ostream& operator<<(std::ostream& stream, const SystemMsg& system_msg);
}  // namespace databento::v4
