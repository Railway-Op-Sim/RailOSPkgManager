#include "railostools/metadata.hxx"
#include "zip.h"
#include <expected>
#include <filesystem>
#include <iostream>
#include <memory>
#include <railospkg/packager.hxx>

namespace railos_package_manager {
std::string format_init_error(int err_code) {
  zip_error_t zip_error_;
  zip_error_init_with_code(&zip_error_, err_code);
  std::string msg = zip_error_strerror(&zip_error_);
  const int sys_type = zip_error_system_type(&zip_error_);
  const int sys_code = zip_error_code_system(&zip_error_);

  msg += " [zip_err=" + std::to_string(zip_error_code_zip(&zip_error_));
  if (sys_type == ZIP_ET_SYS && sys_code != 0) {
    const std::error_code os_ec(sys_code, std::generic_category());
    msg += ", errno=" + std::to_string(sys_code) + " (" + os_ec.message() + ")";
  }
  msg += "]";
  zip_error_fini(&zip_error_);
  return msg;
}
std::string to_zip_entry_path_(const std::filesystem::path &rel_path) {
  std::string entry = rel_path.generic_string();
  while (!entry.empty() && entry.front() == '/') {
    entry.erase(entry.begin());
  }
  return entry;
}
std::expected<std::filesystem::path, std::string>
Project::create_package(const std::filesystem::path &out_zip) {

  std::error_code file_error_;
  const std::filesystem::path &temp_archive_{
      std::filesystem::temp_directory_path(file_error_) / out_zip.stem()};

  if (file_error_) {
    return std::unexpected<std::string>(
        "Failed to find temporary directory location: " +
        file_error_.message());
  }

  if (std::filesystem::exists(temp_archive_)) {
    std::filesystem::remove_all(temp_archive_, file_error_);
  }

  if (file_error_) {
    return std::unexpected<std::string>("Failed to remove old archive: " +
                                        file_error_.message());
  }

  std::filesystem::create_directories(temp_archive_, file_error_);

  if (file_error_) {
    return std::unexpected<std::string>(
        "Failed to create temporary archive location: " +
        file_error_.message());
  }

  if (!std::filesystem::exists(rly_src_file)) {
    return std::unexpected<std::string>(
        "Failed to add rly file to package, file '" +
        rly_src_file.lexically_normal().make_preferred().string() +
        "' not found.");
  }
  {
    std::filesystem::create_directories(temp_archive_ / "Railway");

    std::filesystem::copy_file(
        rly_src_file, temp_archive_ / "Railway" / rly_src_file.filename(),
        file_error_);

    if (file_error_) {
      return std::unexpected<std::string>(
          "Failed to copy rly file '" +
          rly_src_file.lexically_normal().make_preferred().string() + "' -> '" +
          (temp_archive_ / "Railway" / rly_src_file.filename())
              .lexically_normal()
              .make_preferred()
              .string() +
          "': " + file_error_.message());
    }
    setRLYFile(rly_src_file.filename().string());
  }

  std::filesystem::create_directories(temp_archive_ / "Program_Timetables");
  for (const auto &ttb_file : ttb_src_files) {
    std::filesystem::copy_file(
        ttb_file, temp_archive_ / "Program_Timetables" / ttb_file.filename(),
        file_error_);

    if (file_error_) {
      return std::unexpected<std::string>(
          "Failed to copy ttb file '" +
          ttb_file.lexically_normal().make_preferred().string() + "' -> '" +
          (temp_archive_ / "Program_Timetables" / ttb_file.filename())
              .lexically_normal()
              .make_preferred()
              .string() +
          "': " + file_error_.message());
    }
    addTTBFile(ttb_file.filename().string());
  }
  if (ssn_src_files.size() > 0) {
    std::filesystem::create_directories(temp_archive_ / "Sessions");
  }
  for (const auto &ssn_file : ssn_src_files) {
    std::filesystem::copy_file(ssn_file,
                               temp_archive_ / "Sessions" / ssn_file.filename(),
                               file_error_);

    if (file_error_) {
      return std::unexpected<std::string>(
          "Failed to copy ssn file '" +
          ssn_file.lexically_normal().make_preferred().string() + "' -> '" +
          (temp_archive_ / "Sessions" / ssn_file.filename())
              .lexically_normal()
              .make_preferred()
              .string() +
          "': " + file_error_.message());
    }

    addSSNFile(ssn_file.filename().string());
  }
  if (img_src_files.size() > 0) {
    std::filesystem::create_directories(temp_archive_ / "Images");
  }
  for (const auto &img_file : img_src_files) {
    std::filesystem::copy_file(
        img_file, temp_archive_ / "Images" / img_file.filename(), file_error_);

    if (file_error_) {
      return "Failed to copy img file '" +
             img_file.lexically_normal().make_preferred().string() + "' -> '" +
             (temp_archive_ / "Images" / img_file.filename())
                 .lexically_normal()
                 .make_preferred()
                 .string() +
             "': " + file_error_.message();
    }
    addImgFile(img_file.filename().string());
  }
  if (graphic_src_files.size() > 0) {
    std::filesystem::create_directories(temp_archive_ / "Graphics");
  }
  for (const auto &graphic_file : graphic_src_files) {
    std::filesystem::copy_file(
        graphic_file, temp_archive_ / "Graphics" / graphic_file.filename(),
        file_error_);

    if (file_error_) {
      return std::unexpected<std::string>(
          "Failed to copy graphic file '" +
          graphic_file.lexically_normal().make_preferred().string() + "' -> '" +
          (temp_archive_ / "Graphics" / graphic_file.filename())
              .lexically_normal()
              .make_preferred()
              .string() +
          "': " + file_error_.message());
    }
    addGraphicFile(graphic_file.filename().string());
  }
  if (doc_src_files.size() > 0) {
    std::filesystem::create_directories(temp_archive_ / "Documentation");
  }
  for (const auto &doc_file : doc_src_files) {
    std::filesystem::copy_file(
        doc_file, temp_archive_ / "Documentation" / doc_file.filename(),
        file_error_);

    if (file_error_) {
      return std::unexpected<std::string>(
          "Failed to copy doc file '" +
          doc_file.lexically_normal().make_preferred().string() + "' -> '" +
          (temp_archive_ / "Documentation" / doc_file)
              .lexically_normal()
              .make_preferred()
              .string() +
          "': " + file_error_.message());
    }
    addDocFile(doc_file.filename().string());
  }

  std::filesystem::create_directories(
      (temp_archive_ / "Metadata").lexically_normal().make_preferred(),
      file_error_);

  if (file_error_) {
    return std::unexpected<std::string>(
        "Failed to create metadata output directory: " + file_error_.message());
  }

  const std::filesystem::path metadata_file_{
      temp_archive_ / "Metadata" / (rly_src_file.stem().string() + ".toml")};
  write(metadata_file_.lexically_normal().make_preferred().string());

  if (!std::filesystem::exists(metadata_file_)) {
    return std::unexpected<std::string>(
        "Failed to create metadata file '" +
        metadata_file_.lexically_normal().make_preferred().string());
  }

  const auto zip_file_{create_zip_(temp_archive_, out_zip)};

  // std::filesystem::remove_all(temp_archive_, file_error_);

  // if (file_error_) {
  //   return std::unexpected<std::string>("Failed to clear temporary
  //   directory.");
  // }

  if (!zip_file_.has_value()) {
    return std::unexpected<std::string>("Failed to create zip file: " +
                                        zip_file_.error());
  }
  return zip_file_.value();
}
std::expected<std::filesystem::path, std::string>
create_zip_(const std::filesystem::path &source_dir,
            const std::filesystem::path &zip_file) {
  std::error_code error_code_;
  if (!std::filesystem::exists(source_dir, error_code_) || error_code_) {
    return std::unexpected<std::string>("Source path '" + source_dir.string() +
                                        "' does not exist.");
  }
  if (!std::filesystem::is_directory(source_dir, error_code_) || error_code_) {
    return std::unexpected<std::string>("Source path '" + source_dir.string() +
                                        "' is not a directory.");
  }

  const std::filesystem::path canonical_src_{
      std::filesystem::weakly_canonical(source_dir, error_code_)};
  if (error_code_) {
    return std::unexpected<std::string>("Failed to resolve source '" +
                                        source_dir.string() +
                                        "': " + error_code_.message());
  }

  if (zip_file.has_parent_path()) {
    std::filesystem::create_directories(zip_file.parent_path(), error_code_);
    if (error_code_) {
      return std::unexpected<std::string>(
          "Failed to create parent directory for '" + zip_file.string() +
          "': " + error_code_.message());
    }
  }

  int err_code_{0};
  std::unique_ptr<zip_t, decltype(&zip_close)> zip_archive_{
      zip_open(zip_file.string().c_str(), ZIP_CREATE | ZIP_TRUNCATE,
               &err_code_),
      zip_close};

  if (!zip_archive_) {
    const std::string strerror_copy_{format_init_error(err_code_)};
    return std::unexpected<std::string>("Failed to create archive '" +
                                        zip_file.string() +
                                        "': " + strerror_copy_);
  }

  auto discard_archive = [&zip_archive_](const std::string &msg)
      -> std::expected<std::filesystem::path, std::string> {
    return std::unexpected<std::string>(msg);
  };

  const std::filesystem::path root_prefix_{canonical_src_.filename()};

  std::filesystem::recursive_directory_iterator it(
      canonical_src_,
      std::filesystem::directory_options::skip_permission_denied, error_code_);
  if (error_code_) {
    return discard_archive("Failed to iterate '" + canonical_src_.string() +
                           "': " + error_code_.message());
  }

  for (const auto &entry : it) {
    if (error_code_) {
      return discard_archive("Direrror_code_tory iteration error in '" +
                             canonical_src_.string() +
                             "': " + error_code_.message());
    }

    const std::filesystem::path rel_to_src_{
        entry.path().lexically_relative(canonical_src_)};
    const std::filesystem::path archive_rel_{
        root_prefix_.empty() ? rel_to_src_ : (root_prefix_ / rel_to_src_)};
    const std::string entry_name_{to_zip_entry_path_(archive_rel_)};
    if (entry_name_.empty()) {
      continue;
    }

    if (entry.is_symlink(error_code_)) {
      if (error_code_) {
        return discard_archive("Failed inspecting symlink '" +
                               entry.path().string() +
                               "': " + error_code_.message());
      }
      return discard_archive("Refusing symlink entry '" +
                             entry.path().string() + "'.");
    }

    if (entry.is_directory(error_code_)) {
      if (error_code_) {
        return discard_archive("Failed inspecting directory '" +
                               entry.path().string() +
                               "': " + error_code_.message());
      }
      std::string dir_entry_{entry_name_};
      if (dir_entry_.back() != '/') {
        dir_entry_.push_back('/');
      }
      if (zip_dir_add(zip_archive_.get(), dir_entry_.c_str(),
                      ZIP_FL_ENC_UTF_8) < 0) {
        return discard_archive("Failed to add directory '" + dir_entry_ +
                               "': " + zip_strerror(zip_archive_.get()));
      }
      continue;
    }

    if (!entry.is_regular_file(error_code_)) {
      if (error_code_) {
        return discard_archive("Failed inspecting file '" +
                               entry.path().string() +
                               "': " + error_code_.message());
      }
      continue;
    }

    zip_source_t *src_{zip_source_file(zip_archive_.get(),
                                       entry.path().string().c_str(), 0,
                                       ZIP_LENGTH_TO_END)};
    if (!src_) {
      return discard_archive("Failed to create zip source for '" +
                             entry.path().string() +
                             "': " + zip_strerror(zip_archive_.get()));
    }

    if (zip_file_add(zip_archive_.get(), entry_name_.c_str(), src_,
                     ZIP_FL_ENC_UTF_8) < 0) {
      zip_source_free(src_);
      return discard_archive("Failed to add file '" + entry_name_ +
                             "': " + zip_strerror(zip_archive_.get()));
    }
  }
  return zip_file;
}
std::expected<Project, std::string>
load_project(const std::filesystem::path &railos_loc,
             const std::filesystem::path &metadata_file, bool validate) {
  Project out_{metadata_file, validate};

  out_.rly_src_file = (railos_loc / "Railways" / out_.rly_file().filename())
                          .lexically_normal()
                          .make_preferred();

  if (!std::filesystem::exists(out_.rly_src_file)) {
    return std::unexpected<std::string>("File '" + out_.rly_src_file.string() +
                                        "' not found.");
  }

  for (const auto &ttb_file : out_.ttb_files()) {
    const std::filesystem::path ttb_src_file_{
        (railos_loc / "Program timetables" / ttb_file.filename())
            .lexically_normal()
            .make_preferred()};
    if (!std::filesystem::exists(ttb_src_file_)) {
      return std::unexpected<std::string>("File '" + ttb_src_file_.string() +
                                          "' not found.");
    }
    out_.ttb_src_files.push_back(ttb_src_file_);
  }

  for (const auto &ssn_file : out_.ssn_files()) {
    const std::filesystem::path ssn_src_file_{
        (railos_loc / "Sessions" / ssn_file.filename())
            .lexically_normal()
            .make_preferred()};
    if (!std::filesystem::exists(ssn_src_file_)) {
      return std::unexpected<std::string>("File '" + ssn_src_file_.string() +
                                          "' not found.");
    }
    out_.ssn_src_files.push_back(ssn_src_file_);
  }

  for (const auto &img_file : out_.img_files()) {
    const std::filesystem::path img_src_file_{
        (railos_loc / "Images" / img_file.filename())
            .lexically_normal()
            .make_preferred()};
    if (!std::filesystem::exists(img_src_file_)) {
      return std::unexpected<std::string>("File '" + img_src_file_.string() +
                                          "' not found.");
    }
    out_.img_src_files.push_back(img_src_file_);
  }
  for (const auto &graphic_file : out_.graphic_files()) {
    const std::filesystem::path graphic_src_file_{
        (railos_loc / "Images" / graphic_file.filename())
            .lexically_normal()
            .make_preferred()};
    if (!std::filesystem::exists(graphic_src_file_)) {
      return std::unexpected<std::string>(
          "File '" + graphic_src_file_.string() + "' not found.");
    }
    out_.graphic_src_files.push_back(graphic_src_file_);
  }

  std::filesystem::path doc_dir_{railos_loc / "Documentation" /
                                 metadata_file.stem()};

  if (!std::filesystem::exists(doc_dir_)) {
    doc_dir_ = doc_dir_.parent_path();
  }

  for (const auto &doc_file : out_.doc_files()) {
    const std::filesystem::path doc_src_file_{
        (doc_dir_ / doc_file.filename()).lexically_normal().make_preferred()};
    if (!std::filesystem::exists(doc_src_file_)) {
      return std::unexpected<std::string>("File '" + doc_src_file_.string() +
                                          "' not found.");
    }
    out_.doc_src_files.push_back(doc_src_file_);
  }

  return out_;
}
}; // namespace railos_package_manager
