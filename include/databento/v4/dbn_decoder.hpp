#pragma once

#include "databento/dbn_decoder.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"

namespace databento {
extern template class detail::DbnDecoder<v4::detail::DbnFsm>;

namespace v4 {
// Decodes DBN versions 1 to 4 into version 4 records.
using DbnDecoder = databento::detail::DbnDecoder<detail::DbnFsm>;
}  // namespace v4
}  // namespace databento
