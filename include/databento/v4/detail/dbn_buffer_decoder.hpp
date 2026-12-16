#pragma once

#include "databento/detail/dbn_buffer_decoder.hpp"
#include "databento/v4/detail/dbn_fsm.hpp"

namespace databento {
namespace detail {
extern template class DbnBufferDecoder<v4::detail::DbnFsm>;
}  // namespace detail

namespace v4::detail {
using DbnBufferDecoder = databento::detail::DbnBufferDecoder<DbnFsm>;
}  // namespace v4::detail
}  // namespace databento
