#include "railospkg/error.hxx"
#include "railostools/metadata.hxx"
#include <expected>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <ostream>
#include <railospkg/system.hxx>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace railos_package_manager {
const std::expected<std::filesystem::path, std::string> &cache_file_path() {
  static const std::expected<std::filesystem::path, std::string> out_path_ =
      []() -> std::expected<std::filesystem::path, std::string> {
    if (const std::string custom_path =
            os_env("RAILOS_PKG_MANAGER_CONFIG_FILE");
        !custom_path.empty()) {
      return std::filesystem::path(custom_path);
    }
    if (const std::string win_local_app_data = os_env("LOCALAPPDATA");
        !win_local_app_data.empty()) {
      return std::filesystem::path(win_local_app_data) / "railospkg_manager" /
             RAILOS_PKG_MANAGER_CONFIG_FILE;
    }
    if (const std::string xdg_local_app_data = os_env("XDG_CONFIG_HOME");
        !xdg_local_app_data.empty()) {
      return std::filesystem::path(xdg_local_app_data) / "railospkg_manager" /
             RAILOS_PKG_MANAGER_CONFIG_FILE;
    }
    if (const std::string user_home = os_env("HOME"); !user_home.empty()) {
      return std::filesystem::path(user_home) / ".config" /
             "railos_package_manager" / RAILOS_PKG_MANAGER_CONFIG_FILE;
    }
    return std::unexpected<std::string>(
        "Failed to find valid location for program cache storage.");
  }();
  return out_path_;
}

std::expected<std::optional<std::filesystem::path>, std::string>
find_metadata_(const std::filesystem::path &project_dir) {
  std::error_code error_;

  const std::filesystem::path meta_dir_{project_dir / "Metadata"};

  if (!std::filesystem::exists(meta_dir_)) {
    return std::unexpected<std::string>("Could not find metadata, directory '" +
                                        meta_dir_.string() +
                                        "' does not exist.");
  }

  std::filesystem::directory_iterator iterator_{
      meta_dir_, std::filesystem::directory_options::skip_permission_denied,
      error_};
  if (error_) {
    return std::unexpected<std::string>("Failed to open directory: " +
                                        error_.message());
  }
  const std::filesystem::directory_iterator end_;
  while (iterator_ != end_) {
    std::error_code entry_error_;
    if (!entry_error_ && iterator_->is_regular_file(entry_error_) &&
        !entry_error_) {
      return iterator_->path();
    }
    if (entry_error_) {
      return std::unexpected<std::string>("Warning inspecting " +
                                          iterator_->path().string() + ": " +
                                          error_.message());
    }
    iterator_.increment(error_);
    if (error_) {
      return std::unexpected<std::string>(
          "Warning advancing iterator in metadata retrieval " +
          project_dir.string() + ": " + error_.message());
    }
  }

  return std::nullopt;
}
std::expected<std::vector<std::filesystem::path>, UninstallError>
uninstall(const std::filesystem::path &railos_location,
          RailOSTools::Metadata metadata) {
  std::vector<std::filesystem::path> erased_;
  std::string doc_dir_name_{metadata.name()};
  std::replace(doc_dir_name_.begin(), doc_dir_name_.end(), ' ', '_');
  const std::filesystem::path toml_file_{metadata.toml_file().string()},
      rly_file_{metadata.rly_file()},
      doc_dir_{std::filesystem::path{doc_dir_name_}},
      ttb_dir_{railos_location / "Railway/Program timetables"},
      img_dir_{railos_location / "Railway/Images"},
      graphics_dir_{railos_location / "Railway/Graphics"},
      ssn_dir_{railos_location / "Railway/Sessions"};
  const std::filesystem::path toml_file_loc_{railos_location /
                                             "Railway/Metadata" / toml_file_},
      doc_dir_loc_{railos_location / "Railway/Documentation" /
                   metadata.toml_file().stem()},
      rly_file_loc_{railos_location / "Railway/Railways" / rly_file_};
  std::error_code err_code;
  const bool removed_rly_{std::filesystem::remove(rly_file_loc_, err_code)};

  if (err_code) {
    return std::unexpected(UninstallError{
        FileRemovalError::RailwayFileFailed,
        rly_file_loc_.lexically_normal().make_preferred(), err_code});
  }

  if (removed_rly_)
    erased_.push_back(rly_file_loc_);

  const auto removed_doc_dir_{
      std::filesystem::remove_all(doc_dir_loc_, err_code)};

  if (err_code) {
    return std::unexpected(UninstallError{FileRemovalError::DataDirFailed,
                                          doc_dir_loc_, err_code});
  }

  if (removed_doc_dir_ > 0)
    erased_.push_back(doc_dir_loc_);

  for (const auto ttb_file : metadata.ttb_files()) {
    const auto ttb_file_loc_{ttb_dir_ / ttb_file};
    const bool removed_ttb_{std::filesystem::remove(ttb_file_loc_, err_code)};

    if (err_code) {
      return std::unexpected(UninstallError{
          FileRemovalError::TimetableFileFailed,
          ttb_file_loc_.lexically_normal().make_preferred(), err_code});
    }

    if (removed_ttb_)
      erased_.push_back(ttb_file_loc_);
  }

  for (const auto ssn_file : metadata.ssn_files()) {
    const auto ssn_file_loc_{ssn_dir_ / ssn_file};
    const bool removed_ssn_{std::filesystem::remove(ssn_file_loc_, err_code)};

    if (err_code) {
      return std::unexpected(UninstallError{FileRemovalError::SessionFileFailed,
                                            ssn_file_loc_, err_code});
    }

    if (removed_ssn_)
      erased_.push_back(ssn_file_loc_);
  }

  for (const auto img_file : metadata.img_files()) {
    const auto img_file_loc_{img_dir_ / img_file};
    const bool removed_img_{std::filesystem::remove(
        img_file_loc_.lexically_normal().make_preferred(), err_code)};

    if (err_code) {
      return std::unexpected(UninstallError{FileRemovalError::ImageFileFailed,
                                            img_file_loc_, err_code});
    }

    if (removed_img_)
      erased_.push_back(img_file_loc_);
  }
  for (const auto graphic_file : metadata.graphic_files()) {
    const auto graphic_file_loc_{graphics_dir_ / graphic_file};
    const bool removed_graphic_{
        std::filesystem::remove(graphic_file_loc_, err_code)};

    if (err_code) {
      return std::unexpected(UninstallError{
          FileRemovalError::GraphicFileFailed,
          graphic_file_loc_.lexically_normal().make_preferred(), err_code});
    }

    if (removed_graphic_)
      erased_.push_back(graphic_file_loc_);
  }
  const bool removed_toml_{std::filesystem::remove(toml_file_loc_, err_code)};

  if (err_code) {
    return std::unexpected(UninstallError{
        FileRemovalError::RailwayFileFailed,
        toml_file_.lexically_normal().make_preferred(), err_code});
  }

  if (removed_toml_)
    erased_.push_back(toml_file_loc_);
  return erased_;
}

