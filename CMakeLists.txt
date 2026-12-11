cmake_minimum_required(VERSION 3.20)

project(wio_lang
    VERSION 0.20.32
    LANGUAGES C CXX
)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/WioProductVersion.cmake")
wio_read_product_version("${CMAKE_CURRENT_SOURCE_DIR}/release-manifest.json"
    "${PROJECT_VERSION}" WIO_PRODUCT_VERSION)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/release-manifest.json")

include(CTest)
include(GNUInstallDirs)

set(WIO_TOP_LEVEL_BUILD OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(WIO_TOP_LEVEL_BUILD ON)
    include(cmake/WioSolutionLayout.cmake)
    wio_enable_solution_folders()
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(WIO_BACKEND_CXX_COMPILER "g++" CACHE STRING "C++ compiler used for generated Wio output.")
set(WIO_BACKEND_AR "ar" CACHE STRING "Archiver used for generated Wio static libraries.")
option(WIO_FRONTEND_ONLY "Build reusable syntax/semantic frontend without runtime, WIR, backends or app." OFF)
option(WIO_PIPELINE_ONLY "Build source-to-IR/backend libraries without native driver, VM, runtime or app." OFF)

if (MSVC)
    # A frontend embedded with add_subdirectory must inherit its host's CRT.
    # Forcing /MT only in this subtree breaks a default /MD consumer at link.
    if(WIO_TOP_LEVEL_BUILD OR NOT (WIO_FRONTEND_ONLY OR WIO_PIPELINE_ONLY))
        option(WIO_MSVC_STATIC_RUNTIME "Link the MSVC runtime statically for Wio binaries." ON)
        if (WIO_MSVC_STATIC_RUNTIME)
            set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        else()
            set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
        endif()
    endif()

    add_compile_options(/Zc:__cplusplus)
endif()

option(WIO_BUILD_APP "Build application" ON)
option(WIO_BUILD_FUZZERS "Build Clang libFuzzer/ASan/UBSan frontend targets" OFF)
set(WIO_DIST_DIR "${CMAKE_BINARY_DIR}/dist" CACHE PATH "Default packaged Wio distribution directory.")

# If the project is added to someone else's project, let's set the app to OFF by default.
if(NOT CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(WIO_BUILD_APP OFF CACHE BOOL "" FORCE)
endif()

# --- LIBRARIES (Internal) ---

add_subdirectory(libs/dtlog)
add_subdirectory(libs/coco)
add_subdirectory(libs/frenum)

if(WIO_FRONTEND_ONLY)
    add_subdirectory(compiler)
    return()
endif()
if(WIO_PIPELINE_ONLY)
    add_subdirectory(bytecode)
    add_subdirectory(compiler)
    return()
endif()

add_subdirectory(libs/argonaut)

# --- Main Project ---
add_subdirectory(sdk)
add_subdirectory(runtime)
add_subdirectory(bytecode)
add_subdirectory(compiler)
add_subdirectory(vm)
if (WIO_BUILD_APP)
    add_subdirectory(app)
endif()

install(FILES
    "${CMAKE_SOURCE_DIR}/cmake/WioProject.cmake"
    DESTINATION cmake
)

install(FILES
    "${CMAKE_SOURCE_DIR}/release-manifest.json"
    DESTINATION .
)

install(FILES
    "${CMAKE_SOURCE_DIR}/scripts/Build-Wio.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/Test-Wio.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/Run-WioFile.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/Run-WioHostInterop.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/Run-HybridArenaDemo.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/Invoke-WioProject.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/Invoke-WithSanitizedPath.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/New-WioProject.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/Import-CHeaderToWioBinding.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/New-WioBindingModule.ps1"
    "${CMAKE_SOURCE_DIR}/scripts/Pack-Wio.ps1"
    DESTINATION scripts
)

install(DIRECTORY "${CMAKE_SOURCE_DIR}/scripts/wio/"
    DESTINATION scripts/wio
    FILES_MATCHING PATTERN "*.wio" PATTERN "README.md"
)

install(DIRECTORY "${CMAKE_SOURCE_DIR}/std/"
    DESTINATION std
    FILES_MATCHING PATTERN "*.wio"
)

install(DIRECTORY "${CMAKE_SOURCE_DIR}/docs/"
    DESTINATION docs
    FILES_MATCHING PATTERN "*.md" PATTERN "*.json"
)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/docs/reference/projects/source-packages/"
    DESTINATION docs/reference/projects/source-packages
    COMPONENT WioPackageExamples
    FILES_MATCHING PATTERN "*.wio" PATTERN "wio.makewio"
)

if (WIO_BUILD_APP)
    set(WIO_DIST_DEPENDENCIES wio_app wio_runtime_backend wio_vm_runner)
    if(TARGET wio_bench)
        list(APPEND WIO_DIST_DEPENDENCIES wio_bench)
    endif()
    if(TARGET wio_version)
        list(APPEND WIO_DIST_DEPENDENCIES wio_version)
    endif()
    if (TARGET wio_selfhost_cli)
        list(APPEND WIO_DIST_DEPENDENCIES wio_selfhost_cli)
    endif()
    add_custom_target(wio_dist
        COMMAND ${CMAKE_COMMAND} --install "${CMAKE_BINARY_DIR}" --config $<IF:$<BOOL:$<CONFIG>>,$<CONFIG>,Debug> --prefix "${WIO_DIST_DIR}"
        DEPENDS ${WIO_DIST_DEPENDENCIES}
        USES_TERMINAL
        VERBATIM
    )
endif()

if(WIO_TOP_LEVEL_BUILD)
    wio_add_solution_catalogs()
    wio_apply_solution_layout()
endif()
