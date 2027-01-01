set(HYPERION_NETWORK_TARGET_NAME HyperionNetwork)

set(HYPERION_PROTOCOL_DIR "${CMAKE_SOURCE_DIR}/ThirdParty/HyperionProtocol")
set(HYPERION_FLATBUFFERS_INCLUDE_DIR "C:/Unreal/Libraries/flatbuffers/include" CACHE PATH "Path to FlatBuffers include directory")

file(READ "${HYPERION_PROTOCOL_DIR}/VERSION" HYPERION_PROTOCOL_VERSION_RAW)
string(STRIP "${HYPERION_PROTOCOL_VERSION_RAW}" HYPERION_PROTOCOL_VERSION)

file(READ "${HYPERION_PROTOCOL_DIR}/SCHEMA_SHA256" HYPERION_SCHEMA_SHA256_RAW)
string(STRIP "${HYPERION_SCHEMA_SHA256_RAW}" HYPERION_SCHEMA_SHA256)

set(HYPERION_PROTOCOL_METADATA_DIR "${CMAKE_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${HYPERION_PROTOCOL_METADATA_DIR}")
file(WRITE "${HYPERION_PROTOCOL_METADATA_DIR}/ProtocolMetadata.h"
"#pragma once\n\n#include <string_view>\n\nnamespace hyperion::network {\n\ninline constexpr std::string_view kExpectedProtocolVersion = \"${HYPERION_PROTOCOL_VERSION}\";\ninline constexpr std::string_view kExpectedSchemaSha256 = \"${HYPERION_SCHEMA_SHA256}\";\n\n}\n"
)

set(HYPERION_NETWORK_PUBLIC_DIR "${CMAKE_SOURCE_DIR}/Source/HyperionNetwork/Public")
set(HYPERION_NETWORK_PRIVATE_DIR "${CMAKE_SOURCE_DIR}/Source/HyperionNetwork/Private")

add_library(${HYPERION_NETWORK_TARGET_NAME} STATIC
  "${HYPERION_NETWORK_PRIVATE_DIR}/Network/ClientWireCodec.cpp"
  "${HYPERION_NETWORK_PRIVATE_DIR}/Network/HyperionSocketClient.cpp"
)

add_library(hyperion::network ALIAS ${HYPERION_NETWORK_TARGET_NAME})

target_include_directories(${HYPERION_NETWORK_TARGET_NAME}
  PUBLIC
    "${HYPERION_NETWORK_PUBLIC_DIR}"
  PRIVATE
    "${HYPERION_NETWORK_PRIVATE_DIR}"
    "${HYPERION_PROTOCOL_METADATA_DIR}"
)

target_include_directories(${HYPERION_NETWORK_TARGET_NAME} SYSTEM
  PRIVATE
    "${HYPERION_PROTOCOL_DIR}"
    "${HYPERION_FLATBUFFERS_INCLUDE_DIR}"
)

target_link_libraries(${HYPERION_NETWORK_TARGET_NAME}
  PUBLIC
    hyperion::domain
)

if(WIN32)
  target_compile_definitions(${HYPERION_NETWORK_TARGET_NAME} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
  target_link_libraries(${HYPERION_NETWORK_TARGET_NAME} PRIVATE ws2_32)
endif()

if(MSVC)
  target_compile_options(${HYPERION_NETWORK_TARGET_NAME} PRIVATE /W4 /WX /utf-8)
else()
  target_compile_options(${HYPERION_NETWORK_TARGET_NAME} PRIVATE -Wall -Wextra -Wpedantic -Werror -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()
