#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <railospkg/github.hxx>
#include <railospkg/system.hxx>
#include <railostools/metadata.hxx>
#include <vector>

#ifndef TEST_DATA_DIRECTORY
#error TEST_DATA_DIRECTORY must be defined
#endif

void touch_file(const std::filesystem::path file_name) {
  if (file_name.has_parent_path()) {
    std::filesystem::create_directories(file_name.parent_path());
  }
  std::ofstream{file_name, std::ios::app};
}

bool set_env(const char *name, const char *value) {
#ifdef _WIN32
  return _putenv_s(name, value) == 0;
#else
  return ::setenv(name, value, 1) == 0;
#endif
}

TEST_CASE("Test uninstall of package", "[uninstall]") {
  const std::filesystem::path railos_loc_{
      std::filesystem::temp_directory_path() / "railos_pkg_test"};
  const std::filesystem::path test_data_{
      std::filesystem::path{TEST_DATA_DIRECTORY} /
      std::filesystem::path{"test_metadata.toml"}},
      metadata_dir_{railos_loc_ / "Railway/Metadata"},
      ttb_dir_{railos_loc_ / "Railway/Program_Timetables"},
      rly_dir_{railos_loc_ / "Railway/Railways"},
      ssn_dir_{railos_loc_ / "Railway/Sessions"},
      img_dir_{railos_loc_ / "Railway/Images"},
      graphic_dir_{railos_loc_ / "Railway/Graphics"},
      doc_dir_{railos_loc_ / "Railway/Documentation/demo_route"};
  std::filesystem::create_directories(metadata_dir_);
  std::filesystem::create_directories(ttb_dir_);
  std::filesystem::create_directories(rly_dir_);
  std::filesystem::create_directories(ssn_dir_);
  std::filesystem::create_directories(doc_dir_);
  std::filesystem::create_directories(img_dir_);
  std::filesystem::create_directories(graphic_dir_);
  const std::filesystem::path ttb_file_{ttb_dir_ / "demo_route.ttb"},
      rly_file_{rly_dir_ / "demo_route.rly"},
      ssn_file_1_{ssn_dir_ / "demo_route.ssn"},
      ssn_file_2_{ssn_dir_ / "alt_demo_route.ssn"},
      graphic_file_{graphic_dir_ / "demo_route_icon.jpg"},
      img_file_{img_dir_ / "demo_route.bmp"},
      toml_file_{metadata_dir_ / "demo_route.toml"};
  touch_file(ttb_file_);
  touch_file(rly_file_);
  touch_file(ssn_file_1_);
  touch_file(ssn_file_2_);
  touch_file(img_file_);
  touch_file(graphic_file_);
  std::filesystem::copy_file(test_data_, toml_file_);
  const auto metadata_{RailOSTools::Metadata{toml_file_, false}};

  SECTION("Remove all installed files") {
    REQUIRE(std::filesystem::exists(ttb_file_));
    REQUIRE(std::filesystem::exists(rly_file_));
    REQUIRE(std::filesystem::exists(ssn_file_1_));
    REQUIRE(std::filesystem::exists(ssn_file_2_));
    REQUIRE(std::filesystem::exists(img_file_));
    REQUIRE(std::filesystem::exists(graphic_file_));
    REQUIRE(std::filesystem::exists(toml_file_));
    const std::expected<std::vector<std::filesystem::path>,
                        railos_package_manager::UninstallError>
        erased_{railos_package_manager::uninstall(railos_loc_, metadata_)};
    REQUIRE(erased_.has_value());
    REQUIRE(erased_.value().size() == 8);
    CHECK(erased_.value()[0] == rly_file_);
    CHECK(erased_.value()[1] == doc_dir_);
    CHECK(erased_.value()[2] == ttb_file_);
    CHECK(erased_.value()[3] == ssn_file_1_);
    CHECK(erased_.value()[4] == ssn_file_2_);
    CHECK(erased_.value()[5] == img_file_);
    CHECK(erased_.value()[6] == graphic_file_);
    CHECK(erased_.value()[7] == toml_file_);
    CHECK(!std::filesystem::exists(ttb_file_));
    CHECK(!std::filesystem::exists(rly_file_));
    CHECK(!std::filesystem::exists(ssn_file_1_));
    CHECK(!std::filesystem::exists(ssn_file_2_));
    CHECK(!std::filesystem::exists(img_file_));
    CHECK(!std::filesystem::exists(graphic_file_));
    CHECK(!std::filesystem::exists(toml_file_));
  }
}

