#include "databento/historical.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>  // find_if
#include <cstddef>    // size_t
#include <cstdlib>    // get_env
#include <ios>        // openmode
#include <iterator>   // back_inserter
#include <optional>
#include <sstream>
#include <string_view>
#include <system_error>
#include <utility>  // move
#include <variant>

#include "databento/constants.hpp"
#include "databento/datetime.hpp"
#include "databento/dbn_file_store.hpp"
#include "databento/dbn_store.hpp"
#include "databento/detail/dbn_buffer_decoder.hpp"
#include "databento/detail/json_helpers.hpp"
#include "databento/detail/sha256_hasher.hpp"
#include "databento/enums.hpp"
#include "databento/exceptions.hpp"  // Exception, JsonResponseError
#include "databento/file_stream.hpp"
#include "databento/log.hpp"
#include "databento/metadata.hpp"
#include "databento/timeseries.hpp"
#include "databento/v4/detail/dbn_buffer_decoder.hpp"
#include "databento/v4/historical.hpp"
#include "detail/httplib.hpp"

using databento::detail::Historical;

namespace {
std::string BuildBatchPath(const char* slug) {
  return std::string{"/v"} + databento::kApiVersionStr + "/batch" + slug;
}

std::string BuildMetadataPath(const char* slug) {
  return std::string{"/v"} + databento::kApiVersionStr + "/metadata" + slug;
}

std::string BuildSymbologyPath(const char* slug) {
  return std::string{"/v"} + databento::kApiVersionStr + "/symbology" + slug;
}

std::string BuildTimeseriesPath(const char* slug) {
  return std::string{"/v"} + databento::kApiVersionStr + "/timeseries" + slug;
}

constexpr auto kDefaultSTypeIn = databento::SType::RawSymbol;
constexpr auto kDefaultEncoding = databento::Encoding::Dbn;
constexpr auto kDefaultCompression = databento::Compression::Zstd;
constexpr auto kDefaultSTypeOut = databento::SType::InstrumentId;

databento::BatchJob Parse(const std::string& endpoint, const nlohmann::json& json) {
  using databento::Compression;
  using databento::Delivery;
  using databento::Encoding;
  using databento::JobState;
  using databento::JsonResponseError;
  using databento::Schema;
  using databento::SplitDuration;
  using databento::SType;
  using databento::detail::CheckedAt;
  using databento::detail::FromCheckedAtString;
  using databento::detail::FromCheckedAtStringOrNull;
  using databento::detail::ParseAt;

  if (!json.is_object()) {
    throw JsonResponseError::TypeMismatch(endpoint, "object", json);
  }
  databento::BatchJob res;
  res.id = CheckedAt(endpoint, json, "id");
  res.user_id = ParseAt<std::string>(endpoint, json, "user_id");
  res.cost_usd = ParseAt<double>(endpoint, json, "cost_usd");
  res.dataset = ParseAt<std::string>(endpoint, json, "dataset");
  res.symbols = ParseAt<std::vector<std::string>>(endpoint, json, "symbols");
  res.stype_in = FromCheckedAtString<SType>(endpoint, json, "stype_in");
  res.stype_out = FromCheckedAtString<SType>(endpoint, json, "stype_out");
  res.schema = FromCheckedAtString<Schema>(endpoint, json, "schema");
  res.start = ParseAt<std::string>(endpoint, json, "start");
  res.end = ParseAt<std::string>(endpoint, json, "end");
  res.limit = ParseAt<std::uint64_t>(endpoint, json, "limit");
  res.encoding = FromCheckedAtString<Encoding>(endpoint, json, "encoding");
  res.compression = FromCheckedAtStringOrNull<Compression>(
      endpoint, json, "compression", Compression::None);
  res.pretty_px = ParseAt<bool>(endpoint, json, "pretty_px");
  res.pretty_ts = ParseAt<bool>(endpoint, json, "pretty_ts");
  res.map_symbols = ParseAt<bool>(endpoint, json, "map_symbols");
  res.split_duration = FromCheckedAtStringOrNull<SplitDuration>(
      endpoint, json, "split_duration", SplitDuration::None);
  res.split_size = ParseAt<std::uint64_t>(endpoint, json, "split_size");
  res.split_symbols = ParseAt<bool>(endpoint, json, "split_symbols");
  res.delivery = FromCheckedAtString<Delivery>(endpoint, json, "delivery");
  res.record_count = ParseAt<std::uint64_t>(endpoint, json, "record_count");
  res.billed_size = ParseAt<std::uint64_t>(endpoint, json, "billed_size");
  res.actual_size = ParseAt<std::uint64_t>(endpoint, json, "actual_size");
  res.package_size = ParseAt<std::uint64_t>(endpoint, json, "package_size");
  res.state = FromCheckedAtString<JobState>(endpoint, json, "state");
  res.ts_received = ParseAt<std::string>(endpoint, json, "ts_received");
  res.ts_queued = ParseAt<std::string>(endpoint, json, "ts_queued");
  res.ts_process_start = ParseAt<std::string>(endpoint, json, "ts_process_start");
  res.ts_process_done = ParseAt<std::string>(endpoint, json, "ts_process_done");
  res.ts_expiration = ParseAt<std::string>(endpoint, json, "ts_expiration");
  res.progress = ParseAt<std::optional<std::uint8_t>>(endpoint, json, "progress");
  return res;
}

databento::BatchJobShort ParseShort(const std::string& endpoint,
                                    const nlohmann::json& json) {
  using databento::JobState;
  using databento::JsonResponseError;
  using databento::detail::CheckedAt;
  using databento::detail::FromCheckedAtString;
  using databento::detail::ParseAt;

  if (!json.is_object()) {
    throw JsonResponseError::TypeMismatch(endpoint, "object", json);
  }
  databento::BatchJobShort res;
  res.id = CheckedAt(endpoint, json, "id");
  res.state = FromCheckedAtString<JobState>(endpoint, json, "state");
  res.ts_received = ParseAt<std::string>(endpoint, json, "ts_received");
  return res;
}

void TryCreateDir(const std::filesystem::path& dir_name) {
  using namespace std::string_literals;
  if (dir_name.empty()) {
    return;
  }
  std::error_code ec{};
  if (std::filesystem::create_directory(dir_name, ec) || !ec) {
    // Successfully created directory or it already exists
    return;
  }
  throw databento::Exception{"Unable to create directory "s +
                             dir_name.generic_string() + ": " + ec.message()};
}

struct AlreadyDownloaded {};
using FileExistsResult = std::variant<AlreadyDownloaded, std::optional<httplib::Range>>;

FileExistsResult CheckIfFileExists(databento::ILogReceiver* log_receiver,
                                   const std::filesystem::path& output_path,
                                   std::uint64_t exp_size) {
  static constexpr auto kMethod = "Historical::CheckIfFileExists";
  std::error_code ec{};
  const auto actual_size = std::filesystem::file_size(output_path, ec);
  if (ec) {
    return std::nullopt;
  }
  if (actual_size < exp_size) {
    if (log_receiver->ShouldLog(databento::LogLevel::Debug)) {
      std::ostringstream log;
      log << '[' << kMethod << "] Found existing file, resuming download to "
          << output_path << ", previously downloaded " << actual_size
          << " bytes, total: " << exp_size << " bytes";
      log_receiver->Receive(databento::LogLevel::Debug, log.str());
    }
    return httplib::Range{actual_size, -1};
  }
  if (actual_size == exp_size) {
    if (log_receiver->ShouldLog(databento::LogLevel::Debug)) {
      std::ostringstream log;
      log << '[' << kMethod << "] Skipping download as file at " << output_path
          << " already exists and matches expected size";
      log_receiver->Receive(databento::LogLevel::Debug, log.str());
    }
    return AlreadyDownloaded{};
  }
  std::ostringstream err;
  err << "Batch file " << output_path << " already exists with size " << actual_size
      << " which is larger than expected size " << exp_size;
  throw databento::Exception{err.str()};
}

void VerifyHash(databento::ILogReceiver* log_receiver,
                const std::filesystem::path& output_path, std::string_view hash_algo,
                std::string_view exp_hash) {
  static constexpr auto kMethod = "Historical::VerifyHash";

  if (hash_algo != "sha256") {
    log_receiver->Receive(
        databento::LogLevel::Warning,
        "Skipping checksum with unsupported hash algorithm " + std::string{hash_algo});
    return;
  }
  databento::detail::Sha256Hasher hasher;
  std::vector<std::byte> buf(std::size_t{1} << 23U, std::byte{});
  databento::InFileStream file{output_path};
  while (auto read_size = file.ReadSome(buf.data(), buf.size())) {
    hasher.Update(buf.data(), read_size);
  }
  const auto hash = hasher.Finalize();
  if (hash == exp_hash) {
    if (log_receiver->ShouldLog(databento::LogLevel::Debug)) {
      std::ostringstream log;
      log << '[' << kMethod << "] Successfully verified checksum";
      log_receiver->Receive(databento::LogLevel::Debug, log.str());
    }
  } else {
    std::ostringstream log;
    log << '[' << kMethod
        << "] Downloaded file failed checksum verification, hash: " << hash
        << " expected: " << exp_hash;
    log_receiver->Receive(databento::LogLevel::Warning, log.str());
  }
}
}  // namespace

