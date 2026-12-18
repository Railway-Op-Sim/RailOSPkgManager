#include "railospkg/error.hxx"
#include <expected>
#include <railospkg/configuration.hxx>

namespace railos_package_manager {
bool Configuration::read_option_(std::vector<std::string> option) {
  if (option[0] == "railos_location") {
    railos_location = option[1];
    return true;
  }
  return false;
}

std::expected<std::filesystem::path, ConfigurationIOError>
Configuration::write() {
  const auto cache_file_{cache_file_path()};
  if (!cache_file_.has_value()) {
    return std::unexpected<ConfigurationIOError>(
        ConfigurationError::NoWritableLocation);
  }
  if (!railos_location.has_value()) {
    return std::unexpected<ConfigurationIOError>(
        ConfigurationIOError{ConfigurationError::RailOSNotFound});
  }

  if (!std::filesystem::exists(cache_file_.value().parent_path())) {
    std::error_code error_code_;
    std::filesystem::create_directories(cache_file_.value().parent_path(),
                                        error_code_);

    if (error_code_) {
      return std::unexpected<ConfigurationIOError>(
          ConfigurationIOError{ConfigurationError::WriteError,
                               cache_file_.value().parent_path(), error_code_});
    }
  }

  std::ofstream out_file_(cache_file_.value());

  out_file_ << "railos_location=" << railos_location.value().generic_string();

  return cache_file_.value();
}
std::expected<std::filesystem::path, ConfigurationIOError>
Configuration::read() {
  const auto cache_file_{cache_file_path()};
  if (!cache_file_.has_value()) {
    return std::unexpected<ConfigurationIOError>(
        ConfigurationError::NoWritableLocation);
  }
  if (std::filesystem::exists(cache_file_.value())) {
    std::ifstream in_file_{cache_file_.value()};
    std::string file_line_;
    while (std::getline(in_file_, file_line_)) {

      auto view = file_line_ | std::views::split('=') |
                  std::views::transform([](auto sub) {
                    return std::string(sub.begin(), sub.end());
                  });

      const std::vector<std::string> line_read_(view.begin(), view.end());

      if (line_read_.size() != 2) {
        return std::unexpected<ConfigurationIOError>(ConfigurationIOError{
            .kind = ConfigurationError::InvalidOptionError,
            .path = cache_file_.value(),
            .code = std::nullopt,
            .option = (line_read_.empty())
                          ? std::nullopt
                          : std::make_optional<std::string>(line_read_[0])});
      }
      if (!read_option_(line_read_)) {
        return std::unexpected<ConfigurationIOError>(
            ConfigurationIOError{.kind = ConfigurationError::InvalidOptionError,
                                 .path = cache_file_.value(),
                                 .code = std::nullopt,
                                 .option = line_read_[0]});
      }
    }
  }

  return cache_file_.value();
}
}; // namespace railos_package_manager
