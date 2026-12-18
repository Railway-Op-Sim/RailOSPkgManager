#pragma once
#include <expected>
#include <filesystem>
#include <railostools/metadata.hxx>
#include <system_error>
#include <vector>

namespace railos_package_manager {
std::string to_zip_entry_path_(const std::filesystem::path &rel_path);
std::expected<std::filesystem::path, std::string>
create_zip_(const std::filesystem::path &source_dir,
            const std::filesystem::path &zip_file);
class Project : public RailOSTools::Metadata {
  using RailOSTools::Metadata::Metadata;

public:
  std::filesystem::path rly_src_file;
  std::vector<std::filesystem::path> ttb_src_files;
  std::vector<std::filesystem::path> ssn_src_files;
  std::vector<std::filesystem::path> doc_src_files;
  std::vector<std::filesystem::path> img_src_files;
  std::vector<std::filesystem::path> graphic_src_files;
  std::expected<std::filesystem::path, std::string>
  create_package(const std::filesystem::path &out_zip);
};
std::string format_init_error(int err_code);
std::expected<Project, std::string>
load_project(const std::filesystem::path &railos_loc,
             const std::filesystem::path &metadata_file, bool validate = false);
}; // namespace railos_package_manager