template <typename Fsm>
databento::detail::HistoricalBuilder<Fsm> Historical<Fsm>::Builder() {
  return HistoricalBuilder<Fsm>{};
}

template <typename Fsm>
Historical<Fsm>::Historical(ILogReceiver* log_receiver, std::string key,
                            HistoricalGateway gateway)
    : log_receiver_{log_receiver},
      key_{std::move(key)},
      gateway_{UrlFromGateway(gateway)},
      upgrade_policy_{Fsm::kDefaultUpgradePolicy},
      client_{log_receiver, key_, gateway_, std::nullopt} {}

template <typename Fsm>
Historical<Fsm>::Historical(ILogReceiver* log_receiver, std::string key,
                            HistoricalGateway gateway,
                            VersionUpgradePolicy upgrade_policy,
                            std::string user_agent_ext,
                            std::optional<HttpClientCallback> http_client_callback)
    : log_receiver_{log_receiver},
      key_{std::move(key)},
      gateway_{UrlFromGateway(gateway)},
      user_agent_ext_{std::move(user_agent_ext)},
      upgrade_policy_{upgrade_policy},
      client_{log_receiver, key_, gateway_, std::move(http_client_callback)} {}

template <typename Fsm>
Historical<Fsm>::Historical(ILogReceiver* log_receiver, std::string key,
                            std::string gateway, std::uint16_t port,
                            VersionUpgradePolicy upgrade_policy,
                            std::string user_agent_ext,
                            std::optional<HttpClientCallback> http_client_callback)
    : log_receiver_{log_receiver},
      key_{std::move(key)},
      gateway_{std::move(gateway)},
      user_agent_ext_{std::move(user_agent_ext)},
      upgrade_policy_{upgrade_policy},
      client_{log_receiver, key_, gateway_, port, std::move(http_client_callback)} {}

constexpr std::string_view kBatchSubmitJobEndpoint = "Historical::BatchSubmitJob";

