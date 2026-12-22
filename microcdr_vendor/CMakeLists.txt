cmake_minimum_required(VERSION 3.10)
project(microcdr_vendor)

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_vendor_package REQUIRED)

find_package(microcdr 2.0 QUIET)

ament_vendor(microcdr_vendor
  SATISFIED ${microcdr_FOUND}
  VCS_URL https://github.com/eProsima/Micro-CDR
  VCS_VERSION v2.0.2
)

ament_package()
