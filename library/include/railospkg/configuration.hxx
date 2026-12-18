#pragma once
#include <expected>
#include <filesystem>

#include <optional>
#include <railospkg/error.hxx>
#include <railospkg/system.hxx>

namespace railos_package_manager {

struct Configuration {
  std::optional<std::filesystem::path> railos_location{std::nullopt};
  std::expected<std::filesystem::path, ConfigurationIOError> write();
  std::expected<std::filesystem::path, ConfigurationIOError> read();
  bool read_option_(std::vector<std::string> option);
};

}; // namespace railos_package_manager