template <typename Fsm>
databento::BatchJob Historical<Fsm>::BatchSubmitJob(
    const std::string& dataset, const std::vector<std::string>& symbols, Schema schema,
    const DateTimeRange<UnixNanos>& datetime_range) {
  return this->BatchSubmitJob(dataset, symbols, schema, datetime_range,
                              kDefaultEncoding, kDefaultCompression, {}, {}, {}, {},
                              SplitDuration::Day, {}, Delivery::Download,
                              kDefaultSTypeIn, kDefaultSTypeOut, {});
}
template <typename Fsm>
databento::BatchJob Historical<Fsm>::BatchSubmitJob(
    const std::string& dataset, const std::vector<std::string>& symbols, Schema schema,
    const DateTimeRange<std::string>& datetime_range) {
  return this->BatchSubmitJob(dataset, symbols, schema, datetime_range,
                              kDefaultEncoding, kDefaultCompression, {}, {}, {}, {},
                              SplitDuration::Day, {}, Delivery::Download,
                              kDefaultSTypeIn, kDefaultSTypeOut, {});
}
template <typename Fsm>
databento::BatchJob Historical<Fsm>::BatchSubmitJob(
    const std::string& dataset, const std::vector<std::string>& symbols, Schema schema,
    const DateTimeRange<UnixNanos>& datetime_range, Encoding encoding,
    Compression compression, bool pretty_px, bool pretty_ts, bool map_symbols,
    bool split_symbols, SplitDuration split_duration, std::uint64_t split_size,
    Delivery delivery, SType stype_in, SType stype_out, std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"start", ToString(datetime_range.start)},
      {"symbols", JoinSymbolStrings(kBatchSubmitJobEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"encoding", ToString(encoding)},
      {"compression", ToString(compression)},
      {"pretty_px", std::to_string(pretty_px)},
      {"pretty_ts", std::to_string(pretty_ts)},
      {"map_symbols", std::to_string(map_symbols)},
      {"split_symbols", std::to_string(split_symbols)},
      {"split_duration", ToString(split_duration)},
      {"delivery", ToString(delivery)},
      {"stype_in", ToString(stype_in)},
      {"stype_out", ToString(stype_out)}};
  detail::SetIfPositive(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "split_size", split_size);
  detail::SetIfPositive(&params, "limit", limit);
  return this->BatchSubmitJob(params);
}
template <typename Fsm>
databento::BatchJob Historical<Fsm>::BatchSubmitJob(
    const std::string& dataset, const std::vector<std::string>& symbols, Schema schema,
    const DateTimeRange<std::string>& datetime_range, Encoding encoding,
    Compression compression, bool pretty_px, bool pretty_ts, bool map_symbols,
    bool split_symbols, SplitDuration split_duration, std::uint64_t split_size,
    Delivery delivery, SType stype_in, SType stype_out, std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"start", datetime_range.start},
      {"symbols", JoinSymbolStrings(kBatchSubmitJobEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"encoding", ToString(encoding)},
      {"compression", ToString(compression)},
      {"pretty_px", std::to_string(pretty_px)},
      {"pretty_ts", std::to_string(pretty_ts)},
      {"map_symbols", std::to_string(map_symbols)},
      {"split_symbols", std::to_string(split_symbols)},
      {"split_duration", ToString(split_duration)},
      {"delivery", ToString(delivery)},
      {"stype_in", ToString(stype_in)},
      {"stype_out", ToString(stype_out)}};
  detail::SetIfNotEmpty(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "split_size", split_size);
  detail::SetIfPositive(&params, "limit", limit);
  return this->BatchSubmitJob(params);
}
template <typename Fsm>
databento::BatchJob Historical<Fsm>::BatchSubmitJob(const detail::HttpParams& params) {
  static const std::string kPath = ::BuildBatchPath(".submit_job");
  const nlohmann::json json = client_.PostJson(kPath, params);
  return ::Parse("BatchSubmitJob", json);
}

template <typename Fsm>
std::vector<databento::BatchJobShort> Historical<Fsm>::BatchListJobs() {
  static const std::vector<JobState> kDefaultStates = {
      JobState::Queued, JobState::Processing, JobState::Done};
  return this->BatchListJobs(kDefaultStates, UnixNanos{});
}
template <typename Fsm>
std::vector<databento::BatchJobShort> Historical<Fsm>::BatchListJobs(
    const std::vector<databento::JobState>& states, UnixNanos since) {
  detail::HttpParams params;
  detail::SetIfNotEmpty(&params, "states", states);
  detail::SetIfPositive(&params, "since", since.time_since_epoch().count());
  return this->BatchListJobs(params);
}
template <typename Fsm>
std::vector<databento::BatchJobShort> Historical<Fsm>::BatchListJobs(
    const std::vector<databento::JobState>& states, const std::string& since) {
  detail::HttpParams params;
  detail::SetIfNotEmpty(&params, "states", states);
  detail::SetIfNotEmpty(&params, "since", since);
  return this->BatchListJobs(params);
}
template <typename Fsm>
std::vector<databento::BatchJobShort> Historical<Fsm>::BatchListJobs(
    const detail::HttpParams& params) {
  static const std::string kEndpoint = "Historical::BatchListJobs";
  static const std::string kPath = ::BuildBatchPath(".list_jobs");
  const nlohmann::json json = client_.GetJson(kPath, params);
  if (!json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "array", json);
  }
  std::vector<BatchJobShort> jobs;
  std::transform(
      json.begin(), json.end(), std::back_inserter(jobs),
      [](const nlohmann::json& item) { return ::ParseShort(kEndpoint, item); });
  return jobs;
}

template <typename Fsm>
std::vector<databento::BatchFileDesc> Historical<Fsm>::BatchListFiles(
    const std::string& job_id) {
  static const std::string kEndpoint = "Historical::BatchListFiles";
  static const std::string kPath = ::BuildBatchPath(".list_files");

  const nlohmann::json json =
      client_.GetJson(kPath, detail::HttpParams{{"job_id", job_id}});
  if (!json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "array", json);
  }
  std::vector<BatchFileDesc> files;
  files.reserve(json.size());
  for (const auto& file_json : json.items()) {
    const auto& file_obj = file_json.value();
    BatchFileDesc file_desc;
    file_desc.filename = detail::ParseAt<std::string>(kEndpoint, file_obj, "filename");
    file_desc.size = detail::ParseAt<std::uint64_t>(kEndpoint, file_obj, "size");
    file_desc.hash = detail::ParseAt<std::string>(kEndpoint, file_obj, "hash");
    const auto& url_obj = detail::CheckedAt(kEndpoint, file_obj, "urls");
    file_desc.https_url = detail::ParseAt<std::string>(kEndpoint, url_obj, "https");
    file_desc.ftp_url = detail::ParseAt<std::string>(kEndpoint, url_obj, "ftp");
    files.emplace_back(file_desc);
  }
  return files;
}

template <typename Fsm>
databento::BatchJob Historical<Fsm>::BatchGetJobDetails(const std::string& job_id) {
  static const std::string kEndpoint = "Historical::BatchGetJobDetails";
  static const std::string kPath = ::BuildBatchPath(".get_job_details");

  const nlohmann::json json =
      client_.GetJson(kPath, detail::HttpParams{{"job_id", job_id}});
  return ::Parse(kEndpoint, json);
}

