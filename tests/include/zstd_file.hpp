#pragma once

#include <array>
#include <cstddef>
#include <iterator>  // next
#include <memory>    // make_unique
#include <string>
#include <vector>

#include "databento/detail/zstd_stream.hpp"
#include "databento/file_stream.hpp"

namespace databento::tests {
inline std::vector<std::byte> ReadZstdFile(const std::string& path) {
  detail::ZstdDecodeStream stream{std::make_unique<InFileStream>(path)};
  std::vector<std::byte> res;
  std::array<std::byte, 4096> chunk{};
  std::size_t read_size{};
  while ((read_size = stream.ReadSome(chunk.data(), chunk.size())) > 0) {
    res.insert(res.end(), chunk.begin(),
               std::next(chunk.begin(), static_cast<std::ptrdiff_t>(read_size)));
  }
  return res;
}
}  // namespace databento::tests