std::pair<std::string, std::optional<std::string>>
zip_file_name_(std::string_view project_name, std::string_view reference) {
  auto view = project_name | std::views::split('-') |
              std::views::transform(
                  [](auto sub) { return std::string(sub.begin(), sub.end()); });

  const std::vector<std::string> name_parts_(view.begin(), view.end());
  std::optional<std::string> country_code_{std::nullopt};
  if (RailOSTools::COUNTRY_CODES.find(name_parts_[0]) !=
      RailOSTools::COUNTRY_CODES.end()) {
    country_code_ = name_parts_[0];
  }
  const std::string zip_file_ =
      std::accumulate(name_parts_.begin(), name_parts_.end(), std::string(),
                      [](const std::string &a, const std::string &b) {
                        return a.empty() ? b : a + "_" + b;
                      });

  return {zip_file_ + "_" + std::string(reference) + ".zip", country_code_};
}

std::expected<std::filesystem::path, std::string>
download_zip_(std::string_view download_url,
              std::filesystem::path destination) {
  std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl_{curl_easy_init(),
                                                            curl_easy_cleanup};
  auto file_deleter = [](FILE *f) {
    if (f)
      std::fclose(f);
  };
#ifdef _WIN32
  std::unique_ptr<FILE, decltype(file_deleter)> file_(
      _wfopen(destination.c_str(), L"wb"), file_deleter);
#else
  std::unique_ptr<FILE, decltype(file_deleter)> file_(
      std::fopen(destination.c_str(), "wb"), file_deleter);
#endif

  curl_easy_setopt(curl_.get(), CURLOPT_URL, std::string(download_url).c_str());
  curl_easy_setopt(curl_.get(), CURLOPT_FAILONERROR, true);
  curl_easy_setopt(curl_.get(), CURLOPT_SSL_VERIFYPEER, false);
  curl_easy_setopt(curl_.get(), CURLOPT_WRITEFUNCTION, download_write_file_);
  curl_easy_setopt(curl_.get(), CURLOPT_WRITEDATA, file_.get());
  curl_easy_setopt(curl_.get(), CURLOPT_FOLLOWLOCATION, 1);
  curl_easy_setopt(curl_.get(), CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);

  CURLcode result_{curl_easy_perform(curl_.get())};

  if (result_ != CURLE_OK) {
    std::string error_msg_{curl_easy_strerror(result_)};
    long response_code_{0};
    if (curl_easy_getinfo(curl_.get(), CURLINFO_RESPONSE_CODE,
                          &response_code_) == CURLE_OK) {
      if (response_code_ >= 400) {
        error_msg_ += " (HTTP Status: " + std::to_string(response_code_) + ")";
      }
    }
    return std::unexpected<std::string>(error_msg_);
  }

  if (!std::filesystem::exists(destination)) {
    return std::unexpected<std::string>("File not found locally after fetch.");
  }

  return destination;
}

