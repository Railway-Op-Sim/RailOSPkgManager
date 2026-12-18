include(CTest)

set(CATCH2 Catch2)
set(RAILOS_PKG_LIBRARY railospkg)

FetchContent_Declare(
  ${CATCH2}
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.16.1)

FetchContent_MakeAvailable(${CATCH2})

message(STATUS "Lib ${RAILOS_PKG_LIBRARY}")
list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
include(Catch)
set(RAILOS_PKG_TESTS railospkg_tests)
file(GLOB RAILOS_PKG_TEST_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/test*.cxx)
add_executable(${RAILOS_PKG_TESTS} ${RAILOS_PKG_TEST_SRCS})
target_link_libraries(${RAILOS_PKG_TESTS} PUBLIC ${RAILOS_PKG_LIBRARY}
                                                 Catch2::Catch2WithMain)
target_compile_definitions(
  ${RAILOS_PKG_TESTS}
  PRIVATE TEST_DATA_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/data")
catch_discover_tests(${RAILOS_PKG_TESTS})