template <typename Fsm>
std::vector<std::filesystem::path> Historical<Fsm>::BatchDownload(
    const std::filesystem::path& output_dir, const std::string& job_id) {
  TryCreateDir(output_dir);
  const std::filesystem::path job_dir = output_dir / job_id;
  TryCreateDir(job_dir);
  const auto file_descs = BatchListFiles(job_id);
  std::vector<std::filesystem::path> paths;
  for (const auto& file_desc : file_descs) {
    std::filesystem::path output_path = job_dir / file_desc.filename;
    DownloadFile(file_desc.https_url, output_path, file_desc.hash, file_desc.size);
    paths.emplace_back(std::move(output_path));
  }
  return paths;
}
template <typename Fsm>
std::filesystem::path Historical<Fsm>::BatchDownload(
    const std::filesystem::path& output_dir, const std::string& job_id,
    const std::string& filename_to_download) {
  TryCreateDir(output_dir);
  const std::filesystem::path job_dir = output_dir / job_id;
  TryCreateDir(job_dir);
  const auto file_descs = BatchListFiles(job_id);
  const auto file_desc_it =
      std::find_if(file_descs.begin(), file_descs.end(),
                   [&filename_to_download](const BatchFileDesc& file_desc) {
                     return file_desc.filename == filename_to_download;
                   });
  if (file_desc_it == file_descs.end()) {
    throw InvalidArgumentError{"Historical::BatchDownload", "filename_to_download",
                               "Filename not found for batch job " + job_id};
  }
  std::filesystem::path output_path = job_dir / file_desc_it->filename;
  DownloadFile(file_desc_it->https_url, output_path, file_desc_it->hash,
               file_desc_it->size);
  return output_path;
}

template <typename Fsm>
void Historical<Fsm>::DownloadFile(const std::string& url,
                                   const std::filesystem::path& output_path,
                                   std::string_view hash, std::uint64_t exp_size) {
  static constexpr auto kMethod = "Historical::DownloadFile";
  // extract path from URL
  const std::string path = [&url] {
    const auto protocol_divider = url.find("://");
    if (protocol_divider == std::string::npos) {
      const auto slash = url.find_first_of('/');
      if (slash == std::string::npos) {
        throw InvalidArgumentError{kMethod, "url", "No slashes"};
      }
      return url.substr(slash);
    } else {
      const auto slash = url.find('/', protocol_divider + 3);
      if (slash == std::string::npos) {
        throw InvalidArgumentError{kMethod, "url", "No slashes"};
      }
      return url.substr(slash);
    }
  }();

  const auto delimiter_idx = hash.find(':');
  if (delimiter_idx == std::string::npos) {
    throw databento::Exception{std::string{"Unexpected hash string format: "} +
                               std::string{hash}};
  }
  const auto hash_algo = hash.substr(0, delimiter_idx);
  const auto exp_hash = hash.substr(delimiter_idx + 1);

  std::ostringstream ss;
  ss << '[' << kMethod << "] Downloading batch file " << path << " to " << output_path;
  log_receiver_->Receive(LogLevel::Info, ss.str());

  constexpr auto kMaxRetries = 5;
  auto retry = 0;
  while (true) {
    const auto exists_res = ::CheckIfFileExists(log_receiver_, output_path, exp_size);
    if (std::holds_alternative<AlreadyDownloaded>(exists_res)) {
      break;
    }
    detail::HttpHeaders http_headers;
    const auto opt_range = std::get<std::optional<httplib::Range>>(exists_res);
    if (opt_range) {
      auto [key, val] = httplib::make_range_header({*opt_range});
      http_headers.emplace(std::move(key), std::move(val));
    }
    std::optional<OutFileStream> out_file;
    try {
      this->client_.GetRawStream(
          path, http_headers,
          [this, &opt_range, &out_file, &output_path](int status) {
            std::ios::openmode mode = std::ios::binary;
            if (opt_range && status == 206) {
              mode |= std::ios::app;
            } else if (opt_range) {
              std::ostringstream log;
              log << '[' << kMethod << "] Restarting download of " << output_path
                  << ", expected HTTP 206 for a range request but received " << status;
              log_receiver_->Receive(LogLevel::Warning, log.str());
            }
            out_file.emplace(output_path, mode);
          },
          [&out_file](const char* data, std::size_t length) {
            out_file->WriteAll(reinterpret_cast<const std::byte*>(data), length);
            return true;
          });
    } catch (const databento::Exception& exc) {
      retry += 1;
      if (retry == kMaxRetries) {
        throw;
      }
      ss.str("");
      ss << '[' << kMethod << "] Retrying download attempt " << retry + 1 << " after "
         << exc.what();
      log_receiver_->Receive(LogLevel::Error, ss.str());
      continue;
    }

    if (log_receiver_->ShouldLog(LogLevel::Debug)) {
      ss.str("");
      ss << '[' << kMethod << ']' << " Completed download of " << path;
      log_receiver_->Receive(LogLevel::Debug, ss.str());
    }
    break;
  }
  ::VerifyHash(log_receiver_, output_path, hash_algo, exp_hash);
}

template <typename Fsm>
std::vector<databento::PublisherDetail> Historical<Fsm>::MetadataListPublishers() {
  static const std::string kEndpoint = "Historical::MetadataListPublishers";
  static const std::string kPath = ::BuildMetadataPath(".list_publishers");
  const nlohmann::json json = client_.GetJson(kPath, detail::HttpParams{});
  if (!json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "array", json);
  }
  std::vector<PublisherDetail> publisher_details;
  for (const auto& detail_json : json) {
    if (!detail_json.is_object()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "object", detail_json);
    }
    const auto id =
        detail::ParseAt<std::uint16_t>(kEndpoint, detail_json, "publisher_id");
    auto dataset = detail::ParseAt<std::string>(kEndpoint, detail_json, "dataset");
    auto venue = detail::ParseAt<std::string>(kEndpoint, detail_json, "venue");
    auto description =
        detail::ParseAt<std::string>(kEndpoint, detail_json, "description");
    publisher_details.emplace_back(PublisherDetail{
        id, std::move(dataset), std::move(venue), std::move(description)});
  }
  return publisher_details;
}

template <typename Fsm>
std::vector<std::string> Historical<Fsm>::MetadataListDatasets() {
  return this->MetadataListDatasets(DateRange{{}});
}
template <typename Fsm>
std::vector<std::string> Historical<Fsm>::MetadataListDatasets(
    const DateRange& date_range) {
  static const std::string kEndpoint = "Historical::MetadataListDatasets";
  static const std::string kPath = ::BuildMetadataPath(".list_datasets");
  detail::HttpParams params{};
  detail::SetIfNotEmpty(&params, "start_date", date_range.start);
  detail::SetIfNotEmpty(&params, "end_date", date_range.end);
  const nlohmann::json json = client_.GetJson(kPath, params);
  if (!json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "array", json);
  }
  std::vector<std::string> datasets;
  datasets.reserve(json.size());
  for (const auto& item : json.items()) {
    if (!item.value().is_string()) {
      // `key()` in an array is the index
      throw JsonResponseError::TypeMismatch(kEndpoint, "string", item.key(),
                                            item.value());
    }
    datasets.emplace_back(item.value());
  }
  return datasets;
}