std::expected<std::filesystem::path, GitHubDownloadError>
fetch_from_github_(std::string_view repository_path, std::string_view reference,
                   bool is_branch) {

  const std::filesystem::path temp_dir_{std::filesystem::temp_directory_path()};
  auto view = repository_path | std::views::split('/') |
              std::views::transform(
                  [](auto sub) { return std::string(sub.begin(), sub.end()); });

  const std::vector<std::string> gh_parts_(view.begin(), view.end());

  const std::string github_url_{
      "https://github.com/" + std::string(repository_path) + "/archive/refs/" +
      ((is_branch) ? "heads/" : "tags/") + std::string(reference) + ".zip"};

  std::cout << github_url_ << std::endl;

  const std::pair<std::string, std::optional<std::string>> zip_file_data_{
      zip_file_name_(gh_parts_[1], reference)};
  const std::filesystem::path download_path_{temp_dir_ / zip_file_data_.first};

  const std::expected<std::filesystem::path, std::string> download_result_{
      download_zip_(github_url_, download_path_)};

  if (!download_result_.has_value()) {
    return std::unexpected<GitHubDownloadError>(
        GitHubDownloadError{download_result_.error(), github_url_});
  }
  return download_path_;
}

std::expected<
    std::pair<std::filesystem::path, std::vector<std::filesystem::path>>,
    std::string>
