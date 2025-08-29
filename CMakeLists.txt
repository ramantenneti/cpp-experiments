cmake_minimum_required(VERSION 3.28)
project(dns_resolver 
    VERSION 1.0.0 
    DESCRIPTION "Modern C++23 DNS Resolver with POSIX C API"
    LANGUAGES CXX C)

# C++23 standard requirement
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build configuration
set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type")
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)

# Compiler-specific options
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0 -fsanitize=address -fsanitize=undefined")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0 -fsanitize=address -fsanitize=undefined")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")
endif()

# Options
option(BUILD_SHARED_LIBS "Build shared libraries" ON)
option(BUILD_TESTS "Build tests" ON)
option(BUILD_EXAMPLES "Build examples" ON)
option(ENABLE_DOH "Enable DNS over HTTPS support" OFF)
option(ENABLE_DOT "Enable DNS over TLS support" OFF)
option(ENABLE_DNSSEC "Enable DNSSEC validation" OFF)

# Find required packages
find_package(Threads REQUIRED)

# Include directories
include_directories(include)

# Library source files
set(DNS_RESOLVER_SOURCES
    src/resolver.cpp
    src/posix.cpp
    src/packet.cpp
    src/cache.cpp
    src/utils.cpp
)

# Main library target
add_library(dns_resolver ${DNS_RESOLVER_SOURCES})
target_include_directories(dns_resolver 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(dns_resolver PRIVATE Threads::Threads)

# Set library properties
set_target_properties(dns_resolver PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    PUBLIC_HEADER "include/dns/resolver.h;include/dns/posix.h;include/dns/types.h;include/dns/packet.h;include/dns/cache.h"
)

# Conditional dependencies
if(ENABLE_DOH)
    find_package(CURL REQUIRED)
    target_link_libraries(dns_resolver PRIVATE CURL::libcurl)
    target_compile_definitions(dns_resolver PRIVATE ENABLE_DOH=1)
endif()

if(ENABLE_DOT)
    find_package(OpenSSL REQUIRED)
    target_link_libraries(dns_resolver PRIVATE OpenSSL::SSL OpenSSL::Crypto)
    target_compile_definitions(dns_resolver PRIVATE ENABLE_DOT=1)
endif()

if(ENABLE_DNSSEC)
    target_compile_definitions(dns_resolver PRIVATE ENABLE_DNSSEC=1)
endif()

# Testing
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Examples
if(BUILD_EXAMPLES AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/examples/CMakeLists.txt")
    add_subdirectory(examples)
endif()

# Installation
include(GNUInstallDirs)
install(TARGETS dns_resolver
    EXPORT dns_resolverTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/dns
)

install(EXPORT dns_resolverTargets
    FILE dns_resolverTargets.cmake
    NAMESPACE dns_resolver::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/dns_resolver
)

# Package configuration (simplified)
install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
)

# Documentation (optional)
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile.in")
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/docs/Doxyfile.in 
                   ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY)
    add_custom_target(docs
        ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "Generating API documentation with Doxygen" VERBATIM
    )
endif()