TEST_CASE("Test zip name retrieval", "[fetch_github]") {

  SECTION("Project with country code") {
    const std::string project_name_{"GB-London-Euston"};
    const auto result_{
        railos_package_manager::zip_file_name_(project_name_, "main")};
    CHECK(result_.first == "GB_London_Euston_main.zip");
    REQUIRE(result_.second.has_value());
    CHECK(result_.second.value() == "GB");
  }

  SECTION("Project without country code") {
    const std::string project_name_{"London-Euston"};
    const auto result_{
        railos_package_manager::zip_file_name_(project_name_, "main")};
    CHECK(result_.first == "London_Euston_main.zip");
    CHECK(!result_.second.has_value());
  }

  SECTION("Project download") {
    const auto download_{railos_package_manager::fetch_from_github_(
        "Railway-Op-Sim/GB-Cardiff-Valley-Lines", "v1.0.1")};
    if (!download_.has_value()) {
      FAIL("Expected successful download for '"
           << download_.error().url << "': " << download_.error().error);
    }
    CHECK(std::filesystem::exists(download_.value()));
    std::filesystem::remove(download_.value());
  }
}

TEST_CASE("Test extracting zip archive.", "[unzip]") {
  const std::filesystem::path zip_file_{
      std::filesystem::path{TEST_DATA_DIRECTORY} /
      "Cardiff-Valley-Lines_v1_0_1.zip"};
  const std::filesystem::path out_dir_{std::filesystem::temp_directory_path()};
  SECTION("Unarchive Cardiff Route") {
    const auto unzip_result_{
        railos_package_manager::unzip_package_(zip_file_, out_dir_)};

    if (!unzip_result_.has_value()) {
      FAIL("Test failed with " + unzip_result_.error());
    }

    CHECK(unzip_result_.value().second.size() == 6);
    CHECK(unzip_result_.value().first == "Cardiff-Valley-Lines_v1_0_1");
    CHECK(std::filesystem::exists(
        out_dir_ /
        "Cardiff-Valley-Lines_v1_0_1/Railways/Cardiff_Valley_Lines.rly"));
    CHECK(std::filesystem::exists(out_dir_ /
                                  "Cardiff-Valley-Lines_v1_0_1/Program "
                                  "timetables/Cardiff_Valley_Lines.ttb"));
    CHECK(std::filesystem::exists(
        out_dir_ / "Cardiff-Valley-Lines_v1_0_1/Sessions/"
                   "Cardiff_Valley_Lines_Pre_start_session.ssn"));
    CHECK(std::filesystem::exists(out_dir_ /
                                  "Cardiff-Valley-Lines_v1_0_1/Metadata/"
                                  "Cardiff_Valley_Lines.toml"));
    CHECK(
        std::filesystem::exists(out_dir_ / "Cardiff-Valley-Lines_v1_0_1/Images/"
                                           "ValleyLines.bmp"));
    CHECK(std::filesystem::exists(
        out_dir_ / "Cardiff-Valley-Lines_v1_0_1/Documentation/README.pdf"));
    std::filesystem::remove_all(unzip_result_.value().first);
  }
}

