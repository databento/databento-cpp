#pragma once

#include "databento/live.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"
#include "databento/v4/live_blocking.hpp"
#include "databento/v4/live_threaded.hpp"

namespace databento {
extern template class detail::LiveBuilder<v4::detail::DbnFsm>;

namespace v4 {
using LiveBuilder = databento::detail::LiveBuilder<detail::DbnFsm>;
}  // namespace v4
}  // namespace databento