template <typename Fsm>
std::vector<databento::Schema> Historical<Fsm>::MetadataListSchemas(
    const std::string& dataset) {
  static const std::string kEndpoint = "Historical::MetadataListSchemas";
  static const std::string kPath = ::BuildMetadataPath(".list_schemas");
  const nlohmann::json json = client_.GetJson(kPath, {{"dataset", dataset}});
  if (!json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "array", json);
  }
  std::vector<Schema> schemas;
  schemas.reserve(json.size());
  for (const auto& item : json.items()) {
    if (!item.value().is_string()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "string", item.key(),
                                            item.value());
    }
    schemas.emplace_back(FromString<Schema>(item.value()));
  }
  return schemas;
}

template <typename Fsm>
std::vector<databento::FieldDetail> Historical<Fsm>::MetadataListFields(
    Encoding encoding, Schema schema) {
  return this->MetadataListFields(encoding, schema, "");
}

template <typename Fsm>
std::vector<databento::FieldDetail> Historical<Fsm>::MetadataListFields(
    Encoding encoding, Schema schema, const std::string& dataset) {
  static const std::string kEndpoint = "Historical::MetadataListFields";
  static const std::string kPath = ::BuildMetadataPath(".list_fields");
  detail::HttpParams params{{"encoding", ToString(encoding)},
                            {"schema", ToString(schema)}};

  detail::SetIfNotEmpty(&params, "dataset", dataset);

  const nlohmann::json json = client_.GetJson(kPath, params);

  if (!json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "array", json);
  }
  std::vector<FieldDetail> field_details;
  for (const auto& detail_json : json) {
    if (!detail_json.is_object()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "object", detail_json);
    }
    auto name = detail::ParseAt<std::string>(kEndpoint, detail_json, "name");
    auto type = detail::ParseAt<std::string>(kEndpoint, detail_json, "type");
    field_details.emplace_back(FieldDetail{std::move(name), std::move(type)});
  }
  return field_details;
}

template <typename Fsm>
std::vector<databento::UnitPricesForMode> Historical<Fsm>::MetadataListUnitPrices(
    const std::string& dataset) {
  static const std::string kEndpoint = "Historical::MetadataListUnitPrices";
  static const std::string kPath = ::BuildMetadataPath(".list_unit_prices");
  const nlohmann::json json =
      client_.GetJson(kPath, detail::HttpParams{{"dataset", dataset}});
  if (!json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "array", json);
  }
  std::vector<UnitPricesForMode> res;
  for (const auto& mode_json : json) {
    if (!mode_json.is_object()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "object", mode_json);
    }
    const auto mode =
        detail::FromCheckedAtString<FeedMode>(kEndpoint, mode_json, "mode");
    std::map<Schema, double> unit_prices;
    const auto unit_prices_json =
        detail::CheckedAt(kEndpoint, mode_json, "unit_prices");
    if (!unit_prices_json.is_object()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "nested object",
                                            unit_prices_json);
    }
    for (const auto& schema_json : unit_prices_json.items()) {
      if (!schema_json.value().is_number()) {
        throw JsonResponseError::TypeMismatch(kEndpoint, "nested number",
                                              schema_json.key(), schema_json.value());
      }
      unit_prices.emplace(FromString<Schema>(schema_json.key()), schema_json.value());
    }
    res.emplace_back(UnitPricesForMode{mode, std::move(unit_prices)});
  }
  return res;
}

template <typename Fsm>
std::vector<databento::DatasetConditionDetail>
Historical<Fsm>::MetadataGetDatasetCondition(const std::string& dataset) {
  return MetadataGetDatasetCondition(detail::HttpParams{{"dataset", dataset}});
}

template <typename Fsm>
std::vector<databento::DatasetConditionDetail>
Historical<Fsm>::MetadataGetDatasetCondition(const std::string& dataset,
                                             const DateRange& date_range) {
  detail::HttpParams params{{"dataset", dataset}, {"start_date", date_range.start}};
  detail::SetIfNotEmpty(&params, "end_date", date_range.end);
  return MetadataGetDatasetCondition(params);
}

template <typename Fsm>
std::vector<databento::DatasetConditionDetail>
Historical<Fsm>::MetadataGetDatasetCondition(const detail::HttpParams& params) {
  static const std::string kEndpoint = "Historical::MetadataGetDatasetCondition";
  static const std::string kPath = ::BuildMetadataPath(".get_dataset_condition");
  const nlohmann::json json = client_.GetJson(kPath, params);
  if (!json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "array", json);
  }
  std::vector<DatasetConditionDetail> details;
  details.reserve(json.size());
  for (const auto& detail_json : json) {
    if (!detail_json.is_object()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "object", detail_json);
    }
    auto date = detail::ParseAt<std::string>(kEndpoint, detail_json, "date");
    const auto condition = detail::FromCheckedAtString<DatasetCondition>(
        kEndpoint, detail_json, "condition");
    auto last_modified_date = detail::ParseAt<std::optional<std::string>>(
        kEndpoint, detail_json, "last_modified_date");
    details.emplace_back(DatasetConditionDetail{std::move(date), condition,
                                                std::move(last_modified_date)});
  }
  return details;
}

template <typename Fsm>
databento::DatasetRange Historical<Fsm>::MetadataGetDatasetRange(
    const std::string& dataset) {
  static const std::string kEndpoint = "Historical::GetDatasetRange";
  static const std::string kPath = ::BuildMetadataPath(".get_dataset_range");
  const nlohmann::json json = client_.GetJson(kPath, {{"dataset", dataset}});
  if (!json.is_object()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "object", json);
  }
  const auto& schema_json = detail::CheckedAt(kEndpoint, json, "schema");
  if (!schema_json.is_object()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "schema object", json);
  }
  std::map<Schema, DateTimeRange<std::string>> range_by_schema;
  for (const auto& schema_item : schema_json.items()) {
    if (!schema_item.value().is_object()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "nested schema object", json);
    }
    auto start = detail::ParseAt<std::string>(kEndpoint, schema_item.value(), "start");
    auto end = detail::ParseAt<std::string>(kEndpoint, schema_item.value(), "end");
    range_by_schema.emplace(
        FromString<Schema>(schema_item.key()),
        DateTimeRange<std::string>{std::move(start), std::move(end)});
  }
  return DatasetRange{detail::ParseAt<std::string>(kEndpoint, json, "start"),
                      detail::ParseAt<std::string>(kEndpoint, json, "end"),
                      std::move(range_by_schema)};
}

