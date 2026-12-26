include_guard(GLOBAL)
cmake_minimum_required(VERSION 3.15...3.31)


# Yaml-cpp
find_package(yaml-cpp REQUIRED)
if (yaml-cpp_FOUND)
    message(STATUS "Yaml-cpp version: ${yaml-cpp_VERSION}")
    include_directories(${yaml-cpp_INCLUDE_DIRS})
else()
    message(FATAL_ERROR "Yaml-cpp not found")
endif ()
# !Yaml-cpp