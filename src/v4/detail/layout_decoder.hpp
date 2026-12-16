#pragma once

#include <dbn/dbn.h>

#include <optional>

#include "databento/v4/stream_layout.hpp"

namespace databento::v4::detail {
std::optional<StreamLayout> DecodeStreamLayout(const DbnMetadata* metadata);
}  // namespace databento::v4::detail
