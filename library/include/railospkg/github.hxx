#pragma once

#include <curl/curl.h>
#include <expected>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace railos_package_manager {
constexpr std::string_view GITHUB_RAILOS_PKG_REGISTRY_ =
    "https://raw.githubusercontent.com/Railway-Op-Sim/RailOSPkgManager/refs/"
    "heads/registry-data/data/github_registry.dat";

size_t write_to_string_(void *contents, size_t size, size_t nmemb,
                        std::string *output);

std::expected<std::map<std::string, std::string>, std::string>
get_repositories();
}; // namespace railos_package_manager
