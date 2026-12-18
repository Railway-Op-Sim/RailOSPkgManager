#pragma once

#include <curl/curl.h>
#include <filesystem>
#include <optional>
#include <system_error>

namespace railos_package_manager {
enum class FileRemovalError {
  RailwayFileFailed,
  MetadataFileFailed,
  TimetableFileFailed,
  SessionFileFailed,
  ImageFileFailed,
  GraphicFileFailed,
  DataDirFailed
};

enum class ConfigurationError {
  RailOSNotFound,
  NoWritableLocation,
  WriteError,
  ReadError,
  InvalidOptionError
};

enum class ProjectReadError {
  NoMetadata,
  InvalidMetadata,
  DirectoryScanFailure,
  NoHash,
};

struct ProjectRetrievalError {
  ProjectReadError kind{};
  std::optional<std::string> identifier;
  std::optional<std::string> error_msg;
};

struct ConfigurationIOError {
  ConfigurationError kind{};
  std::optional<std::filesystem::path> path{std::nullopt};
  std::optional<std::error_code> code{std::nullopt};
  std::optional<std::string> option{std::nullopt};
};

struct UninstallError {
  FileRemovalError kind{};
  std::filesystem::path path{};
  std::error_code code{};
};

struct GitHubDownloadError {
  std::string error;
  std::string url{};
};

}; // namespace railos_package_manager
