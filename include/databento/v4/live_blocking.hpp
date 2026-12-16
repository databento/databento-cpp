#pragma once

#include "databento/live_blocking.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"

namespace databento {
extern template class detail::LiveBlocking<v4::detail::DbnFsm>;

namespace v4 {
// A blocking client for Databento's real-time and intraday replay market data API
// that decodes DBN versions 1 to 4 into version 4 records.
using LiveBlocking = databento::detail::LiveBlocking<detail::DbnFsm>;
}  // namespace v4
}  // namespace databento
