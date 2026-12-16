#pragma once

#include "databento/live_threaded.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"
#include "databento/v4/live_blocking.hpp"

namespace databento {
extern template class detail::LiveThreaded<v4::detail::DbnFsm>;

namespace v4 {
// A threaded client for Databento's real-time and intraday replay market data API
// that decodes DBN versions 1 to 4 into version 4 records.
using LiveThreaded = databento::detail::LiveThreaded<detail::DbnFsm>;
}  // namespace v4
}  // namespace databento