unzip_package_(const std::filesystem::path &zip_file,
               const std::filesystem::path &destination) {
  std::error_code ec;
  if (!std::filesystem::exists(zip_file, ec) || ec) {
    return std::unexpected<std::string>("File '" + zip_file.string() +
                                        "' does not exist.");
  }

  std::string project_dir_;

  int err_code_{0};
  std::unique_ptr<zip_t, decltype(&zip_close)> zip_archive_{
      zip_open(zip_file.string().c_str(), ZIP_RDONLY, &err_code_), zip_close};

  if (!zip_archive_) {
    zip_error_t zip_error_;
    zip_error_init_with_code(&zip_error_, err_code_);
    const std::string strerror_copy_{zip_error_strerror(&zip_error_)};
    zip_error_fini(&zip_error_);
    return std::unexpected<std::string>("Failed to open archive '" +
                                        zip_file.string() +
                                        "': " + strerror_copy_);
  }

  if (!std::filesystem::create_directories(destination, ec) && ec) {
    return std::unexpected<std::string>("Failed to create destination '" +
                                        destination.string() +
                                        "': " + ec.message());
  }

  const zip_int64_t n_entries_{zip_get_num_entries(zip_archive_.get(), 0)};
  if (n_entries_ <= 0) {
    return std::unexpected<std::string>(
        "No files were extracted from archive '" + zip_file.string() + "'");
  }

  const std::filesystem::path base_dir_{
      std::filesystem::weakly_canonical(destination, ec)};
  std::vector<std::filesystem::path> extracted_;

  for (zip_int64_t i{0}; i < n_entries_; ++i) {
    zip_stat_t file_stats_;
    zip_stat_init(&file_stats_);
    if (zip_stat_index(zip_archive_.get(), static_cast<zip_uint64_t>(i), 0,
                       &file_stats_) != 0) {
      return std::unexpected<std::string>("Failed to stat entry in file '" +
                                          zip_file.string() + "'.");
    }

    if (!(file_stats_.valid & ZIP_STAT_NAME) || !file_stats_.name) {
      return std::unexpected<std::string>("Failed to retrieve file name");
    }

    std::string rel_entry_{file_stats_.name};

    if (project_dir_.empty()) {
      auto view = rel_entry_ | std::views::split('/') |
                  std::views::transform([](auto sub) {
                    return std::string(sub.begin(), sub.end());
                  });

      const std::vector<std::string> name_parts_(view.begin(), view.end());
      project_dir_ = name_parts_[0];
    }

    if (rel_entry_.empty()) {
      continue;
    }

    const bool is_dir_entry_{rel_entry_.back() == '/'};
    const std::filesystem::path out_path_{
        std::filesystem::weakly_canonical(destination / rel_entry_, ec)};
    if (ec) {
      return std::unexpected<std::string>("Path resolution failed for '" +
                                          rel_entry_ + "': " + ec.message());
    }

    const std::filesystem::path rel_check_{
        out_path_.lexically_relative(base_dir_)};
#if defined(_WIN32)
    if (rel_check_.empty() || rel_check_.native().rfind(L"..", 0) == 0) {
#else
    if (rel_check_.empty() || rel_check_.native().rfind("..", 0) == 0) {
#endif
      return std::unexpected<std::string>(
          "Refusing path outside destination for entry '" + rel_entry_ + "'.");
    }

    if (is_dir_entry_) {
      std::filesystem::create_directories(out_path_, ec);
      continue;
    }

    if (out_path_.has_parent_path()) {
      std::filesystem::create_directories(out_path_.parent_path(), ec);
    }

    std::unique_ptr<zip_file_t, decltype(&zip_fclose)> zip_entry_{
        zip_fopen_index(zip_archive_.get(), static_cast<zip_uint64_t>(i), 0),
        zip_fclose};

    if (!zip_entry_) {
      return std::unexpected<std::string>("Failed to open entry '" +
                                          rel_entry_ + "'.");
    }

    char buffer_[8192];
    zip_int64_t zip_read_n_{0};
    std::ofstream out_file_(out_path_, std::ios::binary);
    if (!out_file_) {
      return std::unexpected<std::string>("Failed to open output file '" +
                                          out_path_.string() + "'.");
    }

    while ((zip_read_n_ =
                zip_fread(zip_entry_.get(), buffer_, sizeof(buffer_))) > 0) {
      out_file_.write(buffer_, zip_read_n_);
    }

    if (zip_read_n_ < 0) {
      return std::unexpected<std::string>(
          "Zip file read failed on '" + rel_entry_ +
          "': " + zip_file_strerror(zip_entry_.get()) + ".");
    }
    if (!out_file_.good()) {
      std::ostringstream ss_;
      ss_ << "File write failed on " << out_path_
          << " (badbit=" << out_file_.bad() << ", failbit=" << out_file_.fail()
          << ", errno=" << errno << " (" << std::strerror(errno) << "))";
      return std::unexpected<std::string>(ss_.str());
    }

    extracted_.push_back(out_path_);
  }
  const std::filesystem::path proj_{project_dir_};

  return std::pair{proj_, extracted_};
}

std::expected<std::filesystem::path, std::string>
install_project_files_(const std::filesystem::path &unzip_directory,
                       const std::filesystem::path &railos_loc) {
  const std::array<std::filesystem::path, 2> ttb_src_dirs_{
      unzip_directory / "Program_Timetables",
      unzip_directory / "Program timetables"};
  const std::array<std::filesystem::path, 2> rly_src_dirs_{
      unzip_directory / "Railway", unzip_directory / "Railways"};
  const std::filesystem::path ssn_src_dir_{unzip_directory / "Sessions"};
  const std::filesystem::path docs_src_dir_{unzip_directory / "Documentation"};
  const std::filesystem::path img_src_dir_{unzip_directory / "Images"};
  const std::filesystem::path graphic_src_dir_{unzip_directory / "Graphics"};
  const std::filesystem::path metadata_src_dir_{unzip_directory / "Metadata"};

  const auto metadata_find_{find_metadata_(unzip_directory)};
  if (!metadata_find_.has_value()) {
    return std::unexpected<std::string>("Failed to find metadata file: " +
                                        metadata_find_.error());
  }

  const auto metadata_file_{metadata_find_.value()};

  const std::filesystem::path ttb_dest_dir_{railos_loc / "Program timetables"};
  const std::filesystem::path rly_dest_dir_{railos_loc / "Railways"};
  const std::filesystem::path ssn_dest_dir_{railos_loc / "Sessions"};
  const std::filesystem::path docs_dest_dir_{railos_loc / "Documentation" /
                                             metadata_file_.value().stem()};
  const std::filesystem::path img_dest_dir_{railos_loc / "Images"};
  const std::filesystem::path graphic_dest_dir_{railos_loc / "Graphics"};
  const std::filesystem::path metadata_dest_dir_{railos_loc / "Metadata"};

  if (!metadata_file_.has_value()) {
    return std::unexpected<std::string>(
        "Failed to install project, no metadata file found.");
  }
  RailOSTools::Metadata metadata_;

  try {
    metadata_ = RailOSTools::Metadata(metadata_file_.value());
  } catch (std::exception &e) {
    return std::unexpected<std::string>(
        std::string("Metadata parsing error. ") + e.what());
  }

  const auto ttb_files_{metadata_.ttb_files()};
  const auto ssn_files_{metadata_.ssn_files()};
  const auto img_files_{metadata_.img_files()};
  const auto doc_files_{metadata_.doc_files()};
  const auto graphic_files_{metadata_.graphic_files()};
  const auto rly_file_{metadata_.rly_file()};
  const auto rly_dest_{railos_loc / "Railways" / rly_file_};

  std::error_code file_error_;
  const std::filesystem::path meta_dest_{railos_loc / "Metadata" /
                                         metadata_file_.value().filename()};

  // If RailOS directories do not exist create

  const std::array<std::filesystem::path, 6> dest_dirs_{
      rly_dest_dir_,  ttb_dest_dir_,     ssn_dest_dir_,
      docs_dest_dir_, graphic_dest_dir_, metadata_dest_dir_};

  for (const auto &dir_ : dest_dirs_) {
    if (!std::filesystem::exists(dir_)) {
      std::filesystem::create_directories(
          dir_.lexically_normal().make_preferred());
    }
  }

  // Remove old files
  if (std::filesystem::exists(meta_dest_)) {
    std::filesystem::remove(meta_dest_);
  }

  if (std::filesystem::exists(rly_dest_)) {
    std::filesystem::remove(rly_dest_);
  }
  {
    std::error_code file_error_;
    if (!std::filesystem::exists(rly_src_dirs_[0]) &&
        !std::filesystem::exists(rly_src_dirs_[1])) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "File '" + rly_file_.string() +
          "' defined in metadata not found in archive.");
    }
    if (std::filesystem::exists(rly_dest_)) {
      std::filesystem::remove(rly_dest_);
    }
  }
  const std::filesystem::path rly_src_dir_ =
      (std::filesystem::exists(rly_src_dirs_[0])) ? rly_src_dirs_[0]
                                                  : rly_src_dirs_[1];
  const std::filesystem::path rly_src_{rly_src_dir_ / rly_file_};

  const std::filesystem::path ttb_src_dir_ =
      (std::filesystem::exists(ttb_src_dirs_[0])) ? ttb_src_dirs_[0]
                                                  : ttb_src_dirs_[1];

  for (const auto &ttb_file : ttb_files_) {
    std::error_code file_error_;
    const std::filesystem::path ttb_src_{ttb_src_dir_ / ttb_file},
        ttb_dest_{ttb_dest_dir_ / ttb_file};
    if (!std::filesystem::exists(ttb_src_)) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "File '" + ttb_file.string() +
          "' defined in metadata not found in archive.");
    }
    if (std::filesystem::exists(ttb_dest_)) {
      std::filesystem::remove(ttb_dest_);
    }
  }

  for (const auto &ssn_file : ssn_files_) {
    std::error_code file_error_;
    const std::filesystem::path ssn_src_{ssn_src_dir_ / ssn_file},
        ssn_dest_{ssn_dest_dir_ / ssn_file};
    if (!std::filesystem::exists(ssn_dest_.parent_path())) {
      std::filesystem::create_directories(
          ssn_dest_.parent_path().lexically_normal().make_preferred());
    }
    if (!std::filesystem::exists(ssn_src_)) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "File '" + ssn_file.string() +
          "' defined in metadata not found in archive.");
    }
    if (std::filesystem::exists(ssn_dest_)) {
      std::filesystem::remove(ssn_dest_);
    }
  }

  for (const auto &img_file : img_files_) {
    std::error_code file_error_;
    const std::filesystem::path img_src_{img_src_dir_ / img_file},
        img_dest_{img_dest_dir_ / img_file};
    if (!std::filesystem::exists(img_src_)) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "File '" + img_file.string() +
          "' defined in metadata not found in archive.");
    }
    if (!std::filesystem::exists(img_dest_.parent_path())) {
      std::filesystem::create_directories(
          img_dest_.parent_path().lexically_normal().make_preferred());
    }
    if (std::filesystem::exists(img_dest_)) {
      std::filesystem::remove(img_dest_);
    }
  }

  for (const auto &graphic_file : graphic_files_) {
    std::error_code file_error_;
    const std::filesystem::path graphic_src_{graphic_src_dir_ / graphic_file},
        graphic_dest_{graphic_dest_dir_ / graphic_file};
    if (!std::filesystem::exists(graphic_src_)) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "File '" + graphic_file.string() +
          "' defined in metadata not found in archive.");
    }
    if (std::filesystem::exists(graphic_dest_)) {
      std::filesystem::remove(graphic_dest_);
    }
  }

  for (const auto &doc_file : doc_files_) {
    std::error_code file_error_;
    const std::filesystem::path doc_src_{docs_src_dir_ / doc_file},
        doc_dest_{docs_dest_dir_ / metadata_file_.value().stem() / doc_file};
    if (!std::filesystem::exists(doc_src_)) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "File '" + doc_file.string() +
          "' defined in metadata not found in archive.");
    }
    if (!std::filesystem::exists(doc_dest_.parent_path())) {
      std::filesystem::create_directories(doc_dest_.parent_path());
    }
    if (std::filesystem::exists(doc_dest_)) {
      std::filesystem::remove(doc_dest_);
    }
  }

  // Copy files AFTER checking they exist
  std::filesystem::copy_file(
      metadata_file_.value().lexically_normal().make_preferred(),
      meta_dest_.lexically_normal().make_preferred(),
      std::filesystem::copy_options::overwrite_existing, file_error_);
  if (file_error_) {
    std::filesystem::remove_all(unzip_directory);
    return std::unexpected<std::string>(
        "Failed to copy metadata file '" + metadata_file_.value().string() +
        "' -> '" + meta_dest_.lexically_normal().make_preferred().string() +
        "': " + file_error_.message());
  }

  {
    std::filesystem::copy_file(rly_src_.lexically_normal().make_preferred(),
                               rly_dest_.lexically_normal().make_preferred(),
                               file_error_);
    if (file_error_) {

      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "Failed to copy railway file '" + rly_src_.string() + "' -> '" +
          rly_dest_.lexically_normal().make_preferred().string() +
          "': " + file_error_.message());
    }
  }

  for (const auto &ttb_file : ttb_files_) {
    std::error_code file_error_;
    const std::filesystem::path ttb_src_{ttb_src_dir_ / ttb_file},
        ttb_dest_{ttb_dest_dir_ / ttb_file};
    std::filesystem::copy_file(
        ttb_src_, ttb_dest_, std::filesystem::copy_options::overwrite_existing,
        file_error_);
    if (file_error_) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "Failed to copy timetable file '" + ttb_src_.string() + "' -> '" +
          ttb_dest_.lexically_normal().make_preferred().string() + ": " +
          file_error_.message());
    }
  }

  for (const auto &ssn_file : ssn_files_) {
    std::error_code file_error_;
    const std::filesystem::path ssn_src_{ssn_src_dir_ / ssn_file},
        ssn_dest_{ssn_dest_dir_ / ssn_file};
    std::filesystem::copy_file(
        ssn_src_.lexically_normal().make_preferred(),
        ssn_dest_.lexically_normal().make_preferred(),
        std::filesystem::copy_options::overwrite_existing, file_error_);
    if (file_error_) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "Failed to copy session file '" + ssn_src_.string() + "' -> '" +
          ssn_dest_.lexically_normal().make_preferred().string() + ": " +
          file_error_.message());
    }
  }

  for (const auto &img_file : img_files_) {
    std::error_code file_error_;
    const std::filesystem::path img_src_{img_src_dir_ / img_file},
        img_dest_{img_dest_dir_ / img_file};
    std::filesystem::copy_file(
        img_src_.lexically_normal().make_preferred(),
        img_dest_.lexically_normal().make_preferred(),
        std::filesystem::copy_options::overwrite_existing, file_error_);
    if (file_error_) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "Failed to copy image file '" + img_src_.string() + "' -> '" +
          img_dest_.lexically_normal().make_preferred().string() + ": " +
          file_error_.message());
    }
  }

  for (const auto &graphic_file : graphic_files_) {
    std::error_code file_error_;
    const std::filesystem::path graphic_src_{graphic_src_dir_ / graphic_file},
        graphic_dest_{graphic_dest_dir_ / graphic_file};
    std::filesystem::copy_file(
        graphic_src_.lexically_normal().make_preferred(),
        graphic_dest_.lexically_normal().make_preferred(),
        std::filesystem::copy_options::overwrite_existing, file_error_);
    if (file_error_) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "Failed to copy graphic file '" + graphic_src_.string() + "' -> '" +
          graphic_dest_.lexically_normal().make_preferred().string() + ": " +
          file_error_.message());
    }
  }

  for (const auto &doc_file : doc_files_) {
    std::error_code file_error_;
    const std::filesystem::path doc_src_{docs_src_dir_ / doc_file},
        doc_dest_{docs_dest_dir_ / metadata_file_.value().stem() / doc_file};
    std::filesystem::copy_file(
        doc_src_.lexically_normal().make_preferred(),
        doc_dest_.lexically_normal().make_preferred(),
        std::filesystem::copy_options::overwrite_existing, file_error_);
    if (file_error_) {
      std::filesystem::remove_all(unzip_directory);
      return std::unexpected<std::string>(
          "Failed to copy doc file '" + doc_src_.string() + "' -> '" +
          doc_dest_.lexically_normal().make_preferred().string() + ": " +
          file_error_.message());
    }
  }

  std::filesystem::remove_all(unzip_directory);
  return meta_dest_;
}

