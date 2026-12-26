cmake_minimum_required(VERSION 3.15...3.31)

project(Config VERSION 1.0.0
               DESCRIPTION "Standalone C++20 and Python YAML/environment configuration loader"
               LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  message(STATUS "Setting build type to 'Release' as none was specified.")
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif()

set(CONFIG_IS_STANDALONE TRUE)

option(ENABLE_TESTS "Enable C++ tests" OFF)

include(CTest)
include(CMakePackageConfigHelpers)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/cpp/src)

if(ENABLE_TESTS)
  add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/cpp/tests)
endif()

set(CONFIG_CMAKE_DIR lib/cmake/Config)

install(EXPORT ConfigTargets
  NAMESPACE config_utils::
  DESTINATION ${CONFIG_CMAKE_DIR}
)

configure_package_config_file(
  ${CMAKE_CURRENT_LIST_DIR}/cpp/cmake/ConfigConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/ConfigConfig.cmake
  INSTALL_DESTINATION ${CONFIG_CMAKE_DIR}
)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/ConfigConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/ConfigConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/ConfigConfigVersion.cmake
  DESTINATION ${CONFIG_CMAKE_DIR}
)
