#pragma once

#include "railostools/country_codes.hxx"
#include <array>
#include <cstddef>
#include <curl/curl.h>
#include <digestpp.hpp>
#include <expected>
#include <filesystem>
#include <fstream>
#include <future>
#include <memory>
#include <numeric>
#include <railospkg/error.hxx>
#include <railostools/metadata.hxx>
#include <ranges>
#include <system_error>
#include <unordered_map>
#include <vector>
#include <zip.h>

namespace railos_package_manager {

inline constexpr std::string_view RAILOS_PKG_MANAGER_CONFIG_FILE =
    "railos_package_manager.cfg";

inline constexpr std::array<std::string_view, 7> COMPONENT_DIRECTORIES = {
    "Program timetables", "Railways",      "Sessions", "Images",
    "Graphics",           "Documentation", "Metadata"};

inline size_t download_write_file_(void *ptr, size_t size, size_t nmemb,
                                   FILE *stream) {
  return fwrite(ptr, size, nmemb, stream);
}

inline std::string os_env(const char *env_var) {
  if (const char *val = std::getenv(env_var); val && *val) {
    return val;
  }
  return {};
}

const std::expected<std::filesystem::path, std::string> &cache_file_path();

std::expected<std::optional<std::filesystem::path>, std::string>
find_metadata_(const std::filesystem::path &project_dir);

std::expected<std::vector<std::filesystem::path>, UninstallError>
uninstall(const std::filesystem::path &railos_location,
          RailOSTools::Metadata metadata);

std::expected<std::filesystem::path, std::string>
download_zip_(std::string_view download_url, std::filesystem::path destination);

std::pair<std::string, std::optional<std::string>>
zip_file_name_(std::string_view project_name, std::string_view reference);

std::expected<std::filesystem::path, GitHubDownloadError>
fetch_from_github_(std::string_view repository_path, std::string_view reference,
                   bool is_branch = false);

std::expected<
    std::pair<std::filesystem::path, std::vector<std::filesystem::path>>,
    std::string>
unzip_package_(const std::filesystem::path &zip_file,
               const std::filesystem::path &destination);

std::expected<std::filesystem::path, std::string>
install_project_files_(const std::filesystem::path &unzip_directory,
                       const std::filesystem::path &railos_loc);

std::expected<std::vector<std::filesystem::path>, std::string>
install_application_(const std::filesystem::path &unzip_directory,
                     const std::filesystem::path &railos_loc);

std::expected<std::string, std::string>
hash_project_(const std::filesystem::path &metadata_file);

std::expected<std::string, std::string>
install_local_project(const std::filesystem::path &zip_file,
                      const std::filesystem::path &railos_location);

std::expected<std::string, std::string> install_github_project(
    std::string_view repository_path, std::string_view reference,
    const std::filesystem::path &railos_location, bool is_branch = false);

std::expected<std::filesystem::path, std::string> create_local_cache();

std::expected<std::filesystem::path, std::string>
store_hash_(std::string_view project_name, std::string_view hash);

std::expected<std::string, std::string>
read_hash_(std::string_view project_name);

std::expected<std::unordered_map<std::string, RailOSTools::Metadata>,
              ProjectRetrievalError>
get_installed(const std::filesystem::path &railos_loc,
              bool terminate_on_entry_fail = true);

}; // namespace railos_package_manager