std::expected<std::vector<std::filesystem::path>, std::string>
install_application_(const std::filesystem::path &unzip_directory,
                     const std::filesystem::path &railos_loc) {
  const std::filesystem::path program_exe_64_{unzip_directory /
                                              "Railway/RailOS64.exe"};
  const std::filesystem::path program_exe_32_{unzip_directory /
                                              "Railway/RailOS32.exe"};
  std::error_code file_error_;
  std::vector<std::filesystem::path> installed_;

  if (!std::filesystem::exists(program_exe_32_) &&
      !std::filesystem::exists(program_exe_64_)) {
    return std::unexpected<std::string>(
        "Executable not found in unzipped archive");
  }

  for (const auto &entry :
       std::filesystem::directory_iterator(unzip_directory, file_error_)) {
    if (file_error_) {
      return std::unexpected<std::string>("Failed to iterate archive '" +
                                          unzip_directory.string() +
                                          "': " + file_error_.message());
    }

    std::filesystem::copy(entry.path(), railos_loc / entry.path().filename(),
                          std::filesystem::copy_options::recursive |
                              std::filesystem::copy_options::overwrite_existing,
                          file_error_);

    if (file_error_) {
      return std::unexpected<std::string>("Failed to copy file '" +
                                          entry.path().string() +
                                          "': " + file_error_.message());
    }
    installed_.push_back(entry.path());
  }

  return installed_;
}

