#pragma once

#include "databento/dbn_store.hpp"
#include "databento/v4/dbn_decoder.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"

namespace databento {
extern template class detail::DbnStore<v4::detail::DbnFsm>;

namespace v4 {
// A reader for DBN data from files or streams that decodes DBN versions 1 to 4 into
// version 4 records.
using DbnStore = databento::detail::DbnStore<detail::DbnFsm>;
}  // namespace v4
}  // namespace databento
