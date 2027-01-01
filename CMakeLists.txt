cmake_minimum_required(VERSION 3.20)
project(hyperion_client LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CMake/HyperionDomain.cmake)
include(CMake/HyperionNetwork.cmake)
include(CMake/HyperionStub.cmake)

enable_testing()
add_subdirectory(Tests)
include(CMake/HyperionDomainTests.cmake)

message(STATUS "= CMAKE STATUS =")
message(STATUS "  Project        : ${PROJECT_NAME}")
message(STATUS "  Build Type     : ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard   : ${CMAKE_CXX_STANDARD}")
message(STATUS "  Compiler       : ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  Domain Target  : ${HYPERION_DOMAIN_TARGET_NAME} (alias hyperion::domain)")
message(STATUS "  Network Target : ${HYPERION_NETWORK_TARGET_NAME} (alias hyperion::network)")
message(STATUS "  Stub Targets   : ${HYPERION_STUB_EXE_TARGET}, ${HYPERION_NET_STUB_EXE_TARGET}")
message(STATUS "  Tests Target   : HyperionDomainRunTests (auto-run on build)")