std::expected<std::string, std::string>
hash_project_(const std::filesystem::path &project_archive) {
  if (!std::filesystem::exists(project_archive)) {
    return std::unexpected<std::string>(
        "Failed to hash '" + project_archive.string() + "' file not found.");
  }

  std::ifstream in_file_{project_archive};

  if (!in_file_) {
    return std::unexpected<std::string>("Failed to read file '" +
                                        project_archive.string() + "'");
  }

  return digestpp::sha256().absorb(in_file_).hexdigest();
}

std::expected<std::filesystem::path, std::string>
store_hash_(std::string_view project_name, std::string_view hash) {
  const auto cache_file_{cache_file_path()};

  if (!cache_file_.has_value()) {
    return std::unexpected<std::string>(cache_file_.error());
  }
  const std::filesystem::path hash_dir_{cache_file_.value().parent_path() /
                                        "railos_pkg_hashes"};
  std::error_code file_error_;
  std::filesystem::create_directories(hash_dir_, file_error_);
  if (file_error_) {
    return std::unexpected<std::string>("Failed to create hash directory '" +
                                        hash_dir_.string() +
                                        "': " + file_error_.message());
  }
  const std::filesystem::path out_file_{
      hash_dir_ / (std::string(project_name) + std::string(".sha256"))};

  std::ofstream out_{out_file_};

  out_ << hash;

  return out_file_;
}

