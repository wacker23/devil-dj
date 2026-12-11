cmake_minimum_required(VERSION 3.25)

# Link the MSVC C++ runtime statically (/MT, /MTd) so Devil-DJ.exe runs on machines without the
# Visual C++ Redistributable. Must match the vcpkg triplet (x64-windows-static) and be set before project().
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# P8-11: Release builds write a PDB too (the exe stays the same size; the PDB is kept per release, docs/RELEASE.md,
# to read crash files from testers - P8-10).
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,Release>:ProgramDatabase>")

project(DevilDJ VERSION 1.0.0 LANGUAGES C CXX)
# P8-11: the pre-release label ("rc.1", "rc.2", ...; "" for a final release). The app, the installer and the git tag
# read the version from these two lines (tools/version.ps1, docs/RELEASE.md).
set(DEVILDJ_PRERELEASE "rc.3")
if(DEVILDJ_PRERELEASE)
    set(DEVILDJ_VERSION_STRING "${PROJECT_VERSION}-${DEVILDJ_PRERELEASE}")
else()
    set(DEVILDJ_VERSION_STRING "${PROJECT_VERSION}")
endif()
if(MSVC)
    add_link_options($<$<CONFIG:Release>:/DEBUG> $<$<CONFIG:Release>:/OPT:REF> $<$<CONFIG:Release>:/OPT:ICF>)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(DEVILDJ_WARNINGS_AS_ERRORS "Treat compiler warnings as errors (on in CI)" OFF)

# Compiler flags for Devil-DJ's own targets. Link this into every target we write.
add_library(devildj_compile_options INTERFACE)
add_library(devildj::compile_options ALIAS devildj_compile_options)
if(MSVC)
    target_compile_options(devildj_compile_options INTERFACE /W4 /permissive- /utf-8 /MP)
    if(DEVILDJ_WARNINGS_AS_ERRORS)
        target_compile_options(devildj_compile_options INTERFACE /WX)
    endif()
else()
    target_compile_options(devildj_compile_options INTERFACE -Wall -Wextra -Wpedantic)
    if(DEVILDJ_WARNINGS_AS_ERRORS)
        target_compile_options(devildj_compile_options INTERFACE -Werror)
    endif()
endif()

include(cmake/Dependencies.cmake)

add_subdirectory(src/util)
add_subdirectory(src/dsp)
add_subdirectory(src/analysis)
add_subdirectory(src/library)
add_subdirectory(src/matcher)
add_subdirectory(src/engine)
add_subdirectory(src/beatmaker)
add_subdirectory(src/codebeat)
add_subdirectory(src/ui)
add_subdirectory(src/app)
add_subdirectory(tools/matcher_eval)

enable_testing()
add_subdirectory(tests)
