#pragma once

#include <dbn/dbn.h>

#include <string>
#include <vector>

#include "databento/dbn.hpp"  // Metadata
#include "databento/iwritable.hpp"

namespace databento::detail {
std::string ToStdString(DbnStrRef str);
SymbolInterval ToSymbolInterval(const DbnSymbolIntervalRef& interval);
Metadata DecodeBaseMetadata(const DbnMetadata* ffi);
const char* DecoderErrorMessage(DbnDecoderError error);

DbnStrRef ToStrRef(const std::string& str);

// Describes the fields of `metadata` that every DBN version shares, borrowing its
// strings. `metadata` must outlive it.
class BaseMetadataRef {
 public:
  explicit BaseMetadataRef(const Metadata& metadata);

  // Every field but `mappings`.
  DbnMetadataRef Get() const;

 private:
  const Metadata& metadata_;
  std::vector<DbnStrRef> symbols_;
  std::vector<DbnStrRef> partial_;
  std::vector<DbnStrRef> not_found_;
};

// Encodes the metadata `ref` describes to `output`. Throws an `InvalidArgumentError`
// naming `method` if `ref` is invalid.
void EncodeMetadataRef(const DbnMetadataRef& ref, const char* method,
                       IWritable* output);
void EncodeMetadataRef(const DbnV4MetadataRef& ref, const char* method,
                       IWritable* output);
}  // namespace databento::detail