std::expected<std::string, std::string>
read_hash_(std::string_view project_name) {
  const auto cache_file_{cache_file_path()};

  if (!cache_file_.has_value()) {
    return std::unexpected<std::string>(cache_file_.error());
  }
  const std::filesystem::path hash_dir_{cache_file_.value().parent_path() /
                                        "railos_pkg_hashes"};
  const std::filesystem::path hash_file_{
      hash_dir_ / (std::string(project_name) + std::string(".sha256"))};

  if (!std::filesystem::exists(hash_file_)) {
    return std::unexpected<std::string>(
        "No hash data found for '" + std::string(project_name) + "', file '" +
        hash_file_.string() + "' does not exist.");
  }

  std::ifstream in_file_{hash_file_};
  std::string hash_;

  if (!in_file_.is_open() || !std::getline(in_file_, hash_)) {
    return std::unexpected<std::string>("Failed to read hash from file '" +
                                        hash_file_.string() + "'.");
  }

  return hash_;
}

std::expected<std::string, std::string>
install_local_project(const std::filesystem::path &zip_file,
                      const std::filesystem::path &railos_loc) {
  const std::filesystem::path out_dir_{std::filesystem::temp_directory_path()};
  const auto unzip_{unzip_package_(zip_file, out_dir_)};

  if (!unzip_.has_value()) {
    return std::unexpected<std::string>(unzip_.error());
  }
  if (unzip_.value().second.empty()) {
    return std::unexpected<std::string>(
        "Installation failed, no files were extracted.");
  }

  const auto project_dir_{out_dir_ / unzip_.value().first};

  const auto metadata_file_{install_project_files_(project_dir_, railos_loc)};

  if (!metadata_file_.has_value()) {
    return std::unexpected<std::string>(metadata_file_.error());
  }

  const auto get_hash_{hash_project_(zip_file)};

  if (!get_hash_.has_value()) {
    return std::unexpected<std::string>(get_hash_.error());
  }

  const std::string project_name_{metadata_file_->stem().string()};
  const auto store_{store_hash_(project_name_, get_hash_.value())};

  if (!store_.has_value()) {
    return std::unexpected<std::string>(store_.error());
  }

  std::filesystem::remove_all(project_dir_);

  return get_hash_.value();
}