constexpr std::string_view kMetadataGetRecordCountEndpoint =
    "Historical::MetadataGetRecordCount";

template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetRecordCount(
    const std::string& dataset, const DateTimeRange<UnixNanos>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema) {
  return this->MetadataGetRecordCount(dataset, datetime_range, symbols, schema,
                                      kDefaultSTypeIn, {});
}
template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetRecordCount(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema) {
  return this->MetadataGetRecordCount(dataset, datetime_range, symbols, schema,
                                      kDefaultSTypeIn, {});
}
template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetRecordCount(
    const std::string& dataset, const DateTimeRange<UnixNanos>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"start", ToString(datetime_range.start)},
      {"symbols", JoinSymbolStrings(kMetadataGetRecordCountEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)}};
  detail::SetIfPositive(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->MetadataGetRecordCount(params);
}
template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetRecordCount(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"start", datetime_range.start},
      {"symbols", JoinSymbolStrings(kMetadataGetRecordCountEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)}};
  detail::SetIfNotEmpty(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->MetadataGetRecordCount(params);
}
template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetRecordCount(
    const detail::HttpParams& params) {
  static const std::string kPath = ::BuildMetadataPath(".get_record_count");
  const nlohmann::json json = client_.PostJson(kPath, params);
  if (!json.is_number_unsigned()) {
    throw JsonResponseError::TypeMismatch("Historical::MetadataGetRecordCount",
                                          "unsigned number", json);
  }
  return json;
}

constexpr std::string_view kMetadataGetBillableSizeEndpoint =
    "Historical::MetadataGetBillableSize";

template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetBillableSize(
    const std::string& dataset, const DateTimeRange<UnixNanos>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema) {
  return this->MetadataGetBillableSize(dataset, datetime_range, symbols, schema,
                                       kDefaultSTypeIn, {});
}
template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetBillableSize(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema) {
  return this->MetadataGetBillableSize(dataset, datetime_range, symbols, schema,
                                       kDefaultSTypeIn, {});
}
template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetBillableSize(

    const std::string& dataset, const DateTimeRange<UnixNanos>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"start", ToString(datetime_range.start)},
      {"symbols", JoinSymbolStrings(kMetadataGetBillableSizeEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)}};
  detail::SetIfPositive(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->MetadataGetBillableSize(params);
}
template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetBillableSize(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"start", datetime_range.start},
      {"symbols", JoinSymbolStrings(kMetadataGetBillableSizeEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)}};
  detail::SetIfNotEmpty(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->MetadataGetBillableSize(params);
}
template <typename Fsm>
std::uint64_t Historical<Fsm>::MetadataGetBillableSize(
    const detail::HttpParams& params) {
  static const std::string kPath = ::BuildMetadataPath(".get_billable_size");
  const nlohmann::json json = client_.PostJson(kPath, params);
  if (!json.is_number_unsigned()) {
    throw JsonResponseError::TypeMismatch("Historical::MetadataGetBillableSize",
                                          "unsigned number", json);
  }
  return json;
}

constexpr std::string_view kMetadataGetCostEndpoint = "Historical::MetadataGetCost";

template <typename Fsm>
double Historical<Fsm>::MetadataGetCost(const std::string& dataset,
                                        const DateTimeRange<UnixNanos>& datetime_range,
                                        const std::vector<std::string>& symbols,
                                        Schema schema) {
  return this->MetadataGetCost(dataset, datetime_range, symbols, schema,
                               kDefaultSTypeIn, {});
}
template <typename Fsm>
double Historical<Fsm>::MetadataGetCost(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema) {
  return this->MetadataGetCost(dataset, datetime_range, symbols, schema,
                               kDefaultSTypeIn, {});
}
template <typename Fsm>
double Historical<Fsm>::MetadataGetCost(const std::string& dataset,
                                        const DateTimeRange<UnixNanos>& datetime_range,
                                        const std::vector<std::string>& symbols,
                                        Schema schema, SType stype_in,
                                        std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"start", ToString(datetime_range.start)},
      {"symbols", JoinSymbolStrings(kMetadataGetCostEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)}};
  detail::SetIfPositive(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->MetadataGetCost(params);
}
template <typename Fsm>
double Historical<Fsm>::MetadataGetCost(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"start", datetime_range.start},
      {"symbols", JoinSymbolStrings(kMetadataGetCostEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)}};
  detail::SetIfNotEmpty(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->MetadataGetCost(params);
}
template <typename Fsm>
double Historical<Fsm>::MetadataGetCost(const detail::HttpParams& params) {
  static const std::string kPath = ::BuildMetadataPath(".get_cost");
  const nlohmann::json json = client_.PostJson(kPath, params);
  if (!json.is_number()) {
    throw JsonResponseError::TypeMismatch("Historical::MetadataGetCost", "number",
                                          json);
  }
  return json;
}

