cmake_minimum_required(VERSION 3.28)

# Simple example executable
add_executable(simple_lookup simple_lookup.cpp)
target_link_libraries(simple_lookup PRIVATE dns_resolver)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(simple_lookup PRIVATE -fsanitize=address,undefined)
    target_link_options(simple_lookup PRIVATE -fsanitize=address,undefined)
endif()

# POSIX API example (C)
add_executable(posix_example posix_example.c)
target_link_libraries(posix_example PRIVATE dns_resolver)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(posix_example PRIVATE -fsanitize=address,undefined)
    target_link_options(posix_example PRIVATE -fsanitize=address,undefined)
endif()

# Comparison demo
add_executable(resolver_comparison comparison_demo.cpp)
target_link_libraries(resolver_comparison PRIVATE dns_resolver)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(resolver_comparison PRIVATE -fsanitize=address,undefined)
    target_link_options(resolver_comparison PRIVATE -fsanitize=address,undefined)
endif()

# Additional test for getaddrinfo
add_executable(getaddrinfo_test getaddrinfo_test.c)
set_target_properties(getaddrinfo_test PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
)
target_link_libraries(getaddrinfo_test PRIVATE dns_resolver)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(getaddrinfo_test PRIVATE -fsanitize=address,undefined)
    target_link_options(getaddrinfo_test PRIVATE -fsanitize=address,undefined)
endif()