std::expected<std::string, std::string> install_github_project(
    std::string_view repository_path, std::string_view reference,
    const std::filesystem::path &railos_loc, bool is_branch) {
  const auto fetch_{fetch_from_github_(repository_path, reference, is_branch)};

  if (!fetch_.has_value()) {
    return std::unexpected<std::string>(fetch_.error().error);
  }

  const auto local_install_{install_local_project(fetch_.value(), railos_loc)};

  if (!local_install_.has_value()) {
    return std::unexpected<std::string>(local_install_.error());
  }

  std::filesystem::remove(fetch_.value());

  return local_install_.value();
}

std::expected<std::unordered_map<std::string, RailOSTools::Metadata>,
              ProjectRetrievalError>
get_installed(const std::filesystem::path &railos_loc,
              bool terminate_on_entry_fail) {
  const std::filesystem::path meta_dir_{railos_loc / "Metadata"};
  std::unordered_map<std::string, RailOSTools::Metadata> proj_meta_;

  if (!std::filesystem::exists(meta_dir_)) {
    return std::unexpected<ProjectRetrievalError>(ProjectReadError::NoMetadata);
  }

  std::error_code file_error_;
  for (const auto &entry :
       std::filesystem::directory_iterator(meta_dir_, file_error_)) {
    if (file_error_) {
      if (!terminate_on_entry_fail) {
        std::cerr << file_error_.message() << std::endl;
        continue;
      }
      return std::unexpected<ProjectRetrievalError>(
          ProjectRetrievalError{.kind = ProjectReadError::DirectoryScanFailure,
                                .identifier = std::nullopt,
                                .error_msg = file_error_.message()});
    }
    RailOSTools::Metadata meta_;
    try {
      meta_ = RailOSTools::Metadata(entry.path());
    } catch (toml::parse_error &e) {
      if (!terminate_on_entry_fail) {
        std::cerr << e.what() << std::endl;
        continue;
      }
      return std::unexpected<ProjectRetrievalError>(ProjectRetrievalError{
          .kind = ProjectReadError::InvalidMetadata,
          .identifier = entry.path().filename().string(),
          .error_msg = std::string("Failed to parse TOML file: ") + e.what()});
    } catch (std::runtime_error &e) {
      if (!terminate_on_entry_fail) {
        std::cerr << e.what() << std::endl;
        continue;
      }
      return std::unexpected<ProjectRetrievalError>(ProjectRetrievalError{
          .kind = ProjectReadError::InvalidMetadata,
          .identifier = entry.path().filename().string(),
          .error_msg = std::string("Validation failed: ") + e.what()});
    }

    const auto hash_(read_hash_(meta_.toml_file().stem().string()));

    if (!hash_.has_value()) {
      if (!terminate_on_entry_fail) {
        std::cerr << hash_.error() << std::endl;
        continue;
      }
      return std::unexpected<ProjectRetrievalError>(
          ProjectRetrievalError{.kind = ProjectReadError::NoHash,
                                .identifier = meta_.toml_file().stem().string(),
                                .error_msg = hash_.error()});
    }

    proj_meta_.insert({hash_.value(), std::move(meta_)});
  }

  return proj_meta_;
}
}; // namespace railos_package_manager
