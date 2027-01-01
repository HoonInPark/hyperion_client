set(HYPERION_STUB_LIB_TARGET HyperionStub)
set(HYPERION_STUB_EXE_TARGET HyperionClientStub)
set(HYPERION_NET_STUB_EXE_TARGET HyperionNetClientStub)

set(HYPERION_STUB_PUBLIC_DIR "${CMAKE_SOURCE_DIR}/Source/HyperionStub/Public")
set(HYPERION_STUB_PRIVATE_DIR "${CMAKE_SOURCE_DIR}/Source/HyperionStub/Private")

add_library(${HYPERION_STUB_LIB_TARGET} STATIC
  "${HYPERION_STUB_PRIVATE_DIR}/Stub/StubLogSink.cpp"
  "${HYPERION_STUB_PRIVATE_DIR}/Stub/LoopbackServerStub.cpp"
  "${HYPERION_STUB_PRIVATE_DIR}/Stub/StubScenarioRunner.cpp"
)

add_library(hyperion::stub ALIAS ${HYPERION_STUB_LIB_TARGET})

target_include_directories(${HYPERION_STUB_LIB_TARGET}
  PUBLIC
    "${HYPERION_STUB_PUBLIC_DIR}"
  PRIVATE
    "${HYPERION_STUB_PRIVATE_DIR}"
)

target_link_libraries(${HYPERION_STUB_LIB_TARGET}
  PUBLIC
    hyperion::domain
)

if(MSVC)
  target_compile_options(${HYPERION_STUB_LIB_TARGET} PRIVATE /W4 /WX /utf-8)
else()
  target_compile_options(${HYPERION_STUB_LIB_TARGET} PRIVATE -Wall -Wextra -Wpedantic -Werror -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

add_executable(${HYPERION_STUB_EXE_TARGET}
  "${HYPERION_STUB_PRIVATE_DIR}/Stub/Main.cpp"
)

target_link_libraries(${HYPERION_STUB_EXE_TARGET}
  PRIVATE
    hyperion::stub
)

if(MSVC)
  target_compile_options(${HYPERION_STUB_EXE_TARGET} PRIVATE /W4 /WX /utf-8)
else()
  target_compile_options(${HYPERION_STUB_EXE_TARGET} PRIVATE -Wall -Wextra -Wpedantic -Werror -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

add_executable(${HYPERION_NET_STUB_EXE_TARGET}
  "${HYPERION_STUB_PRIVATE_DIR}/Stub/NetClientMain.cpp"
)

target_link_libraries(${HYPERION_NET_STUB_EXE_TARGET}
  PRIVATE
    hyperion::stub
    hyperion::network
)

if(MSVC)
  target_compile_options(${HYPERION_NET_STUB_EXE_TARGET} PRIVATE /W4 /WX /utf-8)
else()
  target_compile_options(${HYPERION_NET_STUB_EXE_TARGET} PRIVATE -Wall -Wextra -Wpedantic -Werror -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()
