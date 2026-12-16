#pragma once

#include <dbn/dbn.h>

#include <string>

#include "databento/dbn.hpp"  // Metadata

namespace databento::detail {
std::string ToStdString(DbnStrRef str);
SymbolInterval ToSymbolInterval(const DbnSymbolIntervalRef& interval);
Metadata DecodeBaseMetadata(const DbnMetadata* ffi);
const char* DecoderErrorMessage(DbnDecoderError error);
}  // namespace databento::detail
