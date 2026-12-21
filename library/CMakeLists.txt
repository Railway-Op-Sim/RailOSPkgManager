set(RAILOS_PKG_LIBRARY railospkg)
set(RAILOS_PKG_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
file(GLOB RAILOS_PKG_MANAGER_SRC_FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx)
add_library(${RAILOS_PKG_LIBRARY} STATIC ${RAILOS_PKG_MANAGER_SRC_FILES})
if(MSVC)
  target_compile_options(${RAILOS_PKG_LIBRARY} INTERFACE
    $<$<CONFIG:Release>:/O2 /Oi /Gy /arch:AVX2>
  )
  target_link_options(${RAILOS_PKG_LIBRARY} INTERFACE
    $<$<CONFIG:Release>:/OPT:REF /OPT:ICF>
  )
else()
  target_compile_options(${RAILOS_PKG_LIBRARY} INTERFACE
    $<$<CONFIG:Release>:-O3 -DNDEBUG>
  )
endif()
target_include_directories(${RAILOS_PKG_LIBRARY}
                           PUBLIC ${RAILOS_PKG_INCLUDE_DIR})
string(REPLACE "." "_" CURL_TAG "curl-${CURL_VERSION}")

FetchContent_Declare(
  ${CURL}
  GIT_REPOSITORY https://github.com/curl/curl.git
  GIT_TAG ${CURL_TAG})
FetchContent_MakeAvailable(${CURL})

# Setup Zlib Library
set(ZLIB zlib)
set(ZLIB_BUILD_SHARED OFF)
set(ZLIB_BUILD_STATIC ON)
set(ZLIB_BUILD_TESTING OFF)
set(ZLIB_INSTALL OFF)
FetchContent_Declare(
  ${ZLIB}
  GIT_REPOSITORY https://github.com/madler/zlib.git
  GIT_TAG v1.3.1)
FetchContent_MakeAvailable(${ZLIB})
if(WIN32)
  add_compile_definitions(NOMINMAX)
  if(TARGET zip)
    target_compile_definitions(zip PRIVATE DWORD_MAX=0xffffffffUL)
  else()
    string(APPEND CMAKE_C_FLAGS " -DDWORD_MAX=0xffffffffUL")
  endif()
endif()
add_library(ZLIB::ZLIB ALIAS zlibstatic)
set(ZLIB_INCLUDE_DIR "${zlib_SOURCE_DIR}")
set(ZLIB_LIBRARY zlibstatic)

FetchContent_Declare(
  ${LIBZIP}
  GIT_REPOSITORY https://github.com/nih-at/libzip
  GIT_TAG v${LIBZIP_VERSION})
FetchContent_MakeAvailable(${LIBZIP})

FetchContent_Declare(
  ${DIGESTPP}
  GIT_REPOSITORY https://github.com/kerukuro/digestpp.git
  GIT_TAG ${DIGESTPP_VERSION})
FetchContent_MakeAvailable(${DIGESTPP})

# Link dependencies to RailOSPkgManager Library
target_link_libraries(${RAILOS_PKG_LIBRARY} PUBLIC ${RAILOSTOOLS})
target_link_libraries(${RAILOS_PKG_LIBRARY} PUBLIC libcurl)
target_link_libraries(${RAILOS_PKG_LIBRARY} PUBLIC ${LIBZIP}::zip)
target_include_directories(${RAILOS_PKG_LIBRARY}
                           PUBLIC ${${DIGESTPP}_SOURCE_DIR})
target_include_directories(
  ${RAILOS_PKG_LIBRARY}
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../include"
  PUBLIC "${RAILOSTOOLS_SOURCE_DIR}/cpp")
