#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>

namespace databento {
// A trading execution venue.
enum class Venue : std::uint16_t {
  // CME Globex
  Glbx = 1,
  // Nasdaq - All Markets
  Xnas = 2,
  // Nasdaq Texas
  Xbos = 3,
  // Nasdaq PSX
  Xpsx = 4,
  // Cboe BZX U.S. Equities Exchange
  Bats = 5,
  // Cboe BYX U.S. Equities Exchange
  Baty = 6,
  // Cboe EDGA U.S. Equities Exchange
  Edga = 7,
  // Cboe EDGX U.S. Equities Exchange
  Edgx = 8,
  // New York Stock Exchange, Inc.
  Xnys = 9,
  // NYSE National, Inc.
  Xcis = 10,
  // NYSE American
  Xase = 11,
  // NYSE Arca
  Arcx = 12,
  // NYSE Texas, Inc.
  Xchi = 13,
  // Investors Exchange
  Iexg = 14,
  // FINRA/Nasdaq TRF Carteret
  Finn = 15,
  // FINRA/Nasdaq TRF Chicago
  Finc = 16,
  // FINRA/NYSE TRF
  Finy = 17,
  // MEMX LLC Equities
  Memx = 18,
  // MIAX Pearl Equities
  Eprl = 19,
  // NYSE American Options
  Amxo = 20,
  // BOX Options
  Xbox = 21,
  // Cboe Options
  Xcbo = 22,
  // MIAX Emerald
  Emld = 23,
  // Cboe EDGX Options
  Edgo = 24,
  // Nasdaq GEMX
  Gmni = 25,
  // Nasdaq ISE
  Xisx = 26,
  // Nasdaq MRX
  Mcry = 27,
  // MIAX Options
  Xmio = 28,
  // NYSE Arca Options
  Arco = 29,
  // Options Price Reporting Authority
  Opra = 30,
  // MIAX Pearl
  Mprl = 31,
  // Nasdaq Options
  Xndq = 32,
  // Nasdaq Texas Options
  Xbxo = 33,
  // Cboe C2 Options
  C2Ox = 34,
  // Nasdaq PHLX
  Xphl = 35,
  // Cboe BZX Options
  Bato = 36,
  // MEMX Options
  Mxop = 37,
  // ICE Europe Commodities
  Ifeu = 38,
  // ICE Endex
  Ndex = 39,
  // Databento US Equities - Consolidated
  Dbeq = 40,
  // MIAX Sapphire
  Sphr = 41,
  // Long-Term Stock Exchange, Inc.
  Ltse = 42,
  // Off-Exchange Transactions - Listed Instruments
  Xoff = 43,
  // IntelligentCross ASPEN Intelligent Bid/Offer
  Aspn = 44,
  // IntelligentCross ASPEN Maker/Taker
  Asmt = 45,
  // IntelligentCross ASPEN Inverted
  Aspi = 46,
  // Databento US Equities - Consolidated
  Equs = 47,
  // ICE Futures US
  Ifus = 48,
  // ICE Europe Financials
  Ifll = 49,
  // Eurex Exchange
  Xeur = 50,
  // European Energy Exchange
  Xeee = 51,
  // Cboe Futures Exchange
  Xcbf = 52,
  // Blue Ocean ATS
  Ocea = 53,
  // MX2 Options
  Mxto = 54,
  // IEX Options LLC
  Iexo = 55,
  // Cboe Global Indices Feed
  Main = 56,
  // Texas Stock Exchange, LLC
  Txse = 57,
  // 24X National Exchange, LLC
  _24Eq = 58,
  // Consolidated Tape Association (Unreleased)
  Cta = 59,
  // Unlisted Trading Privileges (Unreleased)
  Utp = 60,
  // FINRA Alternative Display Facility
  Xadf = 61,
  // CGIF Morgan Stanley Capital International
  Msci = 62,
  // CGIF FTSE Russell
  Ftse = 63,
  // CGIF Intraday Net Asset Values
  Inav = 64,
  // CGIF Morningstar
  Mstar = 65,
  // CGIF Cryptocurrency
  Cccy = 66,
  // CGIF Cboe Global Indices
  Cgi = 67,
  // CGIF Definitions
  Cdef = 68,
  // Tokyo Stock Exchange (Unreleased)
  Xtks = 69,
  // Tokyo Commodity Exchange (Unreleased)
  Xtkt = 70,
  // Osaka Exchange (Unreleased)
  Xose = 71,
  // Databento Core Indices
  Dbix = 72,
  // Hong Kong Exchanges and Clearing (Unreleased)
  Xhkg = 73,
  // Hong Kong Futures Exchange (Unreleased)
  Xhkf = 74,
  // London Stock Exchange (Unreleased)
  Xlon = 75,
  // FMX Futures Exchange (Unreleased)
  Fmxx = 76,
  // Australian Securities Exchange (Unreleased)
  Xasx = 77,
  // ASX 24 (Unreleased)
  Xsfe = 78,
};

// A source of data.
enum class Dataset : std::uint16_t {
  // CME MDP 3.0 Market Data
  GlbxMdp3 = 1,
  // Nasdaq TotalView-ITCH
  XnasItch = 2,
  // Nasdaq Texas TotalView-ITCH
  XbosItch = 3,
  // Nasdaq PSX TotalView-ITCH
  XpsxItch = 4,
  // Cboe BZX Depth
  BatsPitch = 5,
  // Cboe BYX Depth
  BatyPitch = 6,
  // Cboe EDGA Depth
  EdgaPitch = 7,
  // Cboe EDGX Depth
  EdgxPitch = 8,
  // NYSE Integrated
  XnysPillar = 9,
  // NYSE National Integrated
  XcisPillar = 10,
  // NYSE American Integrated
  XasePillar = 11,
  // NYSE Texas Integrated
  XchiPillar = 12,
  // NYSE National BBO
  XcisBbo = 13,
  // NYSE National Trades
  XcisTrades = 14,
  // MEMX MEMOIR Depth
  MemxMemoir = 15,
  // MIAX Pearl Depth
  EprlDom = 16,
  // FINRA/Nasdaq TRF (Deprecated)
  FinnNls = 17,
  // FINRA/NYSE TRF (Deprecated)
  FinyTrades = 18,
  // OPRA Binary
  OpraPillar = 19,
  // Databento US Equities Basic
  DbeqBasic = 20,
  // NYSE Arca Integrated
  ArcxPillar = 21,
  // IEX TOPS
  IexgTops = 22,
  // Databento US Equities Plus
  EqusPlus = 23,
  // NYSE BBO
  XnysBbo = 24,
  // NYSE Trades
  XnysTrades = 25,
  // Nasdaq QBBO
  XnasQbbo = 26,
  // Nasdaq NLS
  XnasNls = 27,
  // ICE Europe Commodities iMpact
  IfeuImpact = 28,
  // ICE Endex iMpact
  NdexImpact = 29,
  // Databento US Equities (All Feeds)
  EqusAll = 30,
  // Nasdaq Basic (NLS and QBBO)
  XnasBasic = 31,
  // Databento US Equities Summary
  EqusSummary = 32,
  // NYSE National Trades and BBO
  XcisTradesbbo = 33,
  // NYSE Trades and BBO
  XnysTradesbbo = 34,
  // Databento US Equities Mini
  EqusMini = 35,
  // ICE Futures US iMpact
  IfusImpact = 36,
  // ICE Europe Financials iMpact
  IfllImpact = 37,
  // Eurex EOBI
  XeurEobi = 38,
  // European Energy Exchange EOBI
  XeeeEobi = 39,
  // CFE Depth
  XcbfPitch = 40,
  // Blue Ocean ATS MEMOIR Depth
  OceaMemoir = 41,
  // Cboe Titanium Cboe Global Indices Feed
  MainCgif = 42,
  // US Equities Security Information Processor (Unreleased)
  EqusSip = 43,
  // CGIF - Morgan Stanley Capital International
  MsciCgif = 44,
  // CGIF - FTSE Russell
  FtseCgif = 45,
  // CGIF - Intraday Net Asset Values
  InavCgif = 46,
  // CGIF - Morningstar
  MstarCgif = 47,
  // CGIF - Cryptocurrency
  CccyCgif = 48,
  // CGIF - Cboe Global Indices
  CgiCgif = 49,
  // Arrowhead FLEX (Unreleased)
  XtksFlex = 50,
  // JPX JGATE3.0-ITCH (Unreleased)
  XtktItch = 51,
  // JPX JGATE3.0-ITCH (Unreleased)
  XoseItch = 52,
  // Databento Core Indices
  DbixCore = 53,
  // HKEX Orion Securities Market (Unreleased)
  XhkgOmdc = 54,
  // HKEX Orion Derivatives Market (Unreleased)
  XhkfOmdd = 55,
  // LSE Group Ticker Plant (Unreleased)
  XlonGtp = 56,
  // FMX Futures Binary Market Data Protocol (Unreleased)
  FmxxBimp = 57,
  // ASX Trade ITCH (Unreleased)
  XasxItch = 58,
  // ASX 24 Market Data Protocol (Unreleased)
  XsfeMdp = 59,
};

// A specific Venue from a specific data source.
enum class Publisher : std::uint16_t {
  // CME Globex MDP 3.0
  GlbxMdp3Glbx = 1,
  // Nasdaq TotalView-ITCH
  XnasItchXnas = 2,
  // Nasdaq Texas TotalView-ITCH
  XbosItchXbos = 3,
  // Nasdaq PSX TotalView-ITCH
  XpsxItchXpsx = 4,
  // Cboe BZX Depth
  BatsPitchBats = 5,
  // Cboe BYX Depth
  BatyPitchBaty = 6,
  // Cboe EDGA Depth
  EdgaPitchEdga = 7,
  // Cboe EDGX Depth
  EdgxPitchEdgx = 8,
  // NYSE Integrated
  XnysPillarXnys = 9,
  // NYSE National Integrated
  XcisPillarXcis = 10,
  // NYSE American Integrated
  XasePillarXase = 11,
  // NYSE Texas Integrated
  XchiPillarXchi = 12,
  // NYSE National BBO
  XcisBboXcis = 13,
  // NYSE National Trades
  XcisTradesXcis = 14,
  // MEMX MEMOIR Depth
  MemxMemoirMemx = 15,
  // MIAX Pearl Depth
  EprlDomEprl = 16,
  // FINRA/Nasdaq TRF Carteret
  XnasNlsFinn = 17,
  // FINRA/Nasdaq TRF Chicago
  XnasNlsFinc = 18,
  // FINRA/NYSE TRF
  XnysTradesFiny = 19,
  // OPRA - NYSE American Options
  OpraPillarAmxo = 20,
  // OPRA - BOX Options
  OpraPillarXbox = 21,
  // OPRA - Cboe Options
  OpraPillarXcbo = 22,
  // OPRA - MIAX Emerald
  OpraPillarEmld = 23,
  // OPRA - Cboe EDGX Options
  OpraPillarEdgo = 24,
  // OPRA - Nasdaq GEMX
  OpraPillarGmni = 25,
  // OPRA - Nasdaq ISE
  OpraPillarXisx = 26,
  // OPRA - Nasdaq MRX
  OpraPillarMcry = 27,
  // OPRA - MIAX Options
  OpraPillarXmio = 28,
  // OPRA - NYSE Arca Options
  OpraPillarArco = 29,
  // OPRA - Options Price Reporting Authority
  OpraPillarOpra = 30,
  // OPRA - MIAX Pearl
  OpraPillarMprl = 31,
  // OPRA - Nasdaq Options
  OpraPillarXndq = 32,
  // OPRA - Nasdaq Texas Options
  OpraPillarXbxo = 33,
  // OPRA - Cboe C2 Options
  OpraPillarC2Ox = 34,
  // OPRA - Nasdaq PHLX
  OpraPillarXphl = 35,
  // OPRA - Cboe BZX Options
  OpraPillarBato = 36,
  // OPRA - MEMX Options
  OpraPillarMxop = 37,
  // IEX TOPS
  IexgTopsIexg = 38,
  // DBEQ Basic - NYSE Texas
  DbeqBasicXchi = 39,
  // DBEQ Basic - NYSE National
  DbeqBasicXcis = 40,
  // DBEQ Basic - IEX
  DbeqBasicIexg = 41,
  // DBEQ Basic - MIAX Pearl
  DbeqBasicEprl = 42,
  // NYSE Arca Integrated
  ArcxPillarArcx = 43,
  // NYSE BBO
  XnysBboXnys = 44,
  // NYSE Trades
  XnysTradesXnys = 45,
  // Nasdaq QBBO
  XnasQbboXnas = 46,
  // Nasdaq NLS
  XnasNlsXnas = 47,
  // Databento US Equities Plus - NYSE Texas
  EqusPlusXchi = 48,
  // Databento US Equities Plus - NYSE National
  EqusPlusXcis = 49,
  // Databento US Equities Plus - IEX
  EqusPlusIexg = 50,
  // Databento US Equities Plus - MIAX Pearl
  EqusPlusEprl = 51,
  // Databento US Equities Plus - Nasdaq
  EqusPlusXnas = 52,
  // Databento US Equities Plus - NYSE
  EqusPlusXnys = 53,
  // Databento US Equities Plus - FINRA/Nasdaq TRF Carteret
  EqusPlusFinn = 54,
  // Databento US Equities Plus - FINRA/NYSE TRF
  EqusPlusFiny = 55,
  // Databento US Equities Plus - FINRA/Nasdaq TRF Chicago
  EqusPlusFinc = 56,
  // ICE Europe Commodities
  IfeuImpactIfeu = 57,
  // ICE Endex
  NdexImpactNdex = 58,
  // Databento US Equities Basic - Consolidated
  DbeqBasicDbeq = 59,
  // EQUS Plus - Consolidated
  EqusPlusEqus = 60,
  // OPRA - MIAX Sapphire
  OpraPillarSphr = 61,
  // Databento US Equities (All Feeds) - NYSE Texas
  EqusAllXchi = 62,
  // Databento US Equities (All Feeds) - NYSE National
  EqusAllXcis = 63,
  // Databento US Equities (All Feeds) - IEX
  EqusAllIexg = 64,
  // Databento US Equities (All Feeds) - MIAX Pearl
  EqusAllEprl = 65,
  // Databento US Equities (All Feeds) - Nasdaq
  EqusAllXnas = 66,
  // Databento US Equities (All Feeds) - NYSE
  EqusAllXnys = 67,
  // Databento US Equities (All Feeds) - FINRA/Nasdaq TRF Carteret
  EqusAllFinn = 68,
  // Databento US Equities (All Feeds) - FINRA/NYSE TRF
  EqusAllFiny = 69,
  // Databento US Equities (All Feeds) - FINRA/Nasdaq TRF Chicago
  EqusAllFinc = 70,
  // Databento US Equities (All Feeds) - Cboe BZX
  EqusAllBats = 71,
  // Databento US Equities (All Feeds) - Cboe BYX
  EqusAllBaty = 72,
  // Databento US Equities (All Feeds) - Cboe EDGA
  EqusAllEdga = 73,
  // Databento US Equities (All Feeds) - Cboe EDGX
  EqusAllEdgx = 74,
  // Databento US Equities (All Feeds) - Nasdaq Texas
  EqusAllXbos = 75,
  // Databento US Equities (All Feeds) - Nasdaq PSX
  EqusAllXpsx = 76,
  // Databento US Equities (All Feeds) - MEMX
  EqusAllMemx = 77,
  // Databento US Equities (All Feeds) - NYSE American
  EqusAllXase = 78,
  // Databento US Equities (All Feeds) - NYSE Arca
  EqusAllArcx = 79,
  // Databento US Equities (All Feeds) - Long-Term Stock Exchange
  EqusAllLtse = 80,
  // Nasdaq Basic - Nasdaq
  XnasBasicXnas = 81,
  // Nasdaq Basic - FINRA/Nasdaq TRF Carteret
  XnasBasicFinn = 82,
  // Nasdaq Basic - FINRA/Nasdaq TRF Chicago
  XnasBasicFinc = 83,
  // ICE Europe - Off-Market Trades
  IfeuImpactXoff = 84,
  // ICE Endex - Off-Market Trades
  NdexImpactXoff = 85,
  // Nasdaq NLS - Nasdaq Texas
  XnasNlsXbos = 86,
  // Nasdaq NLS - Nasdaq PSX
  XnasNlsXpsx = 87,
  // Nasdaq Basic - Nasdaq Texas
  XnasBasicXbos = 88,
  // Nasdaq Basic - Nasdaq PSX
  XnasBasicXpsx = 89,
  // Databento US Equities Summary
  EqusSummaryEqus = 90,
  // NYSE National Trades and BBO
  XcisTradesbboXcis = 91,
  // NYSE Trades and BBO
  XnysTradesbboXnys = 92,
  // Nasdaq Basic - Consolidated
  XnasBasicEqus = 93,
  // Databento US Equities (All Feeds) - Consolidated
  EqusAllEqus = 94,
  // Databento US Equities Mini
  EqusMiniEqus = 95,
  // NYSE Trades - Consolidated
  XnysTradesEqus = 96,
  // ICE Futures US
  IfusImpactIfus = 97,
  // ICE Futures US - Off-Market Trades
  IfusImpactXoff = 98,
  // ICE Europe Financials
  IfllImpactIfll = 99,
  // ICE Europe Financials - Off-Market Trades
  IfllImpactXoff = 100,
  // Eurex EOBI
  XeurEobiXeur = 101,
  // European Energy Exchange EOBI
  XeeeEobiXeee = 102,
  // Eurex EOBI - Off-Market Trades
  XeurEobiXoff = 103,
  // European Energy Exchange EOBI - Off-Market Trades
  XeeeEobiXoff = 104,
  // Cboe Futures Exchange (CFE)
  XcbfPitchXcbf = 105,
  // Cboe Futures Exchange (CFE) - Off-Market Trades
  XcbfPitchXoff = 106,
  // Blue Ocean ATS MEMOIR
  OceaMemoirOcea = 107,
  // OPRA - MEMX MX2 Options
  OpraPillarMxto = 108,
  // OPRA - IEX Options LLC
  OpraPillarIexo = 109,
  // Cboe Global Indices Feed
  MainCgifMain = 110,
  // US Equities SIP - NYSE American (Unreleased)
  EqusSipXase = 111,
  // US Equities SIP - Nasdaq Texas (Unreleased)
  EqusSipXbos = 112,
  // US Equities SIP - NYSE National (Unreleased)
  EqusSipXcis = 113,
  // US Equities SIP - Texas Stock Exchange (Unreleased)
  EqusSipTxse = 114,
  // US Equities SIP - 24X National Exchange (Unreleased)
  EqusSip24Eq = 115,
  // US Equities SIP - MIAX Pearl (Unreleased)
  EqusSipEprl = 116,
  // US Equities SIP - Nasdaq ISE (Unreleased)
  EqusSipXisx = 117,
  // US Equities SIP - Cboe EDGA (Unreleased)
  EqusSipEdga = 118,
  // US Equities SIP - Cboe EDGX (Unreleased)
  EqusSipEdgx = 119,
  // US Equities SIP - Long-Term Stock Exchange (Unreleased)
  EqusSipLtse = 120,
  // US Equities SIP - NYSE Texas (Unreleased)
  EqusSipXchi = 121,
  // US Equities SIP - NYSE (Unreleased)
  EqusSipXnys = 122,
  // US Equities SIP - NYSE Arca (Unreleased)
  EqusSipArcx = 123,
  // US Equities SIP - Nasdaq (Unreleased)
  EqusSipXnas = 124,
  // US Equities SIP - MEMX (Unreleased)
  EqusSipMemx = 125,
  // US Equities SIP - IEX (Unreleased)
  EqusSipIexg = 126,
  // US Equities SIP - Nasdaq PSX (Unreleased)
  EqusSipXpsx = 127,
  // US Equities SIP - Cboe BYX (Unreleased)
  EqusSipBaty = 128,
  // US Equities SIP - Cboe BZX (Unreleased)
  EqusSipBats = 129,
  // US Equities SIP - FINRA/Nasdaq TRF Carteret (Unreleased)
  EqusSipFinn = 130,
  // US Equities SIP - FINRA/NYSE TRF (Unreleased)
  EqusSipFiny = 131,
  // US Equities SIP - FINRA/Nasdaq TRF Chicago (Unreleased)
  EqusSipFinc = 132,
  // US Equities SIP - FINRA Alternative Display Facility (Unreleased)
  EqusSipXadf = 133,
  // US Equities SIP - CTA (Unreleased)
  EqusSipCta = 134,
  // US Equities SIP - UTP (Unreleased)
  EqusSipUtp = 135,
  // CGIF - Morgan Stanley Capital International
  MsciCgifMsci = 136,
  // CGIF - FTSE Russell
  FtseCgifFtse = 137,
  // CGIF - Intraday Net Asset Values
  InavCgifInav = 138,
  // CGIF - Morningstar
  MstarCgifMstar = 139,
  // CGIF - Cryptocurrency
  CccyCgifCccy = 140,
  // CGIF - Cboe Global Indices
  CgiCgifCgi = 141,
  // CGIF - Definitions
  MainCgifCdef = 142,
  // JPX - Tokyo Stock Exchange (Unreleased)
  XtksFlexXtks = 143,
  // JPX - Tokyo Commodity Exchange (Unreleased)
  XtktItchXtkt = 144,
  // JPX - Osaka Exchange (Unreleased)
  XoseItchXose = 145,
  // CGIF - Main Feed
  DbixCoreMain = 146,
  // CGIF - Morgan Stanley Capital International
  DbixCoreMsci = 147,
  // CGIF - FTSE Russell
  DbixCoreFtse = 148,
  // CGIF - Intraday Net Asset Values
  DbixCoreInav = 149,
  // CGIF - Morningstar
  DbixCoreMstar = 150,
  // CGIF - Cryptocurrency
  DbixCoreCccy = 151,
  // CGIF - Cboe Global Indices
  DbixCoreCgi = 152,
  // CGIF - Definitions
  DbixCoreCdef = 153,
  // HKEX - Hong Kong Securities Exchange (Unreleased)
  XhkgOmdcXhkg = 154,
  // HKEX - Hong Kong Futures Exchange (Unreleased)
  XhkfOmddXhkf = 155,
  // HKEX - Hong Kong Securities Exchange - Off-Market Trades (Unreleased)
  XhkgOmdcXoff = 156,
  // HKEX - Hong Kong Futures Exchange - Off-Market Trades (Unreleased)
  XhkfOmddXoff = 157,
  // LSE - London Stock Exchange (Unreleased)
  XlonGtpXlon = 158,
  // FMX Futures Exchange (Unreleased)
  FmxxBimpFmxx = 159,
  // FMX Futures Exchange - Off-Market Trades (Unreleased)
  FmxxBimpXoff = 160,
  // ASX - Australian Securities Exchange (Unreleased)
  XasxItchXasx = 161,
  // ASX - ASX 24 (Unreleased)
  XsfeMdpXsfe = 162,
};

// Get a Publisher's Venue.
Venue PublisherVenue(Publisher publisher);

// Get a Publisher's Dataset.
Dataset PublisherDataset(Publisher publisher);

template <typename T>
T FromString(const std::string& str);
const char* ToString(Venue venue);
std::ostream& operator<<(std::ostream& out, Venue venue);
template <>
Venue FromString(const std::string& str);

const char* ToString(Dataset dataset);
std::ostream& operator<<(std::ostream& out, Dataset dataset);
template <>
Dataset FromString(const std::string& str);

const char* ToString(Publisher publisher);
std::ostream& operator<<(std::ostream& out, Publisher publisher);
template <>
Publisher FromString(const std::string& str);
}  // namespace databento