template <typename Fsm>
databento::SymbologyResolution Historical<Fsm>::SymbologyResolve(
    const std::string& dataset, const std::vector<std::string>& symbols, SType stype_in,
    SType stype_out, const DateRange& date_range) {
  static const std::string kEndpoint = "Historical::SymbologyResolve";
  static const std::string kPath = ::BuildSymbologyPath(".resolve");
  detail::HttpParams params{{"dataset", dataset},
                            {"start_date", date_range.start},
                            {"symbols", JoinSymbolStrings(kEndpoint, symbols)},
                            {"stype_in", ToString(stype_in)},
                            {"stype_out", ToString(stype_out)}};
  detail::SetIfNotEmpty(&params, "end_date", date_range.end);
  const nlohmann::json json = client_.PostJson(kPath, params);
  if (!json.is_object()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "object", json);
  }
  const auto& mappings_json = detail::CheckedAt(kEndpoint, json, "result");
  const auto& partial_json = detail::CheckedAt(kEndpoint, json, "partial");
  const auto& not_found_json = detail::CheckedAt(kEndpoint, json, "not_found");
  SymbologyResolution res{{}, {}, {}, stype_in, stype_out};
  if (!mappings_json.is_object()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "mappings object", mappings_json);
  }
  res.mappings.reserve(mappings_json.size());
  for (const auto& mapping : mappings_json.items()) {
    const auto& mapping_json = mapping.value();
    if (!mapping_json.is_array()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "array", mapping.key(),
                                            mapping_json);
    }
    std::vector<MappingInterval> mapping_intervals;
    std::transform(
        mapping_json.begin(), mapping_json.end(), std::back_inserter(mapping_intervals),
        [](const nlohmann::json& interval_json) {
          return MappingInterval{
              detail::ParseAt<date::year_month_day>(kEndpoint, interval_json, "d0"),
              detail::ParseAt<date::year_month_day>(kEndpoint, interval_json, "d1"),
              detail::CheckedAt(kEndpoint, interval_json, "s"),
          };
        });
    res.mappings.emplace(mapping.key(), std::move(mapping_intervals));
  }
  if (!partial_json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "partial array", partial_json);
  }
  res.partial.reserve(partial_json.size());
  for (const auto& symbol : partial_json.items()) {
    if (!symbol.value().is_string()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "nested string", symbol.key(),
                                            symbol.value());
    }
    res.partial.emplace_back(symbol.value());
  }
  if (!not_found_json.is_array()) {
    throw JsonResponseError::TypeMismatch(kEndpoint, "not_found array", not_found_json);
  }
  res.not_found.reserve(not_found_json.size());
  for (const auto& symbol : not_found_json.items()) {
    if (!symbol.value().is_string()) {
      throw JsonResponseError::TypeMismatch(kEndpoint, "nested string", symbol.key(),
                                            symbol.value());
    }
    res.not_found.emplace_back(symbol.value());
  }
  return res;
}

constexpr std::string_view kTimeseriesGetRangeEndpoint =
    "Historical::TimeseriesGetRange";

static const std::string& TimeseriesGetRangePath() {
  static const std::string kPath = ::BuildTimeseriesPath(".get_range");
  return kPath;
}

template <typename Fsm>
void Historical<Fsm>::TimeseriesGetRange(const std::string& dataset,
                                         const DateTimeRange<UnixNanos>& datetime_range,
                                         const std::vector<std::string>& symbols,
                                         Schema schema,
                                         const RecordCallback& record_callback) {
  this->TimeseriesGetRange(dataset, datetime_range, symbols, schema, kDefaultSTypeIn,
                           kDefaultSTypeOut, {}, {}, record_callback);
}
template <typename Fsm>
void Historical<Fsm>::TimeseriesGetRange(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema,
    const RecordCallback& record_callback) {
  this->TimeseriesGetRange(dataset, datetime_range, symbols, schema, kDefaultSTypeIn,
                           kDefaultSTypeOut, {}, {}, record_callback);
}
template <typename Fsm>
void Historical<Fsm>::TimeseriesGetRange(const std::string& dataset,
                                         const DateTimeRange<UnixNanos>& datetime_range,
                                         const std::vector<std::string>& symbols,
                                         Schema schema, SType stype_in, SType stype_out,
                                         std::uint64_t limit,
                                         const MetadataCallback& metadata_callback,
                                         const RecordCallback& record_callback) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"encoding", "dbn"},
      {"compression", "zstd"},
      {"start", ToString(datetime_range.start)},
      {"symbols", JoinSymbolStrings(kTimeseriesGetRangeEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)},
      {"stype_out", ToString(stype_out)}};
  detail::SetIfPositive(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);

  this->TimeseriesGetRange(params, metadata_callback, record_callback);
}
template <typename Fsm>
void Historical<Fsm>::TimeseriesGetRange(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    SType stype_out, std::uint64_t limit, const MetadataCallback& metadata_callback,
    const RecordCallback& record_callback) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"encoding", "dbn"},
      {"compression", "zstd"},
      {"start", datetime_range.start},
      {"symbols", JoinSymbolStrings(kTimeseriesGetRangeEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)},
      {"stype_out", ToString(stype_out)}};
  detail::SetIfNotEmpty(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);

  this->TimeseriesGetRange(params, metadata_callback, record_callback);
}

enum class DecoderState : std::uint8_t {
  Init,
  Metadata,
  Records,
};
template <typename Fsm>
void Historical<Fsm>::TimeseriesGetRange(const detail::HttpParams& params,
                                         const MetadataCallback& metadata_callback,
                                         const RecordCallback& record_callback) {
  detail::DbnBufferDecoder<Fsm> decoder{upgrade_policy_, metadata_callback,
                                        record_callback};

  bool early_exit = false;
  this->client_.PostRawStream(
      TimeseriesGetRangePath(), params,
      [&decoder, &early_exit](const char* data, std::size_t length) mutable {
        if (decoder.Process(data, length) == KeepGoing::Continue) {
          return true;
        }
        early_exit = true;
        return false;
      });
  if (!early_exit && decoder.UnreadBytes() > 0) {
    std::ostringstream ss;
    ss << "[Historical::TimeseriesGetRange] Partial or incomplete record "
          "remaining of "
       << decoder.UnreadBytes() << " bytes";
    log_receiver_->Receive(LogLevel::Warning, ss.str());
  }
}

template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRange(
    const std::string& dataset, const DateTimeRange<UnixNanos>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema) {
  return this->TimeseriesGetRange(dataset, datetime_range, symbols, schema,
                                  kDefaultSTypeIn, kDefaultSTypeOut, {});
}
template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRange(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema) {
  return this->TimeseriesGetRange(dataset, datetime_range, symbols, schema,
                                  kDefaultSTypeIn, kDefaultSTypeOut, {});
}
template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRange(
    const std::string& dataset, const DateTimeRange<UnixNanos>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    SType stype_out, std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"encoding", "dbn"},
      {"compression", "zstd"},
      {"start", ToString(datetime_range.start)},
      {"symbols", JoinSymbolStrings(kTimeseriesGetRangeEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)},
      {"stype_out", ToString(stype_out)}};
  detail::SetIfPositive(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->TimeseriesGetRange(params);
}
template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRange(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    SType stype_out, std::uint64_t limit) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"encoding", "dbn"},
      {"compression", "zstd"},
      {"start", datetime_range.start},
      {"symbols", JoinSymbolStrings(kTimeseriesGetRangeEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)},
      {"stype_out", ToString(stype_out)}};
  detail::SetIfNotEmpty(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->TimeseriesGetRange(params);
}
template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRange(
    const detail::HttpParams& params) {
  auto stream = client_.OpenPostStream(TimeseriesGetRangePath(), params);
  return detail::DbnStore<Fsm>{log_receiver_, std::move(stream), upgrade_policy_};
}

