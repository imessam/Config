cmake_minimum_required(VERSION 3.15...3.31)

get_filename_component(_config_root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
include(${_config_root}/cpp/cmake/common.cmake)

if(NOT TARGET config_utils)
  add_library(config_utils STATIC
    ${CMAKE_CURRENT_LIST_DIR}/config_loader.cpp
  )
  add_library(config_utils::config_utils ALIAS config_utils)

  target_compile_features(config_utils PUBLIC cxx_std_23)

  target_include_directories(config_utils PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/../include>
    $<INSTALL_INTERFACE:include>
  )

  target_link_libraries(config_utils PUBLIC yaml-cpp)

  if(CONFIG_IS_STANDALONE)
    install(TARGETS config_utils
      EXPORT ConfigTargets
      ARCHIVE DESTINATION lib
      LIBRARY DESTINATION lib
      RUNTIME DESTINATION bin
      INCLUDES DESTINATION include
    )
    install(DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/../include/
      DESTINATION include
    )
  endif()
endif()