TEST_CASE("Test get project hash", "[hashing]") {
  const std::filesystem::path test_data_{
      std::filesystem::path{TEST_DATA_DIRECTORY} /
      std::filesystem::path{"Cardiff-Valley-Lines_v1_0_1.zip"}};

  const auto hash_{railos_package_manager::hash_project_(test_data_)};

  if (!hash_.has_value()) {
    FAIL("Failed to hash project " + hash_.error());
  }

  REQUIRE(hash_.has_value());
  CHECK(hash_.value() ==
        "f1b4958c78d3fa30854dcd64519a53d92642a34b1b9b64c55ca9343515348792");
}

TEST_CASE("Test full installation", "[install]") {
  const std::filesystem::path temp_dir_{std::filesystem::temp_directory_path() /
                                        "project_install_test"};
  std::filesystem::create_directories(temp_dir_ / "Railways");
  std::filesystem::create_directories(temp_dir_ / "Program timetables");
  std::filesystem::create_directories(temp_dir_ / "Sessions");
  std::filesystem::create_directories(temp_dir_ / "Documentation");
  std::filesystem::create_directories(temp_dir_ / "Metadata");
  std::filesystem::create_directories(temp_dir_ / "Images");
  std::filesystem::create_directories(temp_dir_ / "Graphics");
  const auto result_{railos_package_manager::install_github_project(
      "Railway-Op-Sim/GB-Cardiff-Valley-Lines", "v1.0.1", temp_dir_)};

  SECTION("Check install success.") {

    if (!result_.has_value()) {
      FAIL("Failed to install project " + result_.error());
    }
    CHECK(result_.value() ==
          "411e3f8977711b44dfd6636aaefbd135b9cf95fe8891a3da6277f346f9d51f78");
  }

  std::filesystem::remove_all(temp_dir_);
}

TEST_CASE("Test loading of installed projects.") {
  const std::filesystem::path temp_dir_{std::filesystem::temp_directory_path() /
                                        "project_list_test"};
  std::filesystem::create_directories(temp_dir_ / "Railways");
  std::filesystem::create_directories(temp_dir_ / "Program timetables");
  std::filesystem::create_directories(temp_dir_ / "Sessions");
  std::filesystem::create_directories(temp_dir_ / "Documentation");
  std::filesystem::create_directories(temp_dir_ / "Metadata");
  std::filesystem::create_directories(temp_dir_ / "Images");
  std::filesystem::create_directories(temp_dir_ / "Graphics");
  std::filesystem::create_directories(temp_dir_ / "config/railos_pkg_hashes");
  const std::filesystem::path test_data_{
      std::filesystem::path{TEST_DATA_DIRECTORY} /
      std::filesystem::path{"test_metadata.toml"}};

  std::filesystem::copy(test_data_,
                        temp_dir_ / "Metadata" / test_data_.filename(),
                        std::filesystem::copy_options::overwrite_existing);
  set_env("RAILOS_PKG_MANAGER_CONFIG_FILE",
          (temp_dir_ / "config/railospkg.cfg").string().c_str());

  const std::filesystem::path hash_file_{
      temp_dir_ / "config/railos_pkg_hashes" / "test_metadata.sha256"};

  const std::string hash_{
      "41b2e2f35159b5eb258e60cf9ce382c8373da8fb3c9fe084e373d2370356ca7f"};
  std::ofstream out_{hash_file_};
  out_ << hash_;
  out_.close();

  SECTION("Check project listing", "[projects]") {
    const auto pkgs_{railos_package_manager::get_installed(temp_dir_)};
    if (!pkgs_.has_value()) {
      FAIL("Package listing failed - " + pkgs_.error().error_msg.value_or(""));
    }
    REQUIRE(pkgs_.value().contains(hash_));
    CHECK(pkgs_.value().at(hash_).name() == "demo_route");
  }
  std::filesystem::remove_all(temp_dir_);
}

TEST_CASE("Test GitHub Project Listing") {
  const auto repos_{railos_package_manager::get_repositories()};

  if (!repos_.has_value()) {
    FAIL("Failed to get repo listings " + repos_.error());
  }
  CHECK(repos_.value().size() > 0);
}
