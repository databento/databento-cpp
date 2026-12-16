#pragma once

#include <functional>  // function

#include "databento/timeseries.hpp"  // KeepGoing, MetadataCallback
#include "databento/v4/record.hpp"   // Record

namespace databento::v4 {
using RecordCallback = std::function<KeepGoing(const Record&)>;
}  // namespace databento::v4
