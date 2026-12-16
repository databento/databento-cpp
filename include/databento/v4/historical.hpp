#pragma once

#include "databento/historical.hpp"
#include "databento/v4/dbn_store.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"

namespace databento {
extern template class detail::Historical<v4::detail::DbnFsm>;
extern template class detail::HistoricalBuilder<v4::detail::DbnFsm>;

namespace v4 {
// A client for Databento's historical market data API that decodes DBN versions 1 to
// 4 into version 4 records.
using Historical = databento::detail::Historical<detail::DbnFsm>;
using HistoricalBuilder = databento::detail::HistoricalBuilder<detail::DbnFsm>;
}  // namespace v4
}  // namespace databento
