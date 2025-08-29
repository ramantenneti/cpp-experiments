cmake_minimum_required(VERSION 3.28)

# Find and include Google Test
find_package(PkgConfig)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(GTEST gtest>=1.10.0)
    pkg_check_modules(GMOCK gmock>=1.10.0)
endif()

if(NOT GTEST_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50.tar.gz
        URL_HASH SHA256=ad7fdba11ea011c1d925b3289cf4af2c66a352e18d4c7264392fead75e919363
    )
    FetchContent_MakeAvailable(googletest)
    set(GTEST_LIBRARIES gtest_main gtest)
    set(GMOCK_LIBRARIES gmock_main gmock)
else()
    set(GTEST_LIBRARIES ${GTEST_LIBRARIES})
    set(GMOCK_LIBRARIES ${GMOCK_LIBRARIES})
endif()

# Common test utilities library
add_library(test_utils STATIC
    common/test_utils.cpp
    common/system_resolver_wrapper.cpp
    common/comparison_framework.cpp
    common/mock_dns_server.cpp
)

target_include_directories(test_utils PUBLIC common)
target_link_libraries(test_utils 
    PRIVATE dns_resolver
    PUBLIC ${GTEST_LIBRARIES} ${GMOCK_LIBRARIES}
)

# Test data library
add_library(test_data STATIC
    data/test_packets.cpp
)
target_include_directories(test_data PUBLIC data)

# Unit tests
set(UNIT_TEST_SOURCES
    unit/test_types.cpp
    unit/test_packet.cpp
    unit/test_cache.cpp
    unit/test_resolver.cpp
)

add_executable(unit_tests ${UNIT_TEST_SOURCES})
target_link_libraries(unit_tests 
    PRIVATE dns_resolver test_utils test_data
    ${GTEST_LIBRARIES} ${GMOCK_LIBRARIES}
)

# Integration tests
set(INTEGRATION_TEST_SOURCES
    integration/test_real_dns.cpp
    integration/test_performance.cpp
    integration/test_posix_compat.cpp
    integration/test_system_comparison.cpp
)

add_executable(integration_tests ${INTEGRATION_TEST_SOURCES})
target_link_libraries(integration_tests 
    PRIVATE dns_resolver test_utils test_data
    ${GTEST_LIBRARIES} ${GMOCK_LIBRARIES}
)

# POSIX API compatibility tests
add_executable(posix_tests
    integration/test_posix_api.cpp
    integration/test_thread_safety.cpp
)
target_link_libraries(posix_tests 
    PRIVATE dns_resolver test_utils
    ${GTEST_LIBRARIES} ${GMOCK_LIBRARIES}
)

# System vs Our Implementation Comparison Tests
add_executable(comparison_tests
    comparison/test_gethostbyname_comparison.cpp
    comparison/test_getaddrinfo_comparison.cpp
    comparison/test_resolver_comparison.cpp
    comparison/test_performance_comparison.cpp
)
target_link_libraries(comparison_tests 
    PRIVATE dns_resolver test_utils test_data
    ${GTEST_LIBRARIES} ${GMOCK_LIBRARIES}
)

# Add all tests to CTest
include(GoogleTest)

gtest_discover_tests(unit_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    PROPERTIES LABELS "unit"
)

gtest_discover_tests(integration_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}  
    PROPERTIES LABELS "integration"
)

gtest_discover_tests(posix_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    PROPERTIES LABELS "posix"
)

gtest_discover_tests(comparison_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    PROPERTIES LABELS "comparison"
)

# Custom test targets
add_custom_target(test_unit
    COMMAND ${CMAKE_CTEST_COMMAND} --label-regex "unit" --output-on-failure
    DEPENDS unit_tests
    COMMENT "Running unit tests"
)

add_custom_target(test_integration  
    COMMAND ${CMAKE_CTEST_COMMAND} --label-regex "integration" --output-on-failure
    DEPENDS integration_tests
    COMMENT "Running integration tests"
)

add_custom_target(test_posix
    COMMAND ${CMAKE_CTEST_COMMAND} --label-regex "posix" --output-on-failure
    DEPENDS posix_tests
    COMMENT "Running POSIX compatibility tests"
)

add_custom_target(test_comparison
    COMMAND ${CMAKE_CTEST_COMMAND} --label-regex "comparison" --output-on-failure
    DEPENDS comparison_tests  
    COMMENT "Running system comparison tests"
)

add_custom_target(test_all
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    DEPENDS unit_tests integration_tests posix_tests comparison_tests
    COMMENT "Running all tests"
)

# Performance benchmarks (optional)
if(BUILD_BENCHMARKS)
    find_package(benchmark QUIET)
    if(benchmark_FOUND)
        add_executable(dns_benchmarks
            benchmarks/resolver_benchmark.cpp
            benchmarks/cache_benchmark.cpp
            benchmarks/packet_benchmark.cpp
        )
        target_link_libraries(dns_benchmarks 
            PRIVATE dns_resolver test_utils benchmark::benchmark
        )
    endif()
endif()

# Test configuration
if(ENABLE_COVERAGE)
    target_compile_options(unit_tests PRIVATE --coverage)
    target_link_options(unit_tests PRIVATE --coverage)
    target_compile_options(integration_tests PRIVATE --coverage)  
    target_link_options(integration_tests PRIVATE --coverage)
    target_compile_options(posix_tests PRIVATE --coverage)
    target_link_options(posix_tests PRIVATE --coverage)
    target_compile_options(comparison_tests PRIVATE --coverage)
    target_link_options(comparison_tests PRIVATE --coverage)
endif()

# Sanitizer support for tests
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(SANITIZER_FLAGS "-fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer")
    target_compile_options(unit_tests PRIVATE ${SANITIZER_FLAGS})
    target_link_options(unit_tests PRIVATE ${SANITIZER_FLAGS})
    target_compile_options(integration_tests PRIVATE ${SANITIZER_FLAGS})
    target_link_options(integration_tests PRIVATE ${SANITIZER_FLAGS})
endif()
