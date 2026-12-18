#include <expected>
#include <railospkg/github.hxx>

namespace railos_package_manager {
size_t write_to_string_(void *contents, size_t size, size_t nmemb,
                        std::string *output) {
  size_t totalSize = size * nmemb;
  output->append(static_cast<char *>(contents), totalSize);
  return totalSize;
}
std::expected<std::map<std::string, std::string>, std::string>
get_repositories() {
  std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl_{curl_easy_init(),
                                                            curl_easy_cleanup};
  std::map<std::string, std::string> lines_;
  CURLcode result_;
  curl_easy_setopt(curl_.get(), CURLOPT_URL,
                   std::string(GITHUB_RAILOS_PKG_REGISTRY_).c_str());
  std::string buffer_;
  struct curl_slist *headers_ = nullptr;
  headers_ =
      curl_slist_append(headers_, "User-Agent: C++ libcurl Repo Fetcher");
  curl_easy_setopt(curl_.get(), CURLOPT_HTTPHEADER, headers_);
  curl_easy_setopt(curl_.get(), CURLOPT_FAILONERROR, true);
  curl_easy_setopt(curl_.get(), CURLOPT_SSL_VERIFYPEER, false);
  curl_easy_setopt(curl_.get(), CURLOPT_WRITEDATA, &buffer_);
  curl_easy_setopt(curl_.get(), CURLOPT_WRITEFUNCTION, write_to_string_);
  curl_easy_setopt(curl_.get(), CURLOPT_FOLLOWLOCATION, 1);
  curl_easy_setopt(curl_.get(), CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
  result_ = curl_easy_perform(curl_.get());

  long http_code_ = 0;
  if (result_ == CURLE_OK) {
    curl_easy_getinfo(curl_.get(), CURLINFO_RESPONSE_CODE, &http_code_);
  }

  curl_slist_free_all(headers_);
  curl_easy_cleanup(curl_.get());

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

  std::stringstream ss(buffer_);
  std::string line_;
  while (std::getline(ss, line_)) {
    // Clean up potential Carriage Return (\r) windows line endings if they
    // exist
    if (!line_.empty() && line_.back() == '\r') {
      line_.pop_back();
    }

    const auto pos = line_.find(' ');
    if (line_.empty() || pos == std::string::npos) {
      continue;
    }

    // Skip empty lines
    lines_.insert({line_.substr(0, pos), line_.substr(pos + 1)});
  }

  return lines_;
}
}; // namespace railos_package_manager
