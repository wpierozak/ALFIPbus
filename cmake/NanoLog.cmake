set(NANOLOG_RUNTIME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/NanoLog/runtime")

add_library(NanoLog STATIC
    "${NANOLOG_RUNTIME_DIR}/Cycles.cc"
    "${NANOLOG_RUNTIME_DIR}/Util.cc"
    "${NANOLOG_RUNTIME_DIR}/Log.cc"
    "${NANOLOG_RUNTIME_DIR}/NanoLog.cc"
    "${NANOLOG_RUNTIME_DIR}/RuntimeLogger.cc"
    "${NANOLOG_RUNTIME_DIR}/TimeTrace.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/NanoLogGeneratedStub.cc"
)

set_target_properties(NanoLog PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_include_directories(NanoLog SYSTEM PUBLIC
    "${NANOLOG_RUNTIME_DIR}"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(NanoLog PRIVATE "SHELL:-include cstdint" "SHELL:-include limits")
endif()

target_link_libraries(NanoLog PUBLIC Threads::Threads)
if(UNIX AND NOT APPLE)
    target_link_libraries(NanoLog PUBLIC rt)
endif()

add_executable(decompressor
    "${NANOLOG_RUNTIME_DIR}/LogDecompressor.cc"
)

set_target_properties(decompressor PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(decompressor PRIVATE "SHELL:-include cstdint" "SHELL:-include limits")
endif()

target_link_libraries(decompressor PRIVATE NanoLog)
