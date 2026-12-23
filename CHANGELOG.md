# Changelog

## 0.73.0 - Upcoming

### Enhancements
- Added `TradingEvent` variant `ReferencePriceFixing`
- Added automatic reconnection to `LiveThreaded`
  - Changed `LiveThreaded` to reconnect with a backoff and resubscribe when the
    exception callback returns `ExceptionAction::Restart`. Calling `Reconnect()` and
    `Resubscribe()` in the exception callback is no longer necessary
- Added `metadata` to `TimeoutConf` for how long `LiveBlocking::Start()` and
  `LiveThreaded` wait for the session metadata

### Bug fixes
- Fixed data races between `LiveThreaded` subscription methods called from another
  thread and reconnecting from the exception callback
- Fixed `Record::Get()` and `Record::GetIf()` reading past a record shorter than the
  requested type, such as a DBN version 1 definition. `Get()` now throws and `GetIf()`
  aborts, matching `RecordRef::try_get()` and `RecordRef::get()` in Rust
- Fixed a use after free when moving a started `LiveBlocking` client with Zstd
  compression
- Fixed `Resubscribe()` replaying subscriptions and unsubscriptions out of order when
  retried after a failure. It no longer overwrites `sent_at`

## 0.72.0 - 2026-12-22

### Enhancements
- Added support for DBN version 4
  - Added `v4::Historical`, `v4::LiveBlocking`, `v4::LiveThreaded`, `v4::DbnStore`,
    `v4::DbnDecoder`, and `v4::DbnEncoder`
  - Added `v4::Record` and `v4::StreamLayout` for accessing record fields through the
    stream's layout
  - Added `intervals` and `layout` to `Metadata`
  - Added `DbnStore::UseSymbolMap()`, which maintains a `TsSymbolMap` while reading
    records, including each record group's symbology
  - Added nanosecond-resolution intervals to `TsSymbolMap` for intraday symbology, with
    `UnixNanos` overloads of `Get()`, `At()`, and `Insert()`
  - Added `UnixDays` alias and `kUndefDate` constant
- Upgraded libdbn_c version to 0.79.0

### Breaking changes
- Changed `TsSymbolMap::Store` to map each instrument ID to its `SymbolIntervals`.
  `Size()` now returns the number of intervals
- Replaced `Find()` in `TsSymbolMap` and `PitSymbolMap` with `Get()`, which returns a
  `std::optional<std::string_view>`
- Widened instrument IDs in `TsSymbolMap` and `PitSymbolMap` to `std::uint64_t` for DBN
  version 4

### Bug fixes
- Fixed `Historical::TimeseriesGetRange()` silently truncating responses over 100 MB
  and responses whose connection dropped mid-body. A failed read now throws
  `HttpRequestError`
- Fixed `Historical::BatchDownload()` skipping checksum verification of a previously
  downloaded file with the expected size
- Fixed resuming a partially downloaded batch file when the response to the range
  request is not `206 Partial Content`. The file is now restarted from the first
  byte instead of the full response being appended to the partial file
- Fixed `LiveThreaded` calling `std::terminate` when the exception callback throws. The
  client now logs the exception and stops as if the callback returned `Stop`
- Fixed `LiveThreaded::BlockForStop()` never returning when starting the session fails
- Fixed a busy loop when the gateway closes the connection during authentication
- Fixed Zstd-compressed live sessions holding decoded records until the gateway sent
  more data

## 0.71.0 - 2026-12-15

### Enhancements
- Added off-exchange publishers for HKEX
- Upgraded libdbn_c version to 0.78.0
- Upgraded default cpp-httplib version to 0.70.0
- Upgraded default date version to 3.0.6

### Bug fixes
- Fixed `LiveBlocking` and `LiveThreaded` not logging gateway `ErrorMsg` and `SystemMsg`
  records as added in 0.58.0. Heartbeats log at debug level, slow reader warnings at
  warning level, and errors at error level
- Fixed `DbnEncoder::EncodeRecord()` reading past a record struct whose header length
  is longer than the struct, e.g. a copy of a record with `ts_out`
- Fixed a hang when decoding Zstd-compressed DBN input that ends before the DBN
  prefix

## 0.70.0 - 2026-11-24

### Enhancements
- Added new venues, datasets, and publishers for HKEX
- Upgraded default cpp-httplib version to 0.66.0

### Bug fixes
- Fixed formatting of ISO 8601 dates and timestamps, pretty prices, and live
  subscription and authentication requests when the global C++ locale groups
  thousands

## 0.69.1 - 2026-11-03

### Enhancements
- Upgraded default cpp-httplib version to 0.63.0

### Bug fixes
- Fixed the prebuilt libdbn_c archive not being used with Red Hat and SUSE GCC, whose
  target triples omit `gnu`
- Fixed selecting the prebuilt libdbn_c archive by host architecture instead of the
  compiler's target, which picked the wrong archive for `-m32` and Clang cross builds

## 0.69.0 - 2026-10-27

### Enhancements
- Added `Tbbo` variant to `RType` for TBBO records in DBN version 4
- Added `Unsubscribe()` to `LiveBlocking` and `LiveThreaded` for removing symbols from
  a live session's subscriptions
- Added `Unsubscriptions()` to `LiveBlocking` and `LiveThreaded`
- Modified `Resubscribe()` to resubscribe only to active subscriptions
- Upgraded libdbn_c version to 0.73.0
- Upgraded default cpp-httplib version to 0.62.0

### Breaking changes
- Added `sent_at` field to `LiveSubscription`
- Removed the deprecated `Historical::BatchListJobsFull` methods. `BatchListJobs` no
  longer sends the `short` parameter now that the `batch.list_jobs` endpoint only returns
  the short response. Use `Historical::BatchGetJobDetails` to request the full details of
  a job

### Bug fixes
- Removed clang-format target creation when not the main project

## 0.68.1 - 2026-09-30

### Enhancements
- Optimized DBN decoding to decode records in batches through libdbn_c
- Upgraded libdbn_c version to 0.71.0
- Upgraded default cpp-httplib version to 0.57.1

## 0.68.0 - 2026-09-18

### Enhancements
- Added new venue, dataset, and publishers for Databento Core Indices
- Upgraded libdbn_c version to 0.70.0
- Upgraded default cpp-httplib version to 0.54.1

## 0.67.0 - 2026-09-01

