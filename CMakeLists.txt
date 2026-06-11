cmake_minimum_required(VERSION 3.16)
project(StablecoinTracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(CURL REQUIRED)
find_package(Threads REQUIRED)

option(STABLECOIN_BUILD_BENCHMARKS "Build benchmark executables" ON)
option(STABLECOIN_BUILD_MULTI_SOURCE_ENGINE "Build optional multi-source engine" OFF)

file(GLOB_RECURSE STABLECOIN_SOURCES CONFIGURE_DEPENDS "src/*.cpp")

add_library(stablecoin_core ${STABLECOIN_SOURCES})
target_include_directories(stablecoin_core PUBLIC include)
target_link_libraries(
    stablecoin_core
    PUBLIC
        CURL::libcurl
        Threads::Threads
)

add_executable(StablecoinTracker main.cpp)
target_link_libraries(StablecoinTracker PRIVATE stablecoin_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(
        StablecoinTrackerTests
        tests/test_main.cpp
        tests/test_advanced_predictor.cpp
        tests/test_circuit_breaker.cpp
        tests/test_event_pipeline.cpp
        tests/test_exchange_price_feed.cpp
        tests/test_feature_engineer.cpp
        tests/test_lock_free_queue.cpp
        tests/test_replay_backtester.cpp
        tests/test_replay_price_feed.cpp
        tests/test_replay_report.cpp
        tests/test_risk_engine.cpp
        tests/test_statistics.cpp
    )
    target_link_libraries(StablecoinTrackerTests PRIVATE stablecoin_core)
    add_test(NAME StablecoinTrackerTests COMMAND StablecoinTrackerTests)
endif()

if(STABLECOIN_BUILD_BENCHMARKS)
    add_executable(StablecoinBenchmark benchmarks/stablecoin_benchmark.cpp)
    target_link_libraries(StablecoinBenchmark PRIVATE stablecoin_core)
endif()

if(STABLECOIN_BUILD_MULTI_SOURCE_ENGINE)
    find_package(SQLite3 REQUIRED)
    find_package(nlohmann_json REQUIRED)
    find_path(WEBSOCKETPP_INCLUDE_DIR websocketpp/client.hpp REQUIRED)

    add_executable(StablecoinMultiSourceEngine multi_source_depeg_engine.cpp)
    target_include_directories(
        StablecoinMultiSourceEngine
        PRIVATE
            ${WEBSOCKETPP_INCLUDE_DIR}
    )
    target_link_libraries(
        StablecoinMultiSourceEngine
        PRIVATE
            CURL::libcurl
            Threads::Threads
            SQLite::SQLite3
            nlohmann_json::nlohmann_json
    )
endif()
