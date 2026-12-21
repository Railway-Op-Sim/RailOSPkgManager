cmake_minimum_required(VERSION 3.23)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(RAILOS_PKG_BUILD_TESTS "Build Package Manager Tests" OFF)
option(RAILOS_PKG_APPLICATION "Build Package Manager Application" ON)

set(CURL_VERSION
    "8.24.0"
    CACHE STRING "Specify version of Curl to build with")
set(LIBZIP_VERSION
    "1.12.1"
    CACHE STRING "Specify version of Libzip to build with")
set(RAILOS_PKG_MANAGER_VERSION
    "3.0.0"
    CACHE STRING "Specify semantic version for this project")
set(DIGESTPP_VERSION
    "eb08f17c81dbe91cbdc22b48391f32cdf0704127"
    CACHE STRING "Specify commit for digestpp")
project(
  RailOSPackageManager
  VERSION ${RAILOS_PKG_MANAGER_VERSION}
  LANGUAGES CXX)
message(STATUS "[RailsOSPkgManager]")
message(STATUS "\t- Build Application: ${RAILOS_PKG_APPLICATION}")
message(STATUS "\t- Build Tests: ${RAILOS_PKG_BUILD_TESTS}")
message(STATUS "\t- Curl Version: ${CURL_VERSION}")
message(STATUS "\t- Libzip Version: ${LIBZIP_VERSION}")
message(STATUS "\t- DigestPP Version: ${DIGESTPP_VERSION}")

if(WIN32)
  add_compile_definitions(NOMINMAX)
  if(TARGET zip)
    target_compile_definitions(zip PRIVATE DWORD_MAX=0xffffffffUL)
  else()
    string(APPEND CMAKE_C_FLAGS " -DDWORD_MAX=0xffffffffUL")
  endif()
endif()

# Setup RailOSTools Library
set(RAILOSTOOLS railostools)
set(RAILOSTOOLS_STATIC_LIBRARY ON)
set(RAILOSTOOLS_BUILD_TESTS OFF)

include(FetchContent)
FetchContent_Declare(
  ${RAILOSTOOLS}
  GIT_REPOSITORY https://github.com/Railway-Op-Sim/railostools.git
  GIT_TAG "e75d4d49dd3daaf92afa5b91f12d8bb73425ddd2"
  SOURCE_SUBDIR cpp)
FetchContent_MakeAvailable(${RAILOSTOOLS})

# Setup Curl Library
set(CURL curl)
set(BUILD_SHARED_LIBS OFF)
set(BUILD_CURL_EXE OFF)
set(BUILD_TESTING
    OFF
    CACHE BOOL "
  " FORCE)
set(CURL_DISABLE_INSTALL OFF)
set(CURL_USE_LIBPSL OFF)
set(CURL_USE_LIBSSH2 OFF)
set(CURL_ZLIB OFF)
set(CURL_BROTLI OFF)
set(CURL_ZSTD OFF)
set(CURL_DISABLE_COOKIES ON)
set(CURL_DISABLE_ALTSVC ON)
set(CURL_DISABLE_HSTS ON)
set(CURL_DISABLE_NETRC ON)
set(CURL_DISABLE_DOH ON)
set(CURL_DISABLE_AWS ON)
set(CURL_DISABLE_HTTP_AUTH ON)
set(CURL_DISABLE_PROXY ON)
set(CURL_DISABLE_SHUFFLE_DNS ON)
if(WIN32)
  set(CURL_USE_OPENSSL OFF)
  set(CURL_USE_SCHANNEL ON)
else()
  set(CURL_USE_OPENSSL ON)
  set(CURL_USE_SCHANNEL OFF)
endif()

# Setup Zip Library
set(LIBZIP libzip)
set(ENABLE_BZIP2 OFF)
set(ENABLE_LZMA OFF)
set(ENABLE_ZSTD OFF)
set(BUILD_EXAMPLES OFF)
set(BUILD_TOOLS OFF)
set(BUILD_OSSFUZZ OFF)
set(BUILD_DOC OFF)
set(LIBZIP_DO_INSTALL OFF)
set(ENABLE_WINDOWS_CRYPTO OFF)
set(ENABLE_OPENSSL OFF)
set(ENABLE_GNUTLS OFF)
set(ENABLE_MBEDTLS OFF)
set(ENABLE_COMMONCRYPTO OFF)
set(BUILD_REGRESS OFF)

# Setup digestpp Library
set(DIGESTPP digestpp)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/library)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/application)

# Define test suite compilation
if(RAILOS_PKG_BUILD_TESTS)
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/tests)
endif()
