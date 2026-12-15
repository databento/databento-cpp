# databento-cpp

[![test](https://github.com/databento/databento-cpp/actions/workflows/build.yaml/badge.svg?branch=main)](https://github.com/databento/databento-cpp/actions/workflows/build.yaml)
[![license](https://img.shields.io/github/license/databento/databento-cpp?color=blue)](./LICENSE)
[![Slack](https://img.shields.io/badge/join_Slack-community-darkblue.svg?logo=slack)](https://to.dbn.to/slack)

The official C++ client library for [Databento](https://databento.com).
Key features include:

- Fast, lightweight access to live and historical data from [many venues](https://databento.com/venues)
- [Multiple schemas](https://databento.com/docs/schemas) such as MBO, MBP, top of book, OHLCV, last sale, and more
- [Fully normalized](https://databento.com/docs/conventions/normalization?lang=cpp) message schemas, identical for live and historical data across asset classes
- Mappings between symbology systems, including [smart symbology](https://databento.com/docs/conventions/symbology?lang=cpp) for futures rollovers
- [Point-in-time](https://databento.com/docs/schemas/instrument-definitions) instrument definitions, free of look-ahead bias and retroactive adjustments
- [PTP timestamps](https://databento.com/docs/conventions/common-fields-enums-types#timestamps) synchronized across venues with sub-microsecond accuracy
- Efficient storage and streaming with [Databento Binary Encoding (DBN)](https://databento.com/docs/conventions/databento-binary-encoding)
- [Batch download](https://databento.com/docs/api-historical/batch?lang=cpp) of flat files
- Event-driven [market replay](https://databento.com/docs/api-historical/helpers/dbn-store-replay?lang=cpp), down to full order book granularity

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

## License

Distributed under the [Apache 2.0 License](https://www.apache.org/licenses/LICENSE-2.0.html).