### Enhancements
- Added `UnsubscribeAck` to the `SystemCode` enum for acknowledging unsubscribe requests
- Added support for building against cpp-httplib 0.52.0 and newer, which changed the
  underlying container of `httplib::Params` and `httplib::Headers`
- Removed the `httplib.h` include from the public headers, cutting about a third of the
  preprocessed size of `record.hpp`, `historical.hpp`, and `live.hpp`
- Upgraded libdbn_c version to 0.69.0
- Upgraded default cpp-httplib version to 0.53.1

### Bug fixes
- Fixed incorrect count in DBN metadata causing decoding to read into the start of
  records
- Fixed CMake error when the consuming project already defines a `zstd::libzstd`
  target (credit: @NuLL3rr0r)

## 0.66.0 - 2026-08-25

### Enhancements
- Added a dependency on libdbn_c, the C interface to the [DBN library](https://github.com/databento/dbn),
  which CMake downloads as a prebuilt library or can be built from source with Cargo
- Decoding DBN is now done via the C interface of the DBN library rather than a separate
  C++ implementation
- Added CMake configurations `DATABENTO_BUILD_DBN_FROM_SOURCE` for always building
  libdbn_c from source and `DATABENTO_DBN_SOURCE_DIR` for building it from a local DBN
  checkout
- Added an overload of `Historical::MetadataListFields` that accepts a
  `dataset` parameter. Without it, the returned fields are for the latest
  DBN encoding version, which may not match a specific dataset's schema
- Changed `LiveBlocking::Reconnect` to reuse its DBN decoder rather than
  rebuilding it, so the read buffer keeps the capacity it grew

### Breaking changes
- Changed `Historical::BatchListJobs` to request the new short response format of the
  `batch.list_jobs` endpoint and return `std::vector<BatchJobShort>`, which contains
  only the `id`, `state`, and `ts_received` fields for each job. Use
  `Historical::BatchGetJobDetails` to fetch the complete details of an individual job
- Removed `DbnDecoder::DecodeMetadataVersionAndSize`, `DbnDecoder::DecodeMetadataFields`,
  `DbnDecoder::DecodeRecordCompat`, and `DbnDecoder::NeedsUpgrade`, which the DBN library
  now handles

### Bug fixes
- Changed decoding DBN version 3 data with `VersionUpgradePolicy::UpgradeToV2` to throw a
  `DbnResponseError`, which the policy was already documented to do, instead of decoding
  the data as-is

### Deprecations
- Deprecated `Historical::BatchListJobsFull`, which returns the full job details like
  `BatchListJobs` did previously. The `batch.list_jobs` endpoint will stop returning
  full job details at a future date, at which point this method will be removed

## 0.65.0 - 2026-08-18

### Enhancements
- Added `SType` variants `ListingId`, `IssuerId`, and `SecurityId` for the
  reference data API

## 0.64.0 - 2026-08-11

### Breaking changes
- Changed `LiveBlocking` to throw a `LiveApiError` instead of an
  `InvalidArgumentError` when the gateway rejects authentication, so the reason is no
  longer mislabeled as an invalid `key` argument

### Bug fixes
- Fixed Live connect timeouts being reported as `Operation now in progress`, and
  added the gateway, port, and timeout to the error message
- Fixed a Live connect interrupted by a signal failing instead of continuing to
  wait for the connection
- Fixed only the first address being tried when a Live gateway hostname resolves to
  more than one

## 0.63.0 - 2026-08-04

### Enhancements
- Added `ReplayDataAgedOut` variant to `ErrorCode`
- Added new venues, datasets, and publishers for JPX
- Upgraded default date version to 3.0.5

## 0.62.1 - 2026-07-28

### Enhancements
- Upgraded default cpp-httplib version to 0.51.0

### Bug fixes
- Fixed `DbnEncoder::EncodeRecord` overload for `WithTsOut` failing to compile

## 0.62.0 - 2026-07-14

### Enhancements
- Changed `VersionUpgradePolicy` to be backed by `std::uint8_t` with explicit
  values starting at 1
- Added `HistoricalBuilder::SetHttpClientConfig` for customizing the underlying
  HTTP client

## 0.61.0 - 2026-07-07

### Enhancements
- Added new publisher values for Cboe Titanium Cboe Global Indices Feed
- Added `StatType` variants `MwcbLevel1`, `MwcbLevel2`, and `MwcbLevel3`
- Added `StatType` variants `AuctionCollarReferencePrice`, `AuctionCollarUpperPrice`,
  and `AuctionCollarLowerPrice`
- Upgraded default cpp-httplib version to 0.49.0

### Breaking changes
- Renamed the following Venue, Dataset, and Publisher:
    - `CGIF` to `MAIN`
    - `CGIF.TITANIUM` to `MAIN.CGIF`
    - `CGIF.TITANIUM.CGIF` to `MAIN.CGIF.MAIN`

## 0.60.0 - 2026-06-16

### Enhancements
- Added `MatchAlgorithm` variant `Allocation`

## 0.59.0 - 2026-06-02

### Enhancements
- Added `Historical::BatchGetJobDetails` for querying the details for a single batch job
- Added new venues, datasets, and publishers for US Equities Securities Information
  Processors

### Bug fixes
- Fixed `HistoricalBuilder::SetAddress` not working with HTTPS

## 0.58.0 - 2026-05-26

### Enhancements
- Added logging for gateway `ErrorMsg` and `SystemMsg` records in
  `LiveBlocking`. Suppress by raising the minimum level or by passing a
  `NullLogReceiver`
- Upgraded default cpp-httplib version to 0.46.0

## 0.57.0 - 2026-05-12

### Enhancements
- Added `Case()`, `DetailMessage()`, and `DocsUrl()` getters on `HttpResponseError`.
  These parse the JSON error envelope returned by the historical API and expose its
  fields directly
- Included the error `case` (when present) in the message returned by
  `HttpResponseError::what()`

### Breaking changes
- Removed `HttpResponseError::ResponseBody()`. The raw body is still embedded in the
  message returned by `what()`; use the new `Case()`, `DetailMessage()`, and `DocsUrl()`
  getters for structured access

## 0.56.0 - 2026-05-05

### Enhancements
- Added `Index` `InstrumentClass` variant
- Added `StatType` variants `IndicativeClosePrice` and `VenueSpecificPrice1`

## 0.55.0 - 2026-04-28

### Enhancements
- Improved `DbnDecoder` throughput on current-version data and `AsIs` workloads by
  caching whether the upgrade policy-version combination requires upgrading, skipping
  the per-record `DecodeRecordCompat` dispatch on the fast path
- Made `detail::Buffer` shifts explicit to avoid redundant moves during record decoding
- Added new publisher values for Cboe Titanium Cboe Global Indices Feed
- Added `Year` to `SplitDuration` enum for yearly historical batch job submissions
- Upgraded default cpp-httplib version to 0.43.1
- Upgraded default nlohmann/json version to 3.12.0

## 0.54.0 - 2026-04-21

### Enhancements
- Added new publisher values for OPRA MEMX MX2 Options and IEX Options

## 0.53.0 - 2026-04-08

### Enhancements
- Added `TryNextRecord` and `FillBuffer` to `LiveBlocking` for more fine-grained
  control around I/O
- Added `TimeoutConf` struct and `SetTimeoutConf()` builder method for configuring connect
  and auth timeouts on the Live client (defaults to 10s and 30s)
- Added `SessionId()` and `Timeouts()` getters to `LiveBlocking` and `LiveThreaded`

## 0.52.0 - 2026-03-31

### Enhancements
- Added client-side heartbeat timeout detection: `NextRecord` throws `HeartbeatTimeoutError`
  if no data is received for `heartbeat_interval` + 5 seconds (defaults to 35 seconds)
- Changed `SlowReaderBehavior::Skip` to send "skip" instead of "drop" to the gateway

### Breaking changes
- `NextRecord` now throws `LiveApiError` instead of `DbnResponseError` when the gateway
  closes the session. Code catching `DbnResponseError` for this case should be updated

## 0.51.0 - 2026-03-17

### Enhancements
- Added support for `progress` field in `BatchJob` response
- Added blocking (pull-based) `TimeseriesGetRange` overloads that return a `DbnStore`
  with `GetMetadata()` and `NextRecord()` methods, unifying the consumption pattern
  across historical, live, and file sources
- Generalized `DbnFileStore` into `DbnStore` which accepts any `IReadable` source.
  `DbnFileStore` is retained as a type alias for backwards compatibility
- Upgraded default `httplib` version to 0.37.2

## 0.50.0 - 2026-03-03

### Enhancements
- Added logic to set `code` when upgrading version 1 `ErrorMsg` to newer versions

## 0.49.0 - 2026-02-24

### Enhancements
- Added `SkippedRecordsAfterSlowReading` to the `ErrorCode` enum for gateway errors
  originating from slow client catch-up

## 0.48.0 - 2026-02-18

### Enhancements
- Added `SlowReaderBehavior` enum and `LiveBuilder::SetSlowReaderBehavior()` to configure
  gateway behavior when client falls behind
- Added `SlowReaderBehavior()` getter to `LiveBlocking` and `LiveThreaded`

### Bug fixes
- Added conversion for missing schemas for function `RTypeFromSchema`
- Added explicit optional construction in `json_helpers.hpp` (credit: Enrico Detoma)

## 0.47.0 - 2026-02-04

### Enhancements
- Added Zstd compression support to live clients which can be enabled with
  `LiveBuilder::SetCompression()`. It's disabled by default
- Added `Compression()` getter to `LiveBlocking` and `LiveThreaded`
- Upgraded default `httplib` version to 0.30.1

### Breaking changes
- Added an overload to the `ReadSome` method on `IReadable` for timeout support

## 0.46.1 - 2026-01-27

### Enhancements
- Added new publisher for Blue Ocean ATS (`OCEA_MEMOIR_OCEA`)

## 0.46.0 - 2026-01-20

### Enhancements
- Added new off-market publisher for Cboe Futures Exchange (`XCBF_PITCH_XOFF`)
- Added new `StatType` variants to be used by `XCBF.PITCH` dataset:
  - `UpperPriceLimit`
  - `LowerPriceLimit`
  - `BlockVolume`
  - `VenueSpecificVolume1`

## 0.45.0 - 2025-12-10

### Enhancements
- Added download retry, resumption, and checksum verification to
  `Historical::BatchDownload`
- Added new venue, dataset, and publisher for Cboe Futures Exchange (`XCBF.PITCH`)
- Upgraded default `httplib` version to 0.28.0

## 0.44.0 - 2025-11-18

### Enhancements
- Added logic to set `code` when upgrading version 1 `SystemMsg` to newer versions

### Bug fixes
- Added missing `<cstddef>` include to `constants.hpp` (credit: @ognian-)

## 0.43.0 - 2025-10-21

### Enhancements
- Made `Unset` a fully-supported variant of `SystemCode` and `ErrorCode`

### Breaking changes
- Removed `mode` parameter in `Historical::MetadataGetCost()`

## 0.42.0 - 2025-08-19

### Enhancements
- Added `EndOfInterval` variant to `SystemCode`

### Breaking changes
- Removed `bill_id` field from `BatchJob` struct

## 0.41.0 - 2025-08-12

### Enhancements
- Added static `Builder()` methods to the clients
- Improved debug logging in live clients
- Added `PUBLISHER_SPECIFIC` flag

### Breaking changes
- Removed unused `Received` variant from `JobState` enum

## 0.40.0 - 2025-07-29

### Enhancements
- Added `OhlcvEod` variant to `RType`
- Added documentation to more enums and record structs
- Aligned string representation of `RType` with Rust

### Breaking changes
- Switched to `std::byte` for most padding fields in record structs. These fields are
  now initialized by default
- Hidden padding fields now begin with `_`

### Bug fixes
- Added missing `IndexTs()` method to `v1::InstrumentDefMsg`, `v2::InstrumentDefMsg`,
  and `v1::SymbolMappingMsg`
- Fixed error in templated overload of `DbnDecoder::EncodeRecord()`
- Removed unused `Disk` and `S3` variants from `Delivery` enum

## 0.39.1 - 2025-07-22

### Bug fixes
- Fixed potential corrupted data in `DbnFileStore::Replay`

## 0.39.0 - 2025-07-15

### Breaking changes
- Renamed the following Venue, Dataset, and Publishers:
    - `XEER` to `XEEE`
    - `XEER.EOBI` to `XEEE.EOBI`
    - `XEER.EOBI.XEER` to `XEEE.EOBI.XEEE`
    - `XEER.EOBI.XOFF` to `XEEE.EOBI.XOFF`

### Bug fixes
- Fixed potential corrupted records when upgrading DBN versions in live clients
- Removed unused `Intraday` variant from `DatasetCondition` enum

## 0.38.2 - 2025-07-01

### Enhancements
- Added `LogPlatformInfo()` function which logs the client version, compiler, and
  operating system info to aid troubleshooting
- Added compiler and operating system info to the user agent to aid troubleshooting
- Standardized `client` info sent by live clients to match historical
- Added methods to the client builders to extend the user agents with a custom string

### Bug fixes
- Fixed missing implementation for `LiveBuilder::SetBufferSize()`
- Fixed checking of warnings from server in Historical API in `TimeseriesGetRange()` and
  `TimeseriesGetRangeToFile()`

## 0.38.1 - 2025-06-25

### Enhancements
- Added `range_by_schema` field to `DatasetRange` struct
- Changed historical `TimeseriesGetRange()` and `TimeseriesGetRangeToFile()` methods to
  use a `POST` request to allow for requesting supported maximum of 2000 symbols
- Added logging around `Historical::BatchDownload`
- Changed the following Venue, Publisher, and Dataset descriptions:
  - "ICE Futures Europe (Financials)" renamed to "ICE Europe Financials"
  - "ICE Futures Europe (Commodities)" renamed to "ICE Europe Commodities"

### Bug fixes
- Fixed handling of `null` `last_modified_date` in `MetadataGetDatasetCondition`
  response
- Fixed default `ShouldLog` implementation

## 0.38.0 - 2025-06-10

### Enhancements
- Made the buffer size used by the live clients when reading from the TCP socket
  configurable through the `LiveBuilder::SetBufferSize()` method
- Added log level prefix to `ConsoleLogReceiver` output
- Added `iomanip` compatibility: fill, precision, and width to `pretty::Px` (formerly
  `FixPx`)
- Added new `pretty::Ts` helper type for human-readable formatting of `UnixNanos`

### Breaking changes
- Live client instances can only be created through the `LiveBuilder` class
- Changed `HeartbeatInterval()` getters on `LiveBlocking` and `LiveThreaded` to return
  an `std::optional`
- Added new optional `ShouldLog` virtual method to `ILogReceiver` to
  filter the levels of log messages that will be sent to the receiver

### Deprecations
- Deprecated `FixPx` in favor of `pretty::Px` which has consistent naming with the API
  and the Python and Rust client libraries

### Bug fixes
- Ensure `CPPHTTPLIB_OPENSSL_SUPPORT` is defined at all locations where `cpp-httplib`
  is included

## 0.37.1 - 2025-06-03

### Bug fixes
- Fixed issue where not all data was processed in `Historical::TimeseriesGetRange()`
- Fixed issue with pointer arithmetic in `Buffer::Write()`
- Fixed issue where more data than necessary was copied in `Buffer::Shift()`

## 0.37.0 - 2025-06-03

### Breaking changes
- Changed the type of the `output_dir` parameter in ` HistoricalClient::BatchDownload()`
  to a `std::filesystem::path` and the return type to `std::filesystem::path`
- Changed the type of the `file_path` parameter in
  `HistoricalClient::TimeseriesGetRangeToFile()` to a `std::filesystem::path`
- Changed the type of the `file_path` parameter in the `DbnFileStore`, `InFileStream`,
  and `OutFileStream` constructors to a `std::filesystem::path`
- Made `stype_in` and `schema` optionals in `Metadata` to align with how
  `Metadata` is represented in other languages and removed the boolean
  `has_mixed_stype_in` and `has_mixed_schema` fields

### Bug fixes
- Fixed behavior where encoding metadata could lower the `version`

## 0.36.0 - 2025-05-27

This version marks the release of DBN version 3 (DBNv3), which is the new default.
API methods and `DbnDecoder` support decoding all versions of DBN, but now default to
upgrading data to version 3.

### Enhancements
- Added `UpgradeToV3` variant to `VersionUpgradePolicy` enum
- Version 1 and 2 structs can be converted to version 3 structs with templated `Upgrade`
  method
- Metadata will now always be encoded with a length divisible by 8 bytes for better
  alignment
- Added `is_last` field to live subscription requests which will be used to improve the
  handling of split subscription requests

### Breaking changes
- Release of DBN version 3:
  - Definition schema:
    - Updated `InstrumentDefMsg` with new `leg_` fields to support multi-leg strategy
      definitions.
    - Expanded `raw_instrument_id` to 64 bits to support more venues. Like other 64-bit
      integer fields, its value will now be quoted in JSON
    - Removed `trading_reference_date`, `trading_reference_price`, and
      `settl_price_type` fields which will be normalized in the statistics schema
    - Removed `md_security_trading_status` better served by the status schema
    - Updated `asset` to 11 bytes and `kAssetCstrLen` to match
  - Statistics schema:
    - Updated `StatMsg` has an expanded 64-bit `quantity` field. `kUndefStatQuantity`
      has been updated to match
    - The previous `StatMsg` has been moved to `v2::StatMsg` or `StatMsgV2`

### Bug fixes
- Fixed "Zstd error decompressing: Operation made no progress over multiple calls, due
  to output buffer being full" error with `TimeseriesGetRange`
- Fixed missing implementation of `HistoricalBuilder::SetLogReceiver`

## 0.35.1 - 2025-05-20

### Bug fixes
- Added missing `operator<<` and `ToString` implementations for `Cmbp1Msg`

## 0.35.0 - 2025-05-13

### Enhancements
- Added a `v3::StatMsg` record with an expanded 64-bit `quantity` field
- Added `kDbnVersion` constants to each version namespace: `v1`, `v2`, and `v3`
- Added `kUndefStatQuantity` constants to each version namespace
- Added new off-market publishers for Eurex, and European Energy Exchange (EEX)
- Increased live subscription symbol chunking size

## 0.34.2 - 2025-05-06

### Bug fixes
- Fixed potential for unaligned records in live and historical streaming requests

## 0.34.1 - 2025-04-29

### Enhancements
- Added `InstitutionalPrioritization` variant to `MatchingAlgorithm`

### Bug fixes
- Improved memory usage of historical streaming requests (`TimeseriesGetRange`)

## 0.34.0 - 2025-04-22

### Enhancements
- Added `SystemCode` and `ErrorCode` enums to indicate types of system and error
  messages
- Converting a `v1::SystemMsg` to a `v2::SystemMsg` now sets to `code` to the heartbeat
  value
- Introduced `kAssetCstrLen` constant containing the size of `asset` field in
  `InstrumentDefMsg`

### Breaking changes
- Increased the size of `asset` field in `v3::InstrumentDefMsg` from 7 to 11. The
  `v3::InstrumentDefMsg` message size remains 520 bytes.
- Set minimum CMake version to 3.24
- Changed type of `code` field in `SystemMsg` to `SystemCode`
- Changed type of `code` field in `ErrorMsg` to `ErrorCode`

### Bug fixes
- Changed `TriState` to a regular enum to handle unexpected values
- Fixed `ccache` support
- Changed to explicitly only support being built as a static library

## 0.33.0 - 2025-04-15

### Enhancements
- Added `id` field to `LiveSubscription` requests, which will be used for improved error
  messages
- Removed Windows-only `dirent` dependency

### Breaking changes
- Changed `DbnDecoder`, `FileStream`, `IReadable`, `IWritable` to work on `byte`s

## 0.32.1 - 2025-04-07

### Bug fixes
- Fixed CMake error when `zstdTargets.cmake` exists
- Reverted `vcpkg` baseline change

## 0.32.0 - 2025-04-02

### Enhancements
- Upgraded default date version to 3.0.3
- Updated `vcpkg` baseline

### Breaking changes
- Upgraded default cpp-httplib version to 0.20.0 which requires OpenSSL >= 3.0

## 0.31.0 - 2025-03-18

### Enhancements
- Added new venues, datasets, and publishers for ICE Futures US, ICE Europe Financials
  products, Eurex, and European Energy Exchange (EEX)

## 0.30.0 - 2025-02-11

### Enhancements
- Added `Resubscribe()` methods to `LiveBlocking` and `LiveThreaded` to make it easier
  to resume a live session after losing the connection to the live gateway
- Added `Subscriptions()` getter methods to `LiveBlocking` and `LiveThreaded` for
  getting all active subscriptions
- Added `CommoditySpot` `InstrumentClass` variant

## 0.29.0 - 2025-02-04

### Enhancements
- Fixed documentation for using external versions of libraries (credit: @ElBellaCiao)

### Breaking changes
- Updated the minimum supported C++ standard to C++17

## 0.28.0 - 2025-01-21

### Breaking changes
- Updated enumerations for unreleased datasets and publishers.

### Enhancements
- Added new dataset `EQUS.MINI` and new publishers `EQUS.MINI.EQUS`, `XNYS.TRADES.EQUS`

### Bug fixes
- Changed historical metadata methods with `symbols` parameter to use a `POST` request
  to allow for requesting supported maximum of 2000 symbols

## 0.27.0 - 2025-01-07

### Breaking changes
- Converted the `UserDefinedInstrument` enum class to an enum to safely allow handling
  invalid data and adding future variants
- Updated the value of the `kMaxRecordLen` constant for the changes to
  `InstrumentDefMsg` in version 3

### Enhancements
- Added `v3` namespace in preparation for future DBN version 3 release. DBN version 2
  remains the current and default version
- Added `v3::InstrumentDefMsg` record with new fields to support normalizing multi-leg
  strategy definitions
  - Removal of statistics-schema related fields `trading_reference_price`,
    `trading_reference_date`, and `settl_price_type`
  - Removal of the status-schema related field `md_security_trading_status`

## 0.26.0 - 2024-12-17

### Breaking changes
- Removed deprecated `Packaging` enum and `packaging` field that's no longer supported
  by the API
- Renamed `VersionUpgradePolicy::Upgrade` to `UpgradeToV2` in preparation for a future
  DBN version 3

### Enhancements
- Created separate namespaces for each DBN version to create a consistent way to refer
  to record types from a particular DBN version regardless of whether the record changed
  between versions

## 0.25.0 - 2024-11-12

### Enhancements
- Added new IntelligentCross venues `ASPN`, `ASMT`, and `ASPI`

### Deprecations
- Deprecated `Packaging` enum and `packaging` field on `BatchJob`. These will be
  removed in a future version. All files from a batch job can be downloaded with the
  `BatchDownload` method on the historical client

## 0.24.0 - 2024-10-22

### Enhancements
- Added new `None` `Action` variant that will be gradually rolled out
  to historical and live `GLBX.MDP3` data

## 0.23.0 - 2024-09-25

### Enhancements
- Added new `Cmbp1Msg`
- Added new consolidated publisher values for `XNAS.BASIC` and `DBEQ.MAX`

### Breaking changes
- Changed the layout of `CbboMsg` to better match `BboMsg`
- Renamed `Schema::Cbbo` to `Schema::Cmbp1`

### Deprecations
- Deprecated `Packing::Tar` and renamed it to `TarDeprecated`. This variant will be
  removed in a future version when it is no longer supported by the API

## 0.22.0 - 2024-08-27

### Enhancements
- Added `Intraday` variant to `DatasetCondition` in preparation for intraday data being
  available from the historical API
- Renamed `example` directory to `examples`
- Renamed `test` directory to `tests`
- Added new publisher values for `XCIS.BBOTRADES` and `XNYS.BBOTRADES`

### Breaking changes
- Removed previously deprecated `DatasetCondition::Bad` variant

## 0.21.0 - 2024-07-30

### Enhancements
- Added new publisher value for `DBEQ.SUMMARY`

### Breaking changes
- Renamed `SType::Nasdaq` variant to `SType::NasdaqSymbol`
- Renamed `SType::Cms` variant to `SType::CmsSymbol`

### Bug fixes
- Added missing `ToString` and `FromString` branches for `SType::NasdaqSymbol` and
  `SType::CmsSymbol`
- Removed `has_header_v` variable template that broke C++11 compatibility

## 0.20.1 - 2024-07-16

### Enhancements
- Improved installation with `CMake`: license is now installed, transitive dependencies
  are configured when importing package

## 0.20.0 - 2024-07-09

This release adds support for encoding DBN within the C++ client.
It also improves historical symbology support with the new `TsSymbolMap` class that
handles mapping historical records to a text symbol. To support this class, several types
for date fields were changed from strings or ints to `date::year_month_day`.

### Enhancements
- Added `TsSymbolMap` to support historical symbology where mappings change between days
- Added `DbnEncoder` class for encoding DBN data
- Added blocking API similar to `LiveBlocking` to `DbnFileStore` with new `GetMetadata`
  and `NextRecord` methods
- Added `BboMsg` record struct for future `bbo-1m` and `bbo-1s` schemas
- Added `PitSymbol` map constructor from `Metadata` and a `date::year_month_day`
- Added `Metadata::CreateSymbolMap` and `Metadata::CreateSymbolMapForDate` methods for
  creating symbology maps from historical metadata
- Added blocking API similar to `LiveBlocking` to `DbnFileStore`
- Added `SymbologyResolution::CreateSymbolMap` method for creating a symbology map from
  a symbology resolution response
- Added `InFileStream` and `OutFileStream` helper classes for reading and writing binary
  output respectively

### Breaking changes
- Added new dependency on [Howard Hinnant's date library](https://howardhinnant.github.io/date/date.html)
- Added `ILogReceiver*` parameter to all `DbnDecoder` constructors and one `DbnFileStore` constructor
- Removed type `StrMappingInterval`. `MappingInterval` is now also used in `SymbologyResolution`.
- Changed `Bbo1sMsg` and `Bbo1mMsg` to be aliases for `BboMsg`
- Changed type of `start_date` and `end_date` in `MappingInterval` to `date::year_month_day`
- Added `stype_in` and `stype_out` fields to `SymbologyResolution` to support creating
  a `TsSymbolMap`

## 0.19.1 - 2024-06-25

### Enhancements
- Added `Upgrade()` method to `Metadata` to update the metadata fields according to a
  `VersionUpgradePolicy`
- Added new publisher values for `XNAS.BASIC` and `XNAS.NLS`

### Bug fixes
- Fixed issue where `Metadata` wasn't upgraded when passing
  `VersionUpgradePolicy::Upgrade`

## 0.19.0 - 2024-06-04

### Enhancements
- Added configurable `heartbeat_interval` parameter for live clients that determines the
  timeout before heartbeat `SystemMsg` records will be sent. It can be configured via
  the `SetHeartbeatInterval` method of the `LiveBuilder`
- Added `SetAddress` method to `LiveBuilder` for configuring a custom gateway address
  without using the constructor directly
- Added new `UncrossingPrice` `StatType` variant
- Added new publisher values for `XNAS.BASIC`
- Added `SetDataset(Dataset)` overload to `LiveBuilder`
- Added new off-market publisher values for `IFEU.IMPACT` and `NDEX.IMPACT`

### Breaking changes
- Added `heartbeat_interval` parameter to the `Live` constructors
- Removed `start_date` and `end_date` fields from `DatasetRange` struct
  in favor of `start` and `end`
- Removed live `Subscribe` method overloads with `use_snapshot`
  parameter in favor of separate `SubscribeWithSnapshot` method

### Bug fixes
- Fixed overloading of live `Subscribe` methods
- Fixed live subscribing with default-constructed `UnixNanos`
- Fixed descriptions for `FINN` and `FINY` publishers

## 0.18.1 - 2024-05-22

### Enhancements
- Added live `Subscribe` function overload with `use_snapshot` parameter
- Added `GetIf` method to `Record` that allows `if` chaining for handling multiple
  record types
- Added record type checking to `Record::Get` method to catch programming errors
  and prevent reading invalid data

### Bug fixes
- Added missing symbol chunking for live `Subscribe` overloads with `const std::string&`
  `start` parameter

## 0.18.0 - 2024-05-14

### Breaking changes
- Changed `FlagSet` to be more class-like:
  - Added predicate methods and setters for each bit flag
  - Improved string formatting
  - Removed bitwise operators. Bitwise operations can be performed by first casting to a
    `std::uint8_t` or calling the `Raw()` method
- Changed format of `display_factor` and `price_ratio` to a fixed-precision decimal for
  `InstrumentDefMsg` and `InstrumentDefMsgV1` to match existing values and DBN crate
- Changed format of `unit_of_measure_qty` to a fixed-precision decimal for
  `InstrumentDefMsgV1` to match `InstrumentDefMsg`

## 0.17.1 - 2024-04-08

### Enhancements
- Added support for Conan-installed zstd (credit: @Hailios)

### Bug fixes
- Added missing copying of `ts_event` when upgrading structs from DBNv1 to DBNv2
- Fixed setting of compiler warnings and warnings that had accumulated

## 0.17.0 - 2024-04-01

### Enhancements
- Added `StatusMsg` record, and `StatusAction`, `StatusReason`, `TradingEvent`, and
  `TriState` enums
- Added `CbboMsg` record and corresponding `ConsolidatedBidAskPair` structure
- Added new enum values for `Schema` and `RType` corresponding to new schemas
  `cbbo`, `cbbo-1s`, `cbbo-1m`, `tcbbo`, `bbo-1s`, `bbo-1m`
- Added `Volatility` and `Delta` `StatType` variants
- Added `Undefined` and `TimeProRata` `MatchAlgorithm` variants
- Changed format of `unit_of_measure_qty` to a fixed-precision decimal
- Added logic to skip `find_package` call if `nlohmann_json` and `httplib` targets
  already exist (credit: @akovachev)
- Added specific instructions for installing dependencies on Ubuntu and macOS (credit: @camrongodbout)

### Breaking changes
- Renamed publishers from deprecated datasets to their respective sources (`XNAS.NLS`
  and `XNYS.TRADES` respectively)

### Deprecations
- Deprecated dataset values `FINN.NLS` and `FINY.TRADES`

### Bug fixes
- Fixed out-of-order initialization in `DbnDecoder` (credit: @Hailios)
- Renamed `MatchAlgorithm::EurodollarOptions` to `MatchAlgorithm::EurodollarFutures`

## 0.16.0 - 2024-03-01

### Enhancements
- Added new publisher values for consolidated DBEQ.MAX
- Added constructor to `WithTsOut` that updates `length` to the correct value to account
  for the extra 8 bytes
- Upgraded default cpp-httplib version to 0.14.3 (last to still support OpenSSL 1.1)
- Upgraded default nlohmann_json version to 3.11.3

### Breaking changes
- Changed default `upgrade_policy` to `Upgrade` so by default the primary record types
  can always be used
- Renamed `dummy` field in `ImbalanceMsg` and `StatMsg` to `reserved`

### Bug fixes
- Fixed handling of `ts_out` when decoding DBNv1 and upgrading to version 2
- Fixed missing logic to upgrade `ErrorMsgV1` and `SystemMsgV1` when decoding DBN with
  `VersionUpgradePolicy::Upgrade`
- Added missing `StatType::Vwap` variant used in the ICE datasets
- Added missing `ToString` and `operator<<` handling for `StatType::ClosePrice` and
  `StatType::NetChange`
- Fixed potential for invalid reads when decoding C strings in `DbnDecoder`

## 0.15.0 - 2024-01-16

### Breaking changes

- Increased size of `SystemMsg` and `ErrorMsg` to provide better messages from Live
  gateway
  - Increased length of `err` and `msg` fields for more detailed messages
  - Added `is_last` field to `ErrorMsg` to indicate the last error in a chain
  - Added `code` field to `SystemMsg` and `ErrorMsg`, although currently unused
  - Added new `is_last` parameter to `ErrorMsg::new`
  - Decoding these is backwards-compatible and records with longer messages won't be
    sent during the DBN version 2 migration period
  - Renamed previous records to `ErrorMsgV1` and `SystemMsgV1`

## 0.14.1 - 2023-12-18

### Enhancements

- Added `PitSymbolMap` helper for keeping track of symbology mappings in Live
- Added new publisher value for OPRA MIAX Sapphire

### Bug fixes

- Fixed misaligned read undefined behavior when decoding records

## 0.14.0 - 2023-11-23

This release adds support for DBN v2.

DBN v2 delivers improvements to the `Metadata` header symbology, new `stype_in` and `stype_out`
fields for `SymbolMappingMsg`, and extends the symbol field length for `SymbolMappingMsg` and
`InstrumentDefMsg`. The entire change notes are available [here](https://github.com/databento/dbn/releases/tag/v0.14.0).
Users who wish to convert DBN v1 files to v2 can use the `dbn-cli` tool available in the [databento-dbn](https://github.com/databento/dbn/) crate.
On a future date, the Databento live and historical APIs will stop serving DBN v1.

This release is fully compatible with both DBN v1 and v2, and so the change should be
seamless for most users.

### Enhancements

- Added support for DBN encoding version 2 (DBNv2), affecting `SymbolMappingMsg`,
  `InstrumentDefMsg`, and `Metadata`
  - Version 1 structs can be converted to version 2 structs with the `ToV2()` method
- Added `symbol_cstr_len` field to `Metadata` to indicate the length of fixed symbol
  strings
- Added `stype_in` and `stype_out` fields to `SymbolMappingMsg` to provide more context
  with live symbology updates
- Added `IndexTs` methods to every record type which returns the primary timestamp
- Added `VersionUpgradePolicy` enum to allow specifying how to handle decoding records
  from prior DBN versions
- Added `InstrumentDefMsgV2` and `SymbolMappingMsgV2` type aliases
- Added `kDbnVersion` constant for current DBN version
- Added `kSymbolCstrLen`, `kSymbolCstrLenV1`, and `kSymbolCstrLenV2` constants for the
  length of fixed-length symbol strings in different DBN versions
- Added new publisher values in preparation for IFEU.IMPACT and NDEX.IMPACT datasets
- Added new publisher values for consolidated DBEQ.BASIC and DBEQ.PLUS
- Added `kMaxRecordLen` constant for the length of the largest record type
- Added ability to convert `FlagSet` to underlying representation

### Breaking changes

- The old `InstrumentDefMsg` is now `InstrumentDefMsgV1` in `compat.hpp`
- The old `SymbolMappingMsg` is now `SymbolMappingMsgV1` in `compat.hpp`
- Converted the following enum classes to enums to allow safely adding new variants:
  `SecurityUpdateAction` and `SType`
- Renamed `dummy` to `reserved` in `InstrumentDefMsg`
- Removed `reserved2`, `reserved3`, `reserved4`, and `reserved5` from `InstrumentDefMsg`
- Moved position of `strike_price` within `InstrumentDefMsg`
- Removed deprecated `SecurityUpdateAction::Invalid` variant

## 0.13.1 - 2023-10-23

### Enhancements

- Added new publisher values in preparation for DBEQ.PLUS
- Added `ToIso8601` for `UnixNanos` for converting to human-readable ISO8601 datetime
  string
- Added `kUndefTimestamp` and `kUndefStatQuantity` constants
- Added flag `kTob` for top-of-book messages

## 0.13.0 - 2023-09-21

### Enhancements

- Added `pretty_px` option for `BatchSubmitJob`, which formats prices to the correct
  scale using the fixed-precision scalar 1e-9 (available for CSV and JSON text
  encodings)
- Added `pretty_ts` option for `BatchSubmitJob`, which formats timestamps as ISO 8601
  strings (available for CSV and JSON text encodings)
- Added `map_symbols` option to `BatchSubmitJob`, which appends the raw symbol
  to every record (available for CSV and JSON text encodings) reducing the need to look
  at the `symbology.json` file
- Added `split_symbols` option for `BatchSubmitJob`, which will split files by raw symbol
- Added `encoding` option to `BatchSubmitJob` to allow requesting non-DBN encoded
  data through the client
- Added `map_symbols`, `pretty_px`, and `pretty_ts` to `BatchJob` response
- Added `ARCX.PILLAR.ARCX` publisher
- Added `ClosePrice` and `NetChange` `StatType`s used in the `OPRA.PILLAR` dataset

### Breaking changes

- Remove `default_value` parameter from `Historical::SymbologyResolve`

## 0.12.1 - 2023-08-25

### Bug fixes

- Fixed typo in `BATY.PITCH.BATY` publisher

## 0.12.0 - 2023-08-24

##### Enhancements

- Added the `Publisher`, `Venue`, and `Dataset` enums
- Added `Publisher` getters to `Record` and `RecordHeader` to convert the
  `publisher_id` to its enum

## 0.11.0 - 2023-08-10

#### Enhancements

- Added `raw_instrument_id` to definition schema
- Added `operator==` and `operator!=` implementations for `DatasetConditionDetail` and
  `DatasetRange`

#### Breaking changes

- Changed `MetadataListPublishers` to return a `vector<PublisherDetail>`
- `MetadataListFields`:
  - Changed return type to `vector<FieldDetail>`
  - Made `encoding` and `schema` parameters required
  - Removed `dataset` parameter
- `MetadataListUnitPrices`:
  - Changed return type to `vector<UnitPricesForMode>`
  - Made `dataset` parameter required
  - Removed `mode` and `schema` parameters

#### Bug fixes

- Fixed installation of `nlohmann_json` when using bundled version
- Added missing `operator!=` implementations for `Metadata`, `MappingInterval`, and
  `SymbolMapping`

## 0.10.0 - 2023-07-20

#### Enhancements

- Added preliminary support for Windows
- Added `LiveThreaded::BlockForStop` to make it easier to wait for one or more records
  before closing the session
- Changed `TimeseriesGetRange` to request a Zstd-compressed result for more efficient
  data transfer
- Switched `BatchSubmitJob` to use form data to avoid query param length limit
- Switched `SymbologyResolve` to use POST request with form data to avoid query param
  length limit

#### Breaking changes

- Changed size-related fields and `limit` parameters to use `std::uint64_t` for consistency
  across architectures

#### Bug fixes

- Removed usage of non-portable `__PRETTY_FUNCTION__`

## 0.9.1 - 2023-07-11

#### Enhancements

- Added constants for dataset codes for Databento Equity Basic and OPRA Pillar
- Added `const char*` getters to records for fixed-length `char` arrays
- Added `RType` getter to `Record`

#### Bug fixes

- Added batching for live subscriptions to avoid hitting max message length
- Fixed bug in Zstd decompression
- Fixed `Historical::BatchDownload` truncating file before writing each chunk

## 0.9.0 - 2023-06-13

#### Enhancements

- Added `Reconnect` methods to `LiveBlocking` and `LiveThreaded`
- Added optional `exception_callback` argument to `LiveThreaded::Start` to improve
  error handling options
- Added batch download support data files (`condition.json` and `symbology.json`)
- Added support for logging warnings from Historical API
- Relaxed 10 minute minimum request time range restriction

#### Breaking changes

- Changed `use_ts_out` default to `false`

#### Bug fixes

- Fixed missing definition for `operator==` for `ImbalanceMsg`

## 0.8.0 - 2023-05-16

#### Enhancements

- Changed `end` and `end_date` to optional to support new forward-fill behaviour

#### Breaking changes

- Renamed `booklevel` MBP field to `levels` for brevity and consistent naming
- Removed `open_interest_qty` and `cleared_volume` fields from definition schema
  that were always unset

## 0.7.0 - 2023-04-28

#### Enhancements

- Added initial support for live data with `LiveBlocking` and `LiveThreaded` clients
- Added support for statistics schema
- Added `SystemMsg` and `ErrorMsg` records for use in live data
- Added `strike_price`, `strike_price_currency`, and `instrument_class` to
  `InstrumentDefMsg`
- Added `FixedPx` helper class for formatting fixed prices
- Added configurable log receiver `ILogReceiver`
- Added `instrument_class`, `strike_price`, and `strike_price_currency` to definition
  schema
- Added additional `condition` variants for `DatasetConditionDetail` (degraded, pending,
  missing)
- Added additional member `last_modified_date` to `DatasetConditionDetail`
- Added `has_mixed_schema`, `has_mixed_stype_in`, and `ts_out` to `Metadata` to support
  live data
- Added optional `compression` parameter to `BatchSubmitJob`

#### Breaking changes

- Removed `related` and `related_security_id` from `InstrumentDefMsg`
- Renamed `BatchJob.cost` to `cost_usd` and value now expressed as US dollars
- Renamed `SType::ProductId` to `SType::InstrumentId` and `SType::Native` to
  `SType::RawSymbol`
- Renamed `RecordHeader::product_id` to `instrument_id`
- Renamed `InstrumentDefMsg::symbol` to `raw_symbol`
- Renamed `SymbolMapping::native_symbol` to `raw_symbol`
- Changed `expiration` and `action` type to `UnixNanos`
- Changed some fields to enums in `InstrumentDefMsg`

#### Deprecations

- Deprecated `SType::Smart` to split into `SType::Parent` and `SType::Continuous`

#### Bug fixes

- Fixed parsing of `BatchSubmitJob` response
- Fixed invalid read in `DbnDecoder`
- Fixed memory leak in `TryCreateDir`

## 0.6.1 - 2023-03-28

#### Breaking changes

- Removed usage of unreliable `std::ifstream::readsome`

#### Bug fixes

- Fixed Zstd decoding of files with multiple frames

## 0.6.0 - 2023-03-24

#### Enhancements

- Added support for imbalance schema
- Added support for decoding `ts_out` field
- Added flags `kSnapshot` and `kMaybeBadBook`

#### Breaking changes

- Removed `record_count` from `Metadata`
- Changed `Historical::BatchDownload` to return the paths of the downloaded files

## 0.5.0 - 2023-03-13

#### Enhancements

- Added `Historical::MetadataGetDatasetRange`

#### Breaking changes

- Changed `MetadataGetDatasetCondition` to return `vector<DatasetConditionDetail>`
- Removed `MetadataListCompressions` (redundant with docs)
- Removed `MetadataListEncodings` (redundant with docs)
- Removed optional `start` and `end` params from `MetadataListSchemas` (redundant)
- Renamed `FileBento` to `DbnFileStore`

## 0.4.0 - 2023-03-02

#### Enhancements

- Added live gateway resolution
- Added `SymbolMappingMsg` and `ErrorMsg` records
- Added `Action` and `Side` enums
- Added `available_start_date` and `available_end_date` to
  `DatasetConditionInfo`
- Made `start_date` and `end_date` optional for
  `Historical::MetadataGetDatasetCondition`
- Improved API for `flags` record fields
- Added `PKGBUILD` to demonstrate installation
- Disabled unit testing by default

#### Breaking changes

- Removed `is_full_universe` and `is_example` fields from `BatchJob`
- Refactored rtypes
  - Introduced separate rtypes for each OHLCV schema
- Renamed DBZ to DBN
  - Renamed `DbzParser` to `DbnDecoder`
- Renamed `TimeseriesStream` to `TimeseriesGetRange`
- Changed `kAllSymbols` representation

#### Bug fixes

- Fixed usage of as a system library

## 0.3.0 - 2023-01-06

#### Enhancements

- Added support for definition schema
- Added option for CMake to download gtest
- Updated `Flag` enum

#### Breaking changes

- Standardized getter method names to pascal case
- Renamed `is_full_book` to `is_full_universe`
- Renamed `TickMsg` to `MboMsg`
- Changed `flags` fields to unsigned

#### Bug fixes

- Fixed cancellation in `Historical::TimeseriesStream`
- Fixed race condition in `Historical::TimeseriesStream` exception handling
- Fixed gtest linker error on macOS

## 0.2.0 - 2022-12-01

#### Enhancements

- Added `Historical::MetadataGetDatasetCondition`
- Improved Zstd CMake integration

#### Bug fixes

- Fixed requesting all symbols for a dataset

## 0.1.0 - 2022-11-07

- Initial release with support for historical data
