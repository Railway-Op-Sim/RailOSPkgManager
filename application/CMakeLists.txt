set(RAILOS_PKG_LIBRARY railospkg)
set(QT_VERSION_MAJOR 6)
set(APP_ICON_RESOURCE_WINDOWS "${CMAKE_CURRENT_SOURCE_DIR}/img/appicon.rc")

find_package(QT NAMES Qt6)
find_package(
  Qt${QT_VERSION_MAJOR}
  COMPONENTS Widgets LinguistTools Core Gui
  REQUIRED)

# Define main application
file(GLOB RAILOS_PKG_MANAGER_APP_FILES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cxx)
file(GLOB_RECURSE RAILOS_PKG_MANAGER_INCLUDE_FILES
     ${CMAKE_CURRENT_SOURCE_DIR}/include/*.hxx)
add_executable(
  ${PROJECT_NAME}
  ${CMAKE_CURRENT_SOURCE_DIR}/main.cxx ${RAILOS_PKG_MANAGER_APP_FILES}
  ${RAILOS_PKG_MANAGER_INCLUDE_FILES} ${APP_ICON_RESOURCE_WINDOWS})
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  if(MSVC)
    target_compile_options(${PROJECT_NAME} INTERFACE
      $<$<CONFIG:Release>:/O2 /Oi /Gy /arch:AVX2>
    )
    target_link_options(${PROJECT_NAME} INTERFACE
      $<$<CONFIG:Release>:/OPT:REF /OPT:ICF>
    )
  else()
   target_compile_options(${PROJECT_NAME} INTERFACE
      $<$<CONFIG:Release>:-O3 -DNDEBUG>
    )
  endif()
endif()
target_include_directories(${PROJECT_NAME}
                           PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(${PROJECT_NAME} PRIVATE ${RAILOS_PKG_LIBRARY})
target_link_libraries(
  ${PROJECT_NAME} PUBLIC Qt${QT_VERSION_MAJOR}::Widgets
                         Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Gui)
set_target_properties(${PROJECT_NAME} PROPERTIES AUTOMOC ON)

if (CMAKE_BUILD_TYPE STREQUAL "Release")
set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)
endif()
set(CMAKE_CXX_FLAGS
    "${CMAKE_CXX_FLAGS} -DRAILOS_PKG_MANAGER_VERSION=\\\"${RAILOS_PKG_MANAGER_VERSION}\\\" "
)
if(WIN32 AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set_target_properties(${PROJECT_NAME} PROPERTIES LINK_FLAGS -mwindows)
endif()
