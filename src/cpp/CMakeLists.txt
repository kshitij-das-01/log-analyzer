cmake_minimum_required(VERSION 3.16)

project(LogAnalyzerCpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Source files including Kafka and Ingestor
set(SOURCE_FILES
    src/LogLevel.cpp
    src/LogEntry.cpp
    src/InMemoryIndex.cpp
    src/parser/format.cpp
    src/kafka/kafka_producer.cpp
    src/kafka/kafka_consumer.cpp
    src/kafka/kafka_topic_manager.cpp
    src/ingestor/ingestor.cpp
    src/stream_processor/stream_processor.cpp
    src/stream_processor/enrichment.cpp
)

add_library(log_analyzer_core ${SOURCE_FILES})

# Include directories
target_include_directories(log_analyzer_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# librdkafka v2.16.0 — Homebrew installed on macOS
set(LIBRDKAFKA_ROOT /opt/homebrew/Cellar/librdkafka/2.16.0_1)
target_include_directories(log_analyzer_core PRIVATE ${LIBRDKAFKA_ROOT}/include/librdkafka)
set(LIBRDKAFKA_LIBRARY ${LIBRDKAFKA_ROOT}/lib/librdkafka.dylib)
set(LIBRDKAFKA_CPP_LIBRARY ${LIBRDKAFKA_ROOT}/lib/librdkafka++.dylib)

target_link_libraries(log_analyzer_core PRIVATE ${LIBRDKAFKA_LIBRARY} ${LIBRDKAFKA_CPP_LIBRARY})

# pybind11 bindings module for Python integration
find_package(pybind11 REQUIRED)

# Python extension suffix so the bindings module is importable as
# `log_analyzer_bindings` (e.g. log_analyzer_bindings.cpython-315-darwin.so).
find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(
    COMMAND ${Python3_EXECUTABLE} -c
            "import sysconfig; print(sysconfig.get_config_var('EXT_SUFFIX') or '.so')"
    OUTPUT_VARIABLE LOG_ANALYZER_PY_EXT_SUFFIX
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT LOG_ANALYZER_PY_EXT_SUFFIX)
    set(LOG_ANALYZER_PY_EXT_SUFFIX ".so")
endif()

add_library(log_analyzer_bindings SHARED
    src/bindings/bindings.cpp
)
target_include_directories(log_analyzer_bindings PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${LIBRDKAFKA_ROOT}/include/librdkafka
)
set_target_properties(log_analyzer_bindings PROPERTIES
    PYBIND11_MODULE log_analyzer_bindings
    CXX_STANDARD 17
    PREFIX ""
    SUFFIX "${LOG_ANALYZER_PY_EXT_SUFFIX}"
)
target_link_libraries(log_analyzer_bindings PRIVATE log_analyzer_core pybind11::pybind11 ${LIBRDKAFKA_LIBRARY} ${LIBRDKAFKA_CPP_LIBRARY})

# Python library linking - needed for pybind11 C API symbols
find_package(PythonLibs REQUIRED)
target_link_libraries(log_analyzer_bindings PRIVATE ${PYTHON_LIBRARIES})

# GoogleTest — fetch and build
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)

# Test executable
add_executable(log_analyzer_tests
    tests/test_LogLevel.cpp
    tests/test_LogEntry.cpp
    tests/test_InMemoryIndex.cpp
    tests/test_parser.cpp
    tests/test_stream_processor.cpp
)
target_include_directories(log_analyzer_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${LIBRDKAFKA_ROOT}/include/librdkafka
)
target_link_libraries(log_analyzer_tests PRIVATE log_analyzer_core GTest::gtest_main ${LIBRDKAFKA_LIBRARY} ${LIBRDKAFKA_CPP_LIBRARY})

# Enable testing
include(CTest)
add_test(NAME log_analyzer_tests COMMAND log_analyzer_tests)
