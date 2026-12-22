# databento-cpp

[![test](https://github.com/databento/databento-cpp/actions/workflows/build.yaml/badge.svg?branch=main)](https://github.com/databento/databento-cpp/actions/workflows/build.yaml)
[![license](https://img.shields.io/github/license/databento/databento-cpp?color=blue)](./LICENSE)
[![Slack](https://img.shields.io/badge/join_Slack-community-darkblue.svg?logo=slack)](https://to.dbn.to/slack)

The official C++ client library for [Databento](https://databento.com).
Key features include:

- Licensed distributor of market data from [70+ markets](https://databento.com/venues).
- Fast, lightweight access to both live and historical data.
- [Multiple schemas](https://databento.com/docs/schemas) such as MBO, MBP, top of book, OHLCV, last sale, and more.
- [Fully normalized](https://databento.com/docs/conventions/normalization?lang=cpp), i.e. identical message schemas for live and historical data, across multiple asset classes.
- Mappings between different symbology systems, including [smart symbology](https://databento.com/docs/conventions/symbology?lang=cpp) for futures rollovers.
- [Point-in-time](https://databento.com/docs/schemas/instrument-definitions) instrument definitions, free of look-ahead bias and retroactive adjustments.
- Reads and stores market data in an extremely efficient file format using [Databento Binary Encoding](https://databento.com/docs/conventions/databento-binary-encoding).
- Event-driven [market replay](https://databento.com/docs/api-historical/helpers/dbn-store-replay?lang=cpp), including at high-frequency order book granularity.
- [PTP timestamps](https://databento.com/docs/conventions/common-fields-enums-types#timestamps) with sub-microsecond synchronization across venues.
- Support for [batch download](https://databento.com/docs/api-historical/batch?lang=cpp) of flat files.

## Usage

The minimum C++ standard is C++17 and the minimum CMake version is 3.24.

### Integration

The easiest way to use our library is by embedding it with [CMake FetchContent](https://cmake.org/cmake/help/latest/module/FetchContent.html).
Your `CMakeLists.txt` should look something like the following:

```cmake
# CMakeLists.txt
cmake_minimum_required(VERSION 3.24)

project(databento_example)
include(FetchContent)

FetchContent_Declare(
  databento
  GIT_REPOSITORY https://github.com/databento/databento-cpp
  GIT_TAG main
)
FetchContent_MakeAvailable(databento)

add_executable(example main.cpp)
target_link_libraries(example PRIVATE databento::databento)
```

Alternatively, you can clone the source code from GitHub [here](https://github.com/databento/databento-cpp).

To install the library to `/usr`, build and install it with the following:

```sh
git clone https://github.com/databento/databento-cpp
cd databento-cpp
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_INSTALL_PREFIX='/usr'
cmake --build build --target databento --parallel
cmake --install build
```

In your project's `CMakeLists.txt`, add the following:

```cmake
# CMakeLists.txt
find_package(databento REQUIRED)
target_link_libraries(example PRIVATE databento::databento)
```

### Dependencies

You'll need to ensure the following dependencies are installed:
- [libdbn\_c](https://github.com/databento/dbn), the C interface to the DBN library
- [Zstandard (zstd)](https://github.com/facebook/zstd)
- [OpenSSL](https://www.openssl.org/) (minimum version 3.0)
- [Libcrypto](https://www.openssl.org/docs/man3.0/man7/crypto.html)
- [nlohmann\_json (header-only)](https://github.com/nlohmann/json)
- [cpp-httplib (header-only)](https://github.com/yhirose/cpp-httplib)
- [date (header-only)](https://github.com/HowardHinnant/date)

By default, date, cpp-httplib and nlohmann\_json are downloaded by CMake as part of the build process.
If you would like to use a local version of these libraries, enable the CMake flag
`DATABENTO_USE_EXTERNAL_DATE`, `DATABENTO_USE_EXTERNAL_HTTPLIB`, or `DATABENTO_USE_EXTERNAL_JSON` respectively.

libdbn\_c is downloaded as a prebuilt library for Linux, macOS, and Windows on x86\_64 and ARM64.
Other platforms build it from source, which requires a [Rust toolchain](https://rustup.rs).
To force building from source, enable the `DATABENTO_BUILD_DBN_FROM_SOURCE` CMake flag.
To build it from a local DBN checkout, set `DATABENTO_DBN_SOURCE_DIR` to that directory.

#### Ubuntu

Run the following commands to install the dependencies on Ubuntu:
```sh
$ sudo apt update
$ sudo apt install libssl-dev libzstd-dev
```

#### macOS

On macOS, you can install the dependencies with [Homebrew](https://brew.sh/) by running the following:
```sh
$ brew install openssl@3 zstd
```

### Live

Real-time and intraday replay is provided through the Live clients.
Here is a simple program that fetches 10 seconds of trades for all ES mini futures:

```cpp
#include <chrono>
#include <databento/live.hpp>
#include <databento/symbol_map.hpp>
#include <iostream>
#include <thread>

namespace db = databento;

int main() {
  db::PitSymbolMap symbol_mappings;

  auto client = db::LiveThreaded::Builder()
                    .SetKeyFromEnv()
                    .SetDataset(db::Dataset::GlbxMdp3)
                    .BuildThreaded();

  auto handler = [&symbol_mappings](const db::Record& rec) {
    symbol_mappings.OnRecord(rec);
    if (const auto* trade = rec.GetIf<db::TradeMsg>()) {
      std::cout << "Received trade for " << symbol_mappings[trade->hd.instrument_id]
                << ':' << *trade << '\n';
    }
    return db::KeepGoing::Continue;
  };

  client.Subscribe({"ES.FUT"}, db::Schema::Trades, db::SType::Parent);
  client.Start(handler);
  std::this_thread::sleep_for(std::chrono::seconds{10});
  return 0;
}
```
To run this program, set the `DATABENTO_API_KEY` environment variable with an actual API key.

### Historical

Here is a simple program that fetches 10 minutes worth of historical trades for two CME futures:

```cpp
#include <databento/dbn.hpp>
#include <databento/historical.hpp>
#include <databento/symbol_map.hpp>
#include <iostream>

namespace db = databento;

int main() {
  auto client = db::Historical::Builder().SetKeyFromEnv().Build();
  auto store = client.TimeseriesGetRange(
      "GLBX.MDP3", {"2022-06-10T14:30", "2022-06-10T14:40"},
      {"ESM2", "NQZ2"}, db::Schema::Trades);
  auto symbol_map = store.GetMetadata().CreateSymbolMap();
  while (const auto* record = store.NextRecord()) {
    const auto& trade_msg = record->Get<db::TradeMsg>();
    std::cout << "Received trade for " << symbol_map.At(trade_msg) << ": "
              << trade_msg << '\n';
  }
}
```

To run this program, set the `DATABENTO_API_KEY` environment variable with an actual API key.

Additional example standalone executables are provided in the [`examples`](./examples) directory.
These examples can be compiled by enabling the cmake option `DATABENTO_ENABLE_EXAMPLES` with `-DDATABENTO_ENABLE_EXAMPLES=1` during the configure step.

## Documentation

You can find more detailed examples and the full API documentation on the [Databento doc site](https://databento.com/docs/quickstart?lang=cpp).

## Resources

Quick links to guides and examples on the [Databento docs site](https://databento.com/docs/?lang=cpp):

| Data formats | Frequency | Futures | Options | Equities | API features |
| --- | --- | --- | --- | --- | --- |
| [L3: Full order book](https://databento.com/docs/schemas/mbo) | [Tick-by-tick](https://databento.com/docs/schemas/trades) | [Continuous contracts](https://databento.com/docs/examples/symbology/continuous) | [Stock options](https://databento.com/docs/examples/options/equity-options-introduction#opra) | [Stocks](https://databento.com/docs/examples/equities/equities-introduction#finding-an-equities-dataset) | [Flat files](https://databento.com/docs/portal/batch-download) |
| [L2: Market depth](https://databento.com/docs/schemas/mbp-10) | [Second](https://databento.com/docs/schemas/ohlcv) | [Front month](https://databento.com/docs/examples/symbology/continuous) | [ETF options](https://databento.com/docs/examples/options/equity-options-introduction#opra) | [ETFs](https://databento.com/docs/examples/equities/equities-introduction#finding-an-equities-dataset) | [DBN](https://databento.com/docs/examples/basics-historical/encodings) |
| [L1: Top of book](https://databento.com/docs/schemas/mbp-1) | [Minute](https://databento.com/docs/schemas/ohlcv) | [Back months](https://databento.com/docs/examples/symbology/parent-symbology) | [Index options](https://databento.com/docs/examples/options/zero-dte-options) | [NBBO](https://databento.com/docs/examples/equities/consolidated-bbo) | [CSV](https://databento.com/docs/examples/basics-historical/encodings) |
| [Trades](https://databento.com/docs/schemas/trades) | [Hourly](https://databento.com/docs/schemas/ohlcv) | [Open interest](https://databento.com/docs/examples/futures/retrieving-oi-and-settlement-prices) | [Option chains](https://databento.com/docs/examples/options/equity-options-introduction#using-parent-symbology-to-fetch-an-option-chain) | [Closing prices](https://databento.com/docs/examples/equities/closing-prices) | [JSON](https://databento.com/docs/examples/basics-historical/encodings) |
| [Quotes](https://databento.com/docs/schemas/bbo) | [Daily](https://databento.com/docs/schemas/ohlcv) | [Settlement prices](https://databento.com/docs/examples/futures/retrieving-oi-and-settlement-prices) | [Expirations](https://databento.com/docs/examples/options/equity-options-introduction#using-instrument-definitions-to-get-symbols-strike-prices-and-expirations) | [Auction imbalance](https://databento.com/docs/examples/equities/auction-imbalance) | [Parquet](https://databento.com/docs/examples/basics-historical/encodings) |
| [BBO](https://databento.com/docs/schemas/bbo) | [End of day](https://databento.com/docs/schemas/ohlcv) | [Cleared volume](https://databento.com/docs/examples/futures/retrieving-oi-and-settlement-prices) | [Strikes](https://databento.com/docs/examples/options/equity-options-introduction#using-instrument-definitions-to-get-symbols-strike-prices-and-expirations) | [Pre-market](https://databento.com/docs/examples/equities/equities-premarket-movers) | [Write to disk](https://databento.com/docs/examples/basics-historical/encodings) |
| [OHLCV](https://databento.com/docs/schemas/ohlcv) |  | [Expirations](https://databento.com/docs/examples/futures/futures-introduction) | [0DTE](https://databento.com/docs/examples/options/zero-dte-options) | [Dividends](https://databento.com/docs/examples/corporate-actions/dividends) | [Read from disk](https://databento.com/docs/examples/basics-historical/encodings) |
| [Statistics](https://databento.com/docs/schemas/statistics) |  | [Tick size](https://databento.com/blog/tick-sizes-and-values) | [Underlying prices](https://databento.com/docs/examples/options/options-and-futures) | [Splits](https://databento.com/docs/examples/corporate-actions/splits-and-reverse-splits) | [Snapshots](https://databento.com/docs/conventions/mbo-snapshot) |
| [Market status](https://databento.com/docs/schemas/status) |  | [Spreads](https://databento.com/docs/examples/symbology/parent-symbology) | [Open interest](https://databento.com/docs/examples/options/equity-open-interest) | [LULD](https://databento.com/docs/datasets/equs-sip#limit-up-limit-down-luld-price-bands) | [Market replay](https://databento.com/docs/api-live/basics/intraday-replay) |
| [Trading halts](https://databento.com/docs/examples/basics-historical/halts) |  | [User defined instruments](https://databento.com/docs/examples/symbology/parent-symbology) | [Volume](https://databento.com/docs/examples/options/equity-open-interest) | [Circuit breakers](https://databento.com/docs/datasets/equs-sip#market-wide-circuit-breaker-mwcb-levels) | [Timestamping](https://databento.com/docs/architecture/timestamping-guide) |
| [Trading hours](https://databento.com/docs/examples/futures/trading-hours) |  | [Options on futures](https://databento.com/docs/examples/options/options-with-underlying) | [Implied volatility](https://databento.com/docs/examples/options/estimating-implied-volatility) |  | [Performance optimization](https://databento.com/docs/architecture/performance-optimization) |
| [Instrument definitions](https://databento.com/docs/schemas/instrument-definitions) |  |  | [Greeks](https://databento.com/blog/option-greeks) | **Indices** | [Latency](https://databento.com/docs/architecture/architecture-diagram) |
|  |  |  |  | [Spot indices](https://databento.com/docs/examples/indices/indices-introduction) | [Cloud interconnects](https://databento.com/docs/architecture/dedicated-connectivity-guide) |
|  |  |  |  | [Implied indices](https://databento.com/docs/examples/indices/implied-spx-index) | [Cross-connects](https://databento.com/docs/architecture/dedicated-connectivity-guide) |
|  |  |  |  | [Moneyness](https://databento.com/docs/examples/indices/option-moneyness) | [Raw PCAP files](https://databento.com/blog/download-and-merge-pcaps-with-databento-for-market-replay) |
|  |  |  |  | [VIX and SPX](https://databento.com/docs/examples/indices/spx-and-the-vix) |  |

## Using with AI agents

Point your coding agent or LLM at [`llms.txt`](https://databento.com/docs/llms.txt), a machine-readable index of the Databento docs.

## Contributing

We welcome feedback through GitHub issues and discussions, as well as our [community Slack](https://to.dbn.to/slack).
This repository is a mirror of our internal codebase, so we don't merge pull requests directly,
but we can commit changes upstream with the original author credited.
See [CONTRIBUTING.md](./CONTRIBUTING.md) for details.

## License

Distributed under the [Apache 2.0 License](https://www.apache.org/licenses/LICENSE-2.0.html).
