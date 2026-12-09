cmake_minimum_required(VERSION 3.25)
project(cxxdemangle VERSION 0.1.0 LANGUAGES CXX)
include(GNUInstallDirs)

add_library(cxxdemangle INTERFACE)
add_library(cxxdemangle::cxxdemangle ALIAS cxxdemangle)
target_compile_features(cxxdemangle INTERFACE cxx_std_23)
target_include_directories(cxxdemangle INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
include(cmake/cxxdemangleNoExceptions.cmake)
cxxdemangle_disable_exceptions(cxxdemangle BUILD_INTERFACE)

option(CXXDEMANGLE_BUILD_TESTS "Build the offline doctest suite" ${PROJECT_IS_TOP_LEVEL})
set(CXXDEMANGLE_SANITIZERS "" CACHE STRING "Comma-separated sanitizers for tests")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
endif()
if(CXXDEMANGLE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

include(CMakePackageConfigHelpers)
install(TARGETS cxxdemangle EXPORT cxxdemangleTargets)
install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT cxxdemangleTargets NAMESPACE cxxdemangle::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/cxxdemangle")
configure_package_config_file(cmake/cxxdemangleConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/cxxdemangleConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/cxxdemangle")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/cxxdemangleConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY SameMajorVersion)
install(FILES cmake/cxxdemangleNoExceptions.cmake
    "${CMAKE_CURRENT_BINARY_DIR}/cxxdemangleConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/cxxdemangleConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/cxxdemangle")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/LICENSES/LLVM-exception.txt")
    install(FILES LICENSES/LLVM-exception.txt
        DESTINATION "${CMAKE_INSTALL_DATADIR}/cxxdemangle/licenses")
endif()