constexpr std::string_view kTimeseriesGetRangeToFileEndpoint =
    "Historical::TimeseriesGetRangeToFile";

template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRangeToFile(
    const std::string& dataset, const DateTimeRange<UnixNanos>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema,
    const std::filesystem::path& file_path) {
  return this->TimeseriesGetRangeToFile(dataset, datetime_range, symbols, schema,
                                        kDefaultSTypeIn, kDefaultSTypeOut, {},
                                        file_path);
}
template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRangeToFile(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema,
    const std::filesystem::path& file_path) {
  return this->TimeseriesGetRangeToFile(dataset, datetime_range, symbols, schema,
                                        kDefaultSTypeIn, kDefaultSTypeOut, {},
                                        file_path);
}
template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRangeToFile(
    const std::string& dataset, const DateTimeRange<UnixNanos>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    SType stype_out, std::uint64_t limit, const std::filesystem::path& file_path) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"encoding", "dbn"},
      {"compression", "zstd"},
      {"start", ToString(datetime_range.start)},
      {"symbols", JoinSymbolStrings(kTimeseriesGetRangeToFileEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)},
      {"stype_out", ToString(stype_out)}};
  detail::SetIfPositive(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->TimeseriesGetRangeToFile(params, file_path);
}
template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRangeToFile(
    const std::string& dataset, const DateTimeRange<std::string>& datetime_range,
    const std::vector<std::string>& symbols, Schema schema, SType stype_in,
    SType stype_out, std::uint64_t limit, const std::filesystem::path& file_path) {
  detail::HttpParams params{
      {"dataset", dataset},
      {"encoding", "dbn"},
      {"compression", "zstd"},
      {"start", datetime_range.start},
      {"symbols", JoinSymbolStrings(kTimeseriesGetRangeToFileEndpoint, symbols)},
      {"schema", ToString(schema)},
      {"stype_in", ToString(stype_in)},
      {"stype_out", ToString(stype_out)}};
  detail::SetIfNotEmpty(&params, "end", datetime_range.end);
  detail::SetIfPositive(&params, "limit", limit);
  return this->TimeseriesGetRangeToFile(params, file_path);
}
template <typename Fsm>
databento::detail::DbnStore<Fsm> Historical<Fsm>::TimeseriesGetRangeToFile(
    const detail::HttpParams& params, const std::filesystem::path& file_path) {
  {
    OutFileStream out_file{file_path};
    this->client_.PostRawStream(TimeseriesGetRangePath(), params,
                                [&out_file](const char* data, std::size_t length) {
                                  out_file.WriteAll(
                                      reinterpret_cast<const std::byte*>(data), length);
                                  return true;
                                });
  }  // Flush out_file
  return detail::DbnStore<Fsm>{log_receiver_, file_path, upgrade_policy_};
}

using databento::detail::HistoricalBuilder;

template <typename Fsm>
HistoricalBuilder<Fsm>& HistoricalBuilder<Fsm>::SetKeyFromEnv() {
  char const* env_key = std::getenv("DATABENTO_API_KEY");
  if (env_key == nullptr) {
    throw Exception{"Expected environment variable DATABENTO_API_KEY to be set"};
  }
  return this->SetKey(env_key);
}

template <typename Fsm>
HistoricalBuilder<Fsm>& HistoricalBuilder<Fsm>::SetKey(std::string key) {
  key_ = std::move(key);
  return *this;
}

template <typename Fsm>
HistoricalBuilder<Fsm>& HistoricalBuilder<Fsm>::SetGateway(HistoricalGateway gateway) {
  gateway_ = gateway;
  return *this;
}

template <typename Fsm>
HistoricalBuilder<Fsm>& HistoricalBuilder<Fsm>::SetLogReceiver(
    ILogReceiver* log_receiver) {
  log_receiver_ = log_receiver;
  return *this;
}

template <typename Fsm>
HistoricalBuilder<Fsm>& HistoricalBuilder<Fsm>::SetUpgradePolicy(
    VersionUpgradePolicy upgrade_policy) {
  upgrade_policy_ = upgrade_policy;
  return *this;
}

template <typename Fsm>
HistoricalBuilder<Fsm>& HistoricalBuilder<Fsm>::SetAddress(std::string gateway,
                                                           std::uint16_t port) {
  gateway_override_ = std::move(gateway);
  port_ = port;
  return *this;
}

template <typename Fsm>
HistoricalBuilder<Fsm>& HistoricalBuilder<Fsm>::ExtendUserAgent(std::string extension) {
  user_agent_ext_ = std::move(extension);
  return *this;
}

template <typename Fsm>
HistoricalBuilder<Fsm>& HistoricalBuilder<Fsm>::SetHttpClientConfig(
    HttpClientCallback callback) {
  http_client_callback_ = std::move(callback);
  return *this;
}

template <typename Fsm>
Historical<Fsm> HistoricalBuilder<Fsm>::Build() {
  if (key_.empty()) {
    throw Exception{"'key' is unset"};
  }
  if (log_receiver_ == nullptr) {
    log_receiver_ = databento::ILogReceiver::Default();
  }
  const auto upgrade_policy = upgrade_policy_.value_or(Fsm::kDefaultUpgradePolicy);
  if (gateway_override_.empty()) {
    return Historical<Fsm>{log_receiver_,   key_,
                           gateway_,        upgrade_policy,
                           user_agent_ext_, http_client_callback_};
  }
  return Historical<Fsm>{log_receiver_,        key_,
                         gateway_override_,    port_,
                         upgrade_policy,       user_agent_ext_,
                         http_client_callback_};
}

namespace databento {
template class detail::Historical<detail::DbnFsm>;
template class detail::Historical<v4::detail::DbnFsm>;
template class detail::HistoricalBuilder<detail::DbnFsm>;
template class detail::HistoricalBuilder<v4::detail::DbnFsm>;
}  // namespace databento
