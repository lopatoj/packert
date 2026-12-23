cmake_minimum_required(VERSION 3.16)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/package.xml")
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/package.xml" _pkg_xml)
  string(
    REGEX MATCH "<version>([0-9]+\\.[0-9]+\\.[0-9]+)</version>" _ "${_pkg_xml}")
  set(_packert_version ${CMAKE_MATCH_1})
else()
  set(_packert_version 0.0.0)
endif()
project(packert VERSION ${_packert_version} LANGUAGES C)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(microcdr_vendor REQUIRED)
find_package(microcdr REQUIRED)

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/include/packert/version.h.in
  ${CMAKE_CURRENT_BINARY_DIR}/include/packert/version.h
  @ONLY)

add_library(${PROJECT_NAME} STATIC src/packert.c)
add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})
target_compile_features(${PROJECT_NAME} PUBLIC c_std_99)
target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(${PROJECT_NAME} PUBLIC microcdr)

include(CTest)

if(BUILD_TESTING)
  find_package(unity REQUIRED)

  function(packert_add_test name)
    add_executable(test_${name} test/test_${name}.c)
    target_link_libraries(test_${name} PRIVATE packert unity::framework)
    add_test(NAME ${name} COMMAND test_${name})
  endfunction()

  packert_add_test(init)
  packert_add_test(ready)
  packert_add_test(header)
  packert_add_test(crc)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(
  TARGETS ${PROJECT_NAME}
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/include/packert/version.h
          DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/packert)

install(EXPORT export_packert
  NAMESPACE packert::
  DESTINATION share/packert/cmake)

configure_package_config_file(
  cmake/packertConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/packertConfig.cmake
  INSTALL_DESTINATION share/packert/cmake)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/packertConfigVersion.cmake
  COMPATIBILITY SameMajorVersion)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/packertConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/packertConfigVersion.cmake
  DESTINATION share/packert/cmake)
