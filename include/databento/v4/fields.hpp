#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

#include "databento/datetime.hpp"  // TimeDeltaNanos, UnixDays, UnixNanos
#include "databento/enums.hpp"
#include "databento/flag_set.hpp"  // FlagSet
#include "databento/record.hpp"    // BidAskPair, ConsolidatedBidAskPair
#include "databento/v4.hpp"        // RecordHeader
#include "databento/v4/detail/field_decode.hpp"

namespace databento::v4 {
// A fixed-point value: a raw integer and its scale.
struct Decimal {
  // The unscaled integer value.
  std::int64_t raw;
  // The base-10 exponent applied to `raw`.
  std::int8_t scale;
};

// The type of a 32-bit bit set field whose labels the stream layout gives. Records
// store it as `std::uint32_t`.
struct BitSet32 {};

// The type of a character enum field whose labels the stream layout gives. Records
// store it as `char`.
struct EnumChar {};

// A field in the DBN version 4 field registry whose value has type `T`.
template <typename T>
struct Field {
  std::uint16_t id;
};

// The DBN field type of `T`: its type ID, its size in bytes if it's an array or 0
// otherwise, and the name of its labels if it's an enum or bit set. `Decode` reads its
// `Value` from a field's bytes.
template <typename T>
struct FieldTraits;

template <>
struct FieldTraits<std::uint8_t> : detail::FieldDecode<std::uint8_t> {
  static constexpr std::uint8_t kTypeId = 0x01;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<std::uint16_t> : detail::FieldDecode<std::uint16_t> {
  static constexpr std::uint8_t kTypeId = 0x02;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<std::uint32_t> : detail::FieldDecode<std::uint32_t> {
  static constexpr std::uint8_t kTypeId = 0x03;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<std::uint64_t> : detail::FieldDecode<std::uint64_t> {
  static constexpr std::uint8_t kTypeId = 0x04;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<std::int8_t> : detail::FieldDecode<std::int8_t> {
  static constexpr std::uint8_t kTypeId = 0x05;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<std::int16_t> : detail::FieldDecode<std::int16_t> {
  static constexpr std::uint8_t kTypeId = 0x06;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<std::int32_t> : detail::FieldDecode<std::int32_t> {
  static constexpr std::uint8_t kTypeId = 0x07;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<std::int64_t> : detail::FieldDecode<std::int64_t> {
  static constexpr std::uint8_t kTypeId = 0x08;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<double> : detail::FieldDecode<double> {
  static constexpr std::uint8_t kTypeId = 0x0A;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<Decimal> : detail::FieldDecode<Decimal> {
  static constexpr std::uint8_t kTypeId = 0x0B;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<UnixNanos> : detail::FieldDecode<UnixNanos> {
  static constexpr std::uint8_t kTypeId = 0x0C;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<char> : detail::FieldDecode<char> {
  static constexpr std::uint8_t kTypeId = 0x0D;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<std::string_view> : detail::FieldDecode<std::string_view> {
  static constexpr std::uint8_t kTypeId = 0x0E;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<UnixDays> : detail::FieldDecode<UnixDays> {
  static constexpr std::uint8_t kTypeId = 0x0F;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<TimeDeltaNanos> : detail::FieldDecode<TimeDeltaNanos> {
  static constexpr std::uint8_t kTypeId = 0x07;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<FlagSet> : detail::FieldDecode<FlagSet> {
  static constexpr std::uint8_t kTypeId = 0x30;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "FlagSet";
};

template <>
struct FieldTraits<BitSet32> : detail::FieldDecode<BitSet32> {
  static constexpr std::uint8_t kTypeId = 0x32;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<EnumChar> : detail::FieldDecode<EnumChar> {
  static constexpr std::uint8_t kTypeId = 0x20;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<RecordHeader> : detail::FieldDecode<RecordHeader> {
  static constexpr std::uint8_t kTypeId = 0x40;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<BidAskPair> : detail::FieldDecode<BidAskPair> {
  static constexpr std::uint8_t kTypeId = 0x40;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<ConsolidatedBidAskPair>
    : detail::FieldDecode<ConsolidatedBidAskPair> {
  static constexpr std::uint8_t kTypeId = 0x40;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName{};
};

template <>
struct FieldTraits<databento::RType> : detail::FieldDecode<databento::RType> {
  static constexpr std::uint8_t kTypeId = 0x21;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "RType";
};

template <>
struct FieldTraits<databento::Side> : detail::FieldDecode<databento::Side> {
  static constexpr std::uint8_t kTypeId = 0x20;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "Side";
};

template <>
struct FieldTraits<databento::Action> : detail::FieldDecode<databento::Action> {
  static constexpr std::uint8_t kTypeId = 0x20;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "Action";
};

template <>
struct FieldTraits<databento::InstrumentClass>
    : detail::FieldDecode<databento::InstrumentClass> {
  static constexpr std::uint8_t kTypeId = 0x20;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "InstrumentClass";
};

template <>
struct FieldTraits<databento::MatchAlgorithm>
    : detail::FieldDecode<databento::MatchAlgorithm> {
  static constexpr std::uint8_t kTypeId = 0x20;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "MatchAlgorithm";
};

template <>
struct FieldTraits<databento::UserDefinedInstrument>
    : detail::FieldDecode<databento::UserDefinedInstrument> {
  static constexpr std::uint8_t kTypeId = 0x20;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "UserDefinedInstrument";
};

template <>
struct FieldTraits<databento::SecurityUpdateAction>
    : detail::FieldDecode<databento::SecurityUpdateAction> {
  static constexpr std::uint8_t kTypeId = 0x20;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "SecurityUpdateAction";
};

template <>
struct FieldTraits<databento::SType> : detail::FieldDecode<databento::SType> {
  static constexpr std::uint8_t kTypeId = 0x21;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "SType";
};

template <>
struct FieldTraits<databento::Schema> : detail::FieldDecode<databento::Schema> {
  static constexpr std::uint8_t kTypeId = 0x22;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "Schema";
};

template <>
struct FieldTraits<databento::Encoding> : detail::FieldDecode<databento::Encoding> {
  static constexpr std::uint8_t kTypeId = 0x21;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "Encoding";
};

template <>
struct FieldTraits<databento::Compression>
    : detail::FieldDecode<databento::Compression> {
  static constexpr std::uint8_t kTypeId = 0x21;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "Compression";
};

template <>
struct FieldTraits<databento::StatType> : detail::FieldDecode<databento::StatType> {
  static constexpr std::uint8_t kTypeId = 0x22;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "StatType";
};

template <>
struct FieldTraits<databento::StatUpdateAction>
    : detail::FieldDecode<databento::StatUpdateAction> {
  static constexpr std::uint8_t kTypeId = 0x21;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "StatUpdateAction";
};

template <>
struct FieldTraits<databento::StatusAction>
    : detail::FieldDecode<databento::StatusAction> {
  static constexpr std::uint8_t kTypeId = 0x22;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "StatusAction";
};

template <>
struct FieldTraits<databento::StatusReason>
    : detail::FieldDecode<databento::StatusReason> {
  static constexpr std::uint8_t kTypeId = 0x22;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "StatusReason";
};

template <>
struct FieldTraits<databento::TradingEvent>
    : detail::FieldDecode<databento::TradingEvent> {
  static constexpr std::uint8_t kTypeId = 0x22;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "TradingEvent";
};

template <>
struct FieldTraits<databento::TriState> : detail::FieldDecode<databento::TriState> {
  static constexpr std::uint8_t kTypeId = 0x20;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "TriState";
};

template <>
struct FieldTraits<databento::VersionUpgradePolicy>
    : detail::FieldDecode<databento::VersionUpgradePolicy> {
  static constexpr std::uint8_t kTypeId = 0x21;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "VersionUpgradePolicy";
};

template <>
struct FieldTraits<databento::ErrorCode> : detail::FieldDecode<databento::ErrorCode> {
  static constexpr std::uint8_t kTypeId = 0x21;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "ErrorCode";
};

template <>
struct FieldTraits<databento::SystemCode> : detail::FieldDecode<databento::SystemCode> {
  static constexpr std::uint8_t kTypeId = 0x21;
  static constexpr std::uint16_t kArrayWireSize = 0;
  static constexpr std::string_view kLabelName = "SystemCode";
};

template <typename T, std::size_t N>
struct FieldTraits<std::array<T, N>> : detail::FieldDecode<std::array<T, N>> {
  static_assert(sizeof(T) * N <= std::numeric_limits<std::uint16_t>::max(),
                "array size exceeds u16");

  static constexpr std::uint8_t kTypeId = FieldTraits<T>::kTypeId;
  static constexpr std::uint16_t kArrayWireSize = sizeof(T) * N;
  static constexpr std::string_view kLabelName = FieldTraits<T>::kLabelName;
};

namespace fields {

// Field ID for `length`.
inline constexpr Field<std::uint16_t> kLength{0x01};
// Field ID for `rtype`.
inline constexpr Field<std::uint16_t> kRtype{0x02};
// Field ID for `publisher_id`.
inline constexpr Field<std::uint16_t> kPublisherId{0x03};
// Field ID for `instrument_id`.
inline constexpr Field<std::uint64_t> kInstrumentId{0x04};
// Field ID for `ts_event`.
inline constexpr Field<UnixNanos> kTsEvent{0x05};
// Field ID for `price`.
inline constexpr Field<Decimal> kPrice{0x10};
// Field ID for `size`.
inline constexpr Field<std::uint32_t> kSize{0x11};
// Field ID for `action`.
inline constexpr Field<Action> kAction{0x12};
// Field ID for `side`.
inline constexpr Field<Side> kSide{0x13};
// Field ID for `flags`.
inline constexpr Field<FlagSet> kFlags{0x14};
// Field ID for `depth`.
inline constexpr Field<std::uint8_t> kDepth{0x15};
// Field ID for `ts_recv`.
inline constexpr Field<UnixNanos> kTsRecv{0x16};
// Field ID for `ts_in_delta`.
inline constexpr Field<TimeDeltaNanos> kTsInDelta{0x17};
// Field ID for `sequence`.
inline constexpr Field<std::uint32_t> kSequence{0x18};
// Field ID for `order_id`.
inline constexpr Field<std::uint64_t> kOrderId{0x19};
// Field ID for `trade_condition`.
inline constexpr Field<EnumChar> kTradeCondition{0x1A};
// Field ID for `channel_id`.
inline constexpr Field<std::uint8_t> kChannelId{0x1B};
// Field ID for `bid_px`.
inline constexpr Field<Decimal> kBidPx{0x1C};
// Field ID for `ask_px`.
inline constexpr Field<Decimal> kAskPx{0x1D};
// Field ID for `bid_sz`.
inline constexpr Field<std::uint32_t> kBidSz{0x1E};
// Field ID for `ask_sz`.
inline constexpr Field<std::uint32_t> kAskSz{0x1F};
// Field ID for `bid_ct`.
inline constexpr Field<std::uint32_t> kBidCt{0x20};
// Field ID for `ask_ct`.
inline constexpr Field<std::uint32_t> kAskCt{0x21};
// Field ID for `bid_pb`.
inline constexpr Field<std::uint16_t> kBidPb{0x22};
// Field ID for `ask_pb`.
inline constexpr Field<std::uint16_t> kAskPb{0x23};
// Field ID for `open`.
inline constexpr Field<Decimal> kOpen{0x24};
// Field ID for `high`.
inline constexpr Field<Decimal> kHigh{0x25};
// Field ID for `low`.
inline constexpr Field<Decimal> kLow{0x26};
// Field ID for `close`.
inline constexpr Field<Decimal> kClose{0x27};
// Field ID for `volume`.
inline constexpr Field<std::uint64_t> kVolume{0x28};
// Field ID for `status_action`.
inline constexpr Field<StatusAction> kStatusAction{0x29};
// Field ID for `reason`.
inline constexpr Field<StatusReason> kReason{0x2A};
// Field ID for `trading_event`.
inline constexpr Field<TradingEvent> kTradingEvent{0x2B};
// Field ID for `is_trading`.
inline constexpr Field<TriState> kIsTrading{0x2C};
// Field ID for `is_quoting`.
inline constexpr Field<TriState> kIsQuoting{0x2D};
// Field ID for `is_short_sell_restricted`.
inline constexpr Field<TriState> kIsShortSellRestricted{0x2E};
// Field ID for `raw_symbol`.
inline constexpr Field<std::string_view> kRawSymbol{0x2F};
// Field ID for `min_price_increment`.
inline constexpr Field<Decimal> kMinPriceIncrement{0x30};
// Field ID for `display_factor`.
inline constexpr Field<Decimal> kDisplayFactor{0x31};
// Field ID for `raw_instrument_id`.
inline constexpr Field<std::uint64_t> kRawInstrumentId{0x32};
// Field ID for `min_lot_size_round_lot`.
inline constexpr Field<std::int32_t> kMinLotSizeRoundLot{0x33};
// Field ID for `security_update_action`.
inline constexpr Field<SecurityUpdateAction> kSecurityUpdateAction{0x34};
// Field ID for `instrument_class`.
inline constexpr Field<InstrumentClass> kInstrumentClass{0x35};
// Field ID for `match_algorithm`.
inline constexpr Field<MatchAlgorithm> kMatchAlgorithm{0x36};
// Field ID for `ref_price`.
inline constexpr Field<Decimal> kRefPrice{0x37};
// Field ID for `auct_interest_clr_price`.
inline constexpr Field<Decimal> kAuctInterestClrPrice{0x38};
// Field ID for `cont_book_clr_price`.
inline constexpr Field<Decimal> kContBookClrPrice{0x39};
// Field ID for `total_imbalance_qty`.
inline constexpr Field<std::uint32_t> kTotalImbalanceQty{0x3A};
// Field ID for `paired_qty`.
inline constexpr Field<std::uint32_t> kPairedQty{0x3B};
// Field ID for `auction_type`.
inline constexpr Field<char> kAuctionType{0x3C};
// Field ID for `ts_ref`.
inline constexpr Field<UnixNanos> kTsRef{0x3D};
// Field ID for `quantity`.
inline constexpr Field<std::int64_t> kQuantity{0x3E};
// Field ID for `stat_type`.
inline constexpr Field<StatType> kStatType{0x3F};
// Field ID for `update_action`.
inline constexpr Field<StatUpdateAction> kUpdateAction{0x40};
// Field ID for `stat_flags`.
inline constexpr Field<std::uint8_t> kStatFlags{0x41};
// Field ID for `subscription_id`.
inline constexpr Field<std::uint32_t> kSubscriptionId{0x42};
// Field ID for `schema`.
inline constexpr Field<Schema> kSchema{0x43};
// Field ID for `err`.
inline constexpr Field<std::string_view> kErr{0x44};
// Field ID for `error_code`.
inline constexpr Field<ErrorCode> kErrorCode{0x45};
// Field ID for `is_last`.
inline constexpr Field<std::uint8_t> kIsLast{0x46};
// Field ID for `msg`.
inline constexpr Field<std::string_view> kMsg{0x47};
// Field ID for `system_code`.
inline constexpr Field<SystemCode> kSystemCode{0x48};
// Field ID for `stype_in`.
inline constexpr Field<SType> kStypeIn{0x49};
// Field ID for `stype_out`.
inline constexpr Field<SType> kStypeOut{0x4A};
// Field ID for `stype_in_symbol`.
inline constexpr Field<std::string_view> kStypeInSymbol{0x4B};
// Field ID for `stype_out_symbol`.
inline constexpr Field<std::string_view> kStypeOutSymbol{0x4C};
// Field ID for `start_ts`.
inline constexpr Field<UnixNanos> kStartTs{0x4D};
// Field ID for `end_ts`.
inline constexpr Field<UnixNanos> kEndTs{0x4E};
// Field ID for `ts_out`.
inline constexpr Field<UnixNanos> kTsOut{0x4F};
// Field ID for `hd`, the record header.
inline constexpr Field<RecordHeader> kHd{0x50};
// Field ID for `levels` with a depth of 1, an array of `BidAskPair`.
inline constexpr Field<std::array<BidAskPair, 1>> kLevels1{0x51};
// Field ID for `levels` with a depth of 10, an array of `BidAskPair`.
inline constexpr Field<std::array<BidAskPair, 10>> kLevels10{0x51};
// Field ID for `consolidated_levels` with a depth of 1, an array of
// `ConsolidatedBidAskPair`.
inline constexpr Field<std::array<ConsolidatedBidAskPair, 1>> kConsolidatedLevels1{
    0x52};
// Field ID for `expiration`.
inline constexpr Field<UnixNanos> kExpiration{0x53};
// Field ID for `activation`.
inline constexpr Field<UnixNanos> kActivation{0x54};
// Field ID for `high_limit_price`.
inline constexpr Field<Decimal> kHighLimitPrice{0x55};
// Field ID for `low_limit_price`.
inline constexpr Field<Decimal> kLowLimitPrice{0x56};
// Field ID for `max_price_variation`.
inline constexpr Field<Decimal> kMaxPriceVariation{0x57};
// Field ID for `unit_of_measure_qty`.
inline constexpr Field<Decimal> kUnitOfMeasureQty{0x58};
// Field ID for `min_price_increment_amount`.
inline constexpr Field<Decimal> kMinPriceIncrementAmount{0x59};
// Field ID for `price_ratio`.
inline constexpr Field<Decimal> kPriceRatio{0x5A};
// Field ID for `strike_price`.
inline constexpr Field<Decimal> kStrikePrice{0x5B};
// Field ID for `leg_price`.
inline constexpr Field<Decimal> kLegPrice{0x5C};
// Field ID for `leg_delta`.
inline constexpr Field<Decimal> kLegDelta{0x5D};
// Field ID for `inst_attrib_value`.
inline constexpr Field<BitSet32> kInstAttribValue{0x5E};
// Field ID for `underlying_id`.
inline constexpr Field<std::uint32_t> kUnderlyingId{0x5F};
// Field ID for `market_depth_implied`.
inline constexpr Field<std::int32_t> kMarketDepthImplied{0x60};
// Field ID for `market_depth`.
inline constexpr Field<std::int32_t> kMarketDepth{0x61};
// Field ID for `market_segment_id`.
inline constexpr Field<std::uint32_t> kMarketSegmentId{0x62};
// Field ID for `max_trade_vol`.
inline constexpr Field<std::uint32_t> kMaxTradeVol{0x63};
// Field ID for `min_lot_size`.
inline constexpr Field<std::int32_t> kMinLotSize{0x64};
// Field ID for `min_lot_size_block`.
inline constexpr Field<std::int32_t> kMinLotSizeBlock{0x65};
// Field ID for `min_trade_vol`.
inline constexpr Field<std::uint32_t> kMinTradeVol{0x66};
// Field ID for `contract_multiplier`.
inline constexpr Field<std::int32_t> kContractMultiplier{0x67};
// Field ID for `decay_quantity`.
inline constexpr Field<std::int32_t> kDecayQuantity{0x68};
// Field ID for `original_contract_size`.
inline constexpr Field<std::int32_t> kOriginalContractSize{0x69};
// Field ID for `leg_instrument_id`.
inline constexpr Field<std::uint32_t> kLegInstrumentId{0x6A};
// Field ID for `leg_ratio_price_numerator`.
inline constexpr Field<std::int32_t> kLegRatioPriceNumerator{0x6B};
// Field ID for `leg_ratio_price_denominator`.
inline constexpr Field<std::int32_t> kLegRatioPriceDenominator{0x6C};
// Field ID for `leg_ratio_qty_numerator`.
inline constexpr Field<std::int32_t> kLegRatioQtyNumerator{0x6D};
// Field ID for `leg_ratio_qty_denominator`.
inline constexpr Field<std::int32_t> kLegRatioQtyDenominator{0x6E};
// Field ID for `leg_underlying_id`.
inline constexpr Field<std::uint32_t> kLegUnderlyingId{0x6F};
// Field ID for `appl_id`.
inline constexpr Field<std::int16_t> kApplId{0x70};
// Field ID for `maturity_year`.
inline constexpr Field<std::uint16_t> kMaturityYear{0x71};
// Field ID for `decay_start_date`.
inline constexpr Field<std::uint16_t> kDecayStartDate{0x72};
// Field ID for `leg_count`.
inline constexpr Field<std::uint16_t> kLegCount{0x73};
// Field ID for `leg_index`.
inline constexpr Field<std::uint16_t> kLegIndex{0x74};
// Field ID for `currency`.
inline constexpr Field<std::string_view> kCurrency{0x75};
// Field ID for `settl_currency`.
inline constexpr Field<std::string_view> kSettlCurrency{0x76};
// Field ID for `secsubtype`.
inline constexpr Field<std::string_view> kSecsubtype{0x77};
// Field ID for `group`.
inline constexpr Field<std::string_view> kGroup{0x78};
// Field ID for `exchange`.
inline constexpr Field<std::string_view> kExchange{0x79};
// Field ID for `asset`.
inline constexpr Field<std::string_view> kAsset{0x7A};
// Field ID for `cfi`.
inline constexpr Field<std::string_view> kCfi{0x7B};
// Field ID for `security_type`.
inline constexpr Field<std::string_view> kSecurityType{0x7C};
// Field ID for `unit_of_measure`.
inline constexpr Field<std::string_view> kUnitOfMeasure{0x7D};
// Field ID for `underlying`.
inline constexpr Field<std::string_view> kUnderlying{0x7E};
// Field ID for `strike_price_currency`.
inline constexpr Field<std::string_view> kStrikePriceCurrency{0x7F};
// Field ID for `leg_raw_symbol`.
inline constexpr Field<std::string_view> kLegRawSymbol{0x80};
// Field ID for `main_fraction`.
inline constexpr Field<std::uint8_t> kMainFraction{0x81};
// Field ID for `price_display_format`.
inline constexpr Field<std::uint8_t> kPriceDisplayFormat{0x82};
// Field ID for `sub_fraction`.
inline constexpr Field<std::uint8_t> kSubFraction{0x83};
// Field ID for `underlying_product`.
inline constexpr Field<std::uint8_t> kUnderlyingProduct{0x84};
// Field ID for `maturity_month`.
inline constexpr Field<std::uint8_t> kMaturityMonth{0x85};
// Field ID for `maturity_day`.
inline constexpr Field<std::uint8_t> kMaturityDay{0x86};
// Field ID for `maturity_week`.
inline constexpr Field<std::uint8_t> kMaturityWeek{0x87};
// Field ID for `user_defined_instrument`.
inline constexpr Field<UserDefinedInstrument> kUserDefinedInstrument{0x88};
// Field ID for `contract_multiplier_unit`.
inline constexpr Field<std::int8_t> kContractMultiplierUnit{0x89};
// Field ID for `flow_schedule_type`.
inline constexpr Field<std::int8_t> kFlowScheduleType{0x8A};
// Field ID for `tick_rule`.
inline constexpr Field<std::uint8_t> kTickRule{0x8B};
// Field ID for `leg_instrument_class`.
inline constexpr Field<InstrumentClass> kLegInstrumentClass{0x8C};
// Field ID for `leg_side`.
inline constexpr Field<Side> kLegSide{0x8D};
// Field ID for `trading_reference_price`.
inline constexpr Field<Decimal> kTradingReferencePrice{0x8E};
// Field ID for `trading_reference_date`.
inline constexpr Field<std::uint16_t> kTradingReferenceDate{0x8F};
// Field ID for `md_security_trading_status`.
inline constexpr Field<std::uint8_t> kMdSecurityTradingStatus{0x90};
// Field ID for `settl_price_type`.
inline constexpr Field<std::uint8_t> kSettlPriceType{0x91};
// Field ID for `auction_time`.
inline constexpr Field<UnixNanos> kAuctionTime{0x92};
// Field ID for `ssr_filling_price`.
inline constexpr Field<Decimal> kSsrFillingPrice{0x93};
// Field ID for `ind_match_price`.
inline constexpr Field<Decimal> kIndMatchPrice{0x94};
// Field ID for `upper_collar`.
inline constexpr Field<Decimal> kUpperCollar{0x95};
// Field ID for `lower_collar`.
inline constexpr Field<Decimal> kLowerCollar{0x96};
// Field ID for `market_imbalance_qty`.
inline constexpr Field<std::uint32_t> kMarketImbalanceQty{0x97};
// Field ID for `unpaired_qty`.
inline constexpr Field<std::uint32_t> kUnpairedQty{0x98};
// Field ID for `auction_status`.
inline constexpr Field<std::uint8_t> kAuctionStatus{0x99};
// Field ID for `freeze_status`.
inline constexpr Field<std::uint8_t> kFreezeStatus{0x9A};
// Field ID for `num_extensions`.
inline constexpr Field<std::uint8_t> kNumExtensions{0x9B};
// Field ID for `unpaired_side`.
inline constexpr Field<Side> kUnpairedSide{0x9C};
// Field ID for `significant_imbalance`.
inline constexpr Field<char> kSignificantImbalance{0x9D};
// Field ID for `trade_id`.
inline constexpr Field<std::uint32_t> kTradeId{0x9E};
// Field ID for `ref_date`.
inline constexpr Field<UnixDays> kRefDate{0x9F};
// Field ID for `length_v1`.
inline constexpr Field<std::uint8_t> kLengthV1{0x01};
// Field ID for `rtype_v1`.
inline constexpr Field<std::uint8_t> kRtypeV1{0x02};
// Field ID for `instrument_id_v1`.
inline constexpr Field<std::uint32_t> kInstrumentIdV1{0x04};
// Field ID for `raw_instrument_id_v1`.
inline constexpr Field<std::uint32_t> kRawInstrumentIdV1{0x32};
// Field ID for `channel_id_v1`.
inline constexpr Field<std::uint16_t> kChannelIdV1{0x1B};
// Field ID for `quantity_v1`.
inline constexpr Field<std::int32_t> kQuantityV1{0x3E};
// Field ID for `inst_attrib_value_v1`.
inline constexpr Field<std::int32_t> kInstAttribValueV1{0x5E};

// Calls `f` with each field constant above.
template <typename F>
void ForEachField(F&& f) {
  f(kLength);
  f(kRtype);
  f(kPublisherId);
  f(kInstrumentId);
  f(kTsEvent);
  f(kPrice);
  f(kSize);
  f(kAction);
  f(kSide);
  f(kFlags);
  f(kDepth);
  f(kTsRecv);
  f(kTsInDelta);
  f(kSequence);
  f(kOrderId);
  f(kTradeCondition);
  f(kChannelId);
  f(kBidPx);
  f(kAskPx);
  f(kBidSz);
  f(kAskSz);
  f(kBidCt);
  f(kAskCt);
  f(kBidPb);
  f(kAskPb);
  f(kOpen);
  f(kHigh);
  f(kLow);
  f(kClose);
  f(kVolume);
  f(kStatusAction);
  f(kReason);
  f(kTradingEvent);
  f(kIsTrading);
  f(kIsQuoting);
  f(kIsShortSellRestricted);
  f(kRawSymbol);
  f(kMinPriceIncrement);
  f(kDisplayFactor);
  f(kRawInstrumentId);
  f(kMinLotSizeRoundLot);
  f(kSecurityUpdateAction);
  f(kInstrumentClass);
  f(kMatchAlgorithm);
  f(kRefPrice);
  f(kAuctInterestClrPrice);
  f(kContBookClrPrice);
  f(kTotalImbalanceQty);
  f(kPairedQty);
  f(kAuctionType);
  f(kTsRef);
  f(kQuantity);
  f(kStatType);
  f(kUpdateAction);
  f(kStatFlags);
  f(kSubscriptionId);
  f(kSchema);
  f(kErr);
  f(kErrorCode);
  f(kIsLast);
  f(kMsg);
  f(kSystemCode);
  f(kStypeIn);
  f(kStypeOut);
  f(kStypeInSymbol);
  f(kStypeOutSymbol);
  f(kStartTs);
  f(kEndTs);
  f(kTsOut);
  f(kHd);
  f(kLevels1);
  f(kLevels10);
  f(kConsolidatedLevels1);
  f(kExpiration);
  f(kActivation);
  f(kHighLimitPrice);
  f(kLowLimitPrice);
  f(kMaxPriceVariation);
  f(kUnitOfMeasureQty);
  f(kMinPriceIncrementAmount);
  f(kPriceRatio);
  f(kStrikePrice);
  f(kLegPrice);
  f(kLegDelta);
  f(kInstAttribValue);
  f(kUnderlyingId);
  f(kMarketDepthImplied);
  f(kMarketDepth);
  f(kMarketSegmentId);
  f(kMaxTradeVol);
  f(kMinLotSize);
  f(kMinLotSizeBlock);
  f(kMinTradeVol);
  f(kContractMultiplier);
  f(kDecayQuantity);
  f(kOriginalContractSize);
  f(kLegInstrumentId);
  f(kLegRatioPriceNumerator);
  f(kLegRatioPriceDenominator);
  f(kLegRatioQtyNumerator);
  f(kLegRatioQtyDenominator);
  f(kLegUnderlyingId);
  f(kApplId);
  f(kMaturityYear);
  f(kDecayStartDate);
  f(kLegCount);
  f(kLegIndex);
  f(kCurrency);
  f(kSettlCurrency);
  f(kSecsubtype);
  f(kGroup);
  f(kExchange);
  f(kAsset);
  f(kCfi);
  f(kSecurityType);
  f(kUnitOfMeasure);
  f(kUnderlying);
  f(kStrikePriceCurrency);
  f(kLegRawSymbol);
  f(kMainFraction);
  f(kPriceDisplayFormat);
  f(kSubFraction);
  f(kUnderlyingProduct);
  f(kMaturityMonth);
  f(kMaturityDay);
  f(kMaturityWeek);
  f(kUserDefinedInstrument);
  f(kContractMultiplierUnit);
  f(kFlowScheduleType);
  f(kTickRule);
  f(kLegInstrumentClass);
  f(kLegSide);
  f(kTradingReferencePrice);
  f(kTradingReferenceDate);
  f(kMdSecurityTradingStatus);
  f(kSettlPriceType);
  f(kAuctionTime);
  f(kSsrFillingPrice);
  f(kIndMatchPrice);
  f(kUpperCollar);
  f(kLowerCollar);
  f(kMarketImbalanceQty);
  f(kUnpairedQty);
  f(kAuctionStatus);
  f(kFreezeStatus);
  f(kNumExtensions);
  f(kUnpairedSide);
  f(kSignificantImbalance);
  f(kTradeId);
  f(kRefDate);
  f(kLengthV1);
  f(kRtypeV1);
  f(kInstrumentIdV1);
  f(kRawInstrumentIdV1);
  f(kChannelIdV1);
  f(kQuantityV1);
  f(kInstAttribValueV1);
}
}  // namespace fields
}  // namespace databento::v4
