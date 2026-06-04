cmake_minimum_required(VERSION 3.16)

project(yalp
    VERSION      1.0.0
    DESCRIPTION  "MoTeC .ld data-log file writer"
    LANGUAGES    C
)

# ── Options ────────────────────────────────────────────────────────────────────

option(YALP_BUILD_SHARED   "Build yalp as a shared library (DLL/SO)" OFF)
option(YALP_BUILD_EXAMPLES "Build example programs"                       OFF)
option(YALP_BUILD_TESTS    "Build tests"                                  OFF)
option(YALP_INSTALL        "Generate install targets"                     ON)

# When consumed as a submodule, the parent project can set these options before
# add_subdirectory() to suppress examples/tests/install targets it doesn't want.

# ── Detect whether we are the top-level project ────────────────────────────────

if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    set(_YALP_TOPLEVEL ON)
else()
    set(_YALP_TOPLEVEL OFF)
endif()

# Default examples/tests/install to ON only when built standalone.
if(_YALP_TOPLEVEL AND NOT DEFINED YALP_BUILD_EXAMPLES)
    set(YALP_BUILD_EXAMPLES ON)
endif()
if(_YALP_TOPLEVEL AND NOT DEFINED YALP_BUILD_TESTS)
    set(YALP_BUILD_TESTS ON)
endif()

# ── Library target ─────────────────────────────────────────────────────────────

if(YALP_BUILD_SHARED)
    set(_lib_type SHARED)
else()
    set(_lib_type STATIC)
endif()

add_library(yalp ${_lib_type}
    src/full_header.c
    src/yalp.c
)
add_library(yalp::yalp ALIAS yalp)

# Public headers live under include/; consumers get include/ added to their
# include path automatically via the INTERFACE property.
target_include_directories(yalp
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(yalp PUBLIC c_std_11)

# Export symbols when building a DLL on Windows
if(YALP_BUILD_SHARED)
    target_compile_definitions(yalp
        PRIVATE  YALP_BUILDING_DLL
        PUBLIC   YALP_SHARED
    )
endif()

# Strict warnings for our own sources (not propagated to consumers)
if(MSVC)
    target_compile_options(yalp PRIVATE /W4 /WX)
else()
    target_compile_options(yalp PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

set_target_properties(yalp PROPERTIES
    C_VISIBILITY_PRESET   hidden
    VERSION               ${PROJECT_VERSION}
    SOVERSION             ${PROJECT_VERSION_MAJOR}
    EXPORT_NAME           yalp
)

# ── Subdirectories ─────────────────────────────────────────────────────────────

if(YALP_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(YALP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ── Install & packaging ────────────────────────────────────────────────────────

if(YALP_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    # Library and headers
    install(TARGETS yalp
        EXPORT  yalpTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}       # DLL on Windows
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}       # .so on Linux/macOS
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}       # .lib / .a
    )
    install(DIRECTORY include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    # CMake package files so find_package(yalp) works after install
    install(EXPORT yalpTargets
        FILE        yalpTargets.cmake
        NAMESPACE   yalp::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yalp
    )

    configure_package_config_file(
        cmake/yalpConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/yalpConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yalp
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/yalpConfigVersion.cmake
        VERSION       ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/yalpConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/yalpConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yalp
    )
endif()
