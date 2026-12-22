#include "detail/http_stream_reader.hpp"

#include <cstddef>  // byte, size_t
#include <sstream>
#include <utility>  // move

#include "databento/exceptions.hpp"

using databento::detail::HttpStreamReader;

HttpStreamReader::HttpStreamReader(std::string path,
                                   httplib::ClientImpl::StreamHandle handle)
    : path_{std::move(path)}, handle_{std::move(handle)} {}

void HttpStreamReader::ReadExact(std::byte* buffer, std::size_t length) {
  std::size_t total_read = 0;
  while (total_read < length) {
    const auto read_size = ReadSome(buffer + total_read, length - total_read);
    if (read_size == 0) {
      std::ostringstream ss;
      ss << "[HttpStreamReader::ReadExact] Expected " << length
         << " bytes but only read " << total_read;
      throw DbnResponseError{ss.str()};
    }
    total_read += read_size;
  }
}

std::size_t HttpStreamReader::ReadSome(std::byte* buffer, std::size_t max_length) {
  const auto n = handle_.read(reinterpret_cast<char*>(buffer), max_length);
  // A body cut short by its `Content-Length` reads as 0 bytes with a read error set
  if (n < 0 || handle_.has_read_error()) {
    throw HttpRequestError{path_, handle_.get_read_error()};
  }
  return static_cast<std::size_t>(n);
}

databento::IReadable::Result HttpStreamReader::ReadSome(
    std::byte* buffer, std::size_t max_length, std::chrono::milliseconds /*timeout*/) {
  const auto read_size = ReadSome(buffer, max_length);
  if (read_size == 0) {
    return {0, Status::Closed};
  }
  return {read_size, Status::Ok};
}
