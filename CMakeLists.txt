cmake_minimum_required(VERSION 3.24)
project(MolVantage VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_MACOSX_RPATH ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(MOLVANTAGE_ENABLE_JULIA "Build the embedded Julia runtime" ON)
option(MOLVANTAGE_BUILD_TESTS "Build native tests" ON)
option(MOLVANTAGE_USE_CHEMFILES "Use Chemfiles for molecular file import" ON)
option(MOLVANTAGE_USE_SYSTEM_CHEMFILES "Use an installed Chemfiles instead of the patched bundled version" OFF)
option(MOLVANTAGE_PACKAGE_DESKTOP "Configure a Windows MSI or Linux portable archive" OFF)

if(MOLVANTAGE_PACKAGE_DESKTOP AND (CMAKE_CROSSCOMPILING OR (NOT WIN32 AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")))
    message(FATAL_ERROR "Build the Windows or Linux desktop package on its target OS.")
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets)

if(APPLE AND EXISTS "/opt/homebrew/opt/zlib/lib/libz.dylib")
    set(ZLIB_ROOT "/opt/homebrew/opt/zlib" CACHE PATH "Homebrew zlib root" FORCE)
    set(ZLIB_LIBRARY "/opt/homebrew/opt/zlib/lib/libz.dylib" CACHE FILEPATH "zlib library" FORCE)
    set(ZLIB_INCLUDE_DIR "/opt/homebrew/opt/zlib/include" CACHE PATH "zlib include directory" FORCE)
endif()

if(MOLVANTAGE_USE_CHEMFILES)
    if(MOLVANTAGE_USE_SYSTEM_CHEMFILES)
        find_package(chemfiles 0.10 CONFIG REQUIRED)
    else()
        include(FetchContent)
        find_package(Git REQUIRED)
        set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build dependencies statically" FORCE)
        set(CHFL_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(CHFL_BUILD_DOCUMENTATION OFF CACHE BOOL "" FORCE)
        set(CHFL_USE_WARNINGS OFF CACHE BOOL "" FORCE)
        # Standalone Windows and Linux packages use the compressors bundled with Chemfiles.
        set(molvantage_system_compression ON)
        if(WIN32 OR MOLVANTAGE_PACKAGE_DESKTOP)
            set(molvantage_system_compression OFF)
        endif()
        set(CHFL_SYSTEM_ZLIB ${molvantage_system_compression} CACHE BOOL "" FORCE)
        set(CHFL_SYSTEM_LZMA ${molvantage_system_compression} CACHE BOOL "" FORCE)
        set(CHFL_SYSTEM_BZIP2 ${molvantage_system_compression} CACHE BOOL "" FORCE)
        # Chemfiles 0.10 supports older CMake releases; this keeps CMake 4 compatible.
        set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
        FetchContent_Declare(chemfiles
            GIT_REPOSITORY https://github.com/chemfiles/chemfiles.git
            GIT_TAG 843e5949db829dcf76bac1ca3521cc8e10f9ea4e
            PATCH_COMMAND
                "${CMAKE_COMMAND}"
                "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}"
                "-DSOURCE_DIR=<SOURCE_DIR>"
                "-DPATCH_FILE=${CMAKE_CURRENT_SOURCE_DIR}/cmake/chemfiles-rotated-cell.patch"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ApplyDependencyPatch.cmake"
        )
        FetchContent_MakeAvailable(chemfiles)
        # Chemfiles enables glibc large-file extensions unconditionally. macOS
        # does not provide off64_t, so remove those two private definitions while
        # retaining _FILE_OFFSET_BITS=64 and the system zlib implementation.
        if(APPLE AND TARGET chemfiles_objects)
            get_target_property(_molvantage_chemfiles_definitions chemfiles_objects COMPILE_DEFINITIONS)
            if(_molvantage_chemfiles_definitions)
                list(FILTER _molvantage_chemfiles_definitions EXCLUDE REGEX "_LARGEFILE64_SOURCE|_LFS64_LARGEFILE")
                set_property(TARGET chemfiles_objects PROPERTY COMPILE_DEFINITIONS "${_molvantage_chemfiles_definitions}")
                target_compile_definitions(chemfiles_objects PRIVATE
                    gzopen64=gzopen
                    gzseek64=gzseek
                    z_off64_t=z_off_t
                )
            endif()
        endif()
    endif()
endif()

set(MOLVANTAGE_CORE_SOURCES
    native/core/Analysis.cpp
    native/core/MmcifMetadata.cpp
    native/core/Molecule.cpp
    native/core/MolecularScene.cpp
    native/core/Trajectory.cpp
    native/bridge/MolVantageAPI.cpp
)

add_library(molvantage_core SHARED ${MOLVANTAGE_CORE_SOURCES})
target_include_directories(molvantage_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/native)
target_compile_definitions(molvantage_core PRIVATE MOLVANTAGE_CORE_BUILD)
if(TARGET chemfiles)
    target_link_libraries(molvantage_core PRIVATE chemfiles)
    target_compile_definitions(molvantage_core PRIVATE MOLVANTAGE_HAS_CHEMFILES=1)
endif()
set_target_properties(molvantage_core PROPERTIES OUTPUT_NAME molvantage_core)
if(WIN32)
    set_target_properties(molvantage_core PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    target_compile_definitions(molvantage_core PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

set(MOLVANTAGE_APP_SOURCES
    native/app/ApplicationPaths.cpp
    native/app/main.cpp
    native/commands/CommandDispatcher.cpp
    native/gui/ContactMapWidget.cpp
    native/gui/FigureExport.cpp
    native/gui/JuliaConsole.cpp
    native/gui/MainWindow.cpp
    native/gui/MolecularViewport.cpp
    native/gui/PerformanceBenchmark.cpp
    native/gui/ScriptEditor.cpp
    native/gui/TrajectoryAnalysisPanel.cpp
    native/gui/TrajectoryPanel.cpp
    native/gui/WorkspaceFile.cpp
    native/renderer/CartoonGeometry.cpp
    native/scripting/JuliaRuntime.cpp
)

if(WIN32)
    qt_add_executable(molvantage WIN32 ${MOLVANTAGE_APP_SOURCES})
    target_compile_definitions(molvantage PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_compile_options(molvantage PRIVATE "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")
elseif(APPLE)
    add_executable(molvantage MACOSX_BUNDLE ${MOLVANTAGE_APP_SOURCES})
else()
    qt_add_executable(molvantage ${MOLVANTAGE_APP_SOURCES})
endif()
target_include_directories(molvantage PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/native)
target_link_libraries(molvantage PRIVATE
    molvantage_core
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets
)
target_compile_definitions(molvantage PRIVATE
    MOLVANTAGE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    MOLVANTAGE_CORE_LIBRARY_PATH="$<TARGET_FILE:molvantage_core>"
    MOLVANTAGE_CORE_LIBRARY_NAME="$<TARGET_FILE_NAME:molvantage_core>"
)

if(MOLVANTAGE_ENABLE_JULIA)
    find_program(JULIA_EXECUTABLE julia)
    if(JULIA_EXECUTABLE)
        execute_process(
            COMMAND "${JULIA_EXECUTABLE}" --startup-file=no -e "print(normpath(joinpath(Sys.BINDIR, \"..\")))"
            OUTPUT_VARIABLE JULIA_ROOT
            OUTPUT_STRIP_TRAILING_WHITESPACE
            RESULT_VARIABLE JULIA_DISCOVERY_RESULT
        )
        if(JULIA_DISCOVERY_RESULT STREQUAL "0")
            file(TO_CMAKE_PATH "${JULIA_ROOT}" JULIA_ROOT)
        endif()
    endif()
    set(molvantage_julia_library "${JULIA_ROOT}/lib/libjulia${CMAKE_SHARED_LIBRARY_SUFFIX}")
    if(WIN32)
        # The official Windows runtime ships separate import libraries and DLLs.
        set(molvantage_julia_library "${JULIA_ROOT}/lib/libjulia.dll.a")
        set(molvantage_julia_runtime "${JULIA_ROOT}/bin/libjulia.dll")
    else()
        set(molvantage_julia_runtime "${molvantage_julia_library}")
    endif()
    if(JULIA_DISCOVERY_RESULT STREQUAL "0" AND EXISTS "${JULIA_ROOT}/include/julia/julia.h"
       AND EXISTS "${molvantage_julia_library}" AND EXISTS "${molvantage_julia_runtime}")
        target_include_directories(molvantage PRIVATE "${JULIA_ROOT}/include/julia")
        target_link_libraries(molvantage PRIVATE "${molvantage_julia_library}")
        if(WIN32 AND EXISTS "${JULIA_ROOT}/lib/libopenlibm.dll.a")
            target_link_libraries(molvantage PRIVATE "${JULIA_ROOT}/lib/libopenlibm.dll.a")
        endif()
        target_compile_definitions(molvantage PRIVATE
            MOLVANTAGE_HAS_JULIA=1
            MOLVANTAGE_JULIA_BINDIR="${JULIA_ROOT}/bin"
        )
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            target_compile_options(molvantage PRIVATE -Wno-nullability-completeness)
        endif()
        set_property(TARGET molvantage APPEND PROPERTY BUILD_RPATH
            "${JULIA_ROOT}/lib" "${JULIA_ROOT}/lib/julia")
        message(STATUS "Embedded Julia enabled from ${JULIA_ROOT}")
        set(MOLVANTAGE_EMBEDDED_JULIA TRUE)
    else()
        message(WARNING "Julia development runtime not found; building a disabled console")
    endif()
endif()

function(molvantage_install_project destination)
    install(FILES Project.toml LICENSE DESTINATION "${destination}" COMPONENT MolVantageDesktop)
    install(DIRECTORY src examples DESTINATION "${destination}" COMPONENT MolVantageDesktop)
    install(FILES resources/1CRN.pdb resources/README.md DESTINATION "${destination}/resources" COMPONENT MolVantageDesktop)
    install(FILES docs/third_party_notices.md DESTINATION "${destination}/licenses"
        RENAME README.md COMPONENT MolVantageDesktop)
    install(FILES test/scientific_reference.jl DESTINATION "${destination}/test" COMPONENT MolVantageDesktop)
    install(FILES test/data/crambin_reference.toml test/data/crambin_reference.trr test/data/crambin_missing_positions.trr
        test/data/water.xyz test/data/water_trajectory.xyz test/data/water_analysis.xyz
        DESTINATION "${destination}/test/data" COMPONENT MolVantageDesktop)
    if(DEFINED chemfiles_SOURCE_DIR AND EXISTS "${chemfiles_SOURCE_DIR}/LICENSE")
        install(FILES "${chemfiles_SOURCE_DIR}/LICENSE" DESTINATION "${destination}/licenses"
            RENAME Chemfiles.txt COMPONENT MolVantageDesktop)
    endif()
    if(DEFINED chemfiles_BINARY_DIR)
        foreach(notice IN ITEMS bzip2/LICENSE fmt/LICENSE.rst gemmi/include/gemmi/third_party/tao/LICENSE
                lzma/COPYING mmtf-cpp/LICENSE molfiles/LICENSE pugixml/LICENSE.md tng/COPYING toml11/LICENSE zlib/README)
            set(notice_path "${chemfiles_BINARY_DIR}/external/${notice}")
            if(EXISTS "${notice_path}")
                get_filename_component(notice_dir "${notice}" DIRECTORY)
                install(FILES "${notice_path}" DESTINATION "${destination}/licenses/${notice_dir}" COMPONENT MolVantageDesktop)
            endif()
        endforeach()
    endif()
endfunction()

if(APPLE)
    set_target_properties(molvantage PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "MolVantage"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.molvantage.desktop"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        INSTALL_RPATH "@executable_path/../Frameworks"
    )
    if(MOLVANTAGE_EMBEDDED_JULIA)
        set(molvantage_contents "molvantage.app/Contents")
        install(TARGETS molvantage BUNDLE DESTINATION . COMPONENT MolVantageDesktop)
        install(TARGETS molvantage_core LIBRARY DESTINATION "${molvantage_contents}/Frameworks" COMPONENT MolVantageDesktop)
        install(DIRECTORY "${JULIA_ROOT}/" DESTINATION "${molvantage_contents}/Resources/Julia"
            USE_SOURCE_PERMISSIONS COMPONENT MolVantageDesktop
            PATTERN "*.dSYM" EXCLUDE PATTERN "libccalllazy*.dylib" EXCLUDE)
        molvantage_install_project("${molvantage_contents}/Resources/molvantage")
    endif()
endif()

if(MOLVANTAGE_PACKAGE_DESKTOP)
    include(cmake/PackageDesktop.cmake)
endif()

include(CTest)
if(BUILD_TESTING AND MOLVANTAGE_BUILD_TESTS)
    # These test executables use assert to check operations, including in a release build.
    if(MSVC)
        set(molvantage_test_asserts /UNDEBUG)
    else()
        set(molvantage_test_asserts -UNDEBUG)
    endif()
    add_executable(molvantage_core_tests test/native_core_tests.cpp)
    target_compile_options(molvantage_core_tests PRIVATE ${molvantage_test_asserts})
    target_link_libraries(molvantage_core_tests PRIVATE molvantage_core)
    add_test(NAME native_core COMMAND molvantage_core_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/test/data/mini.pdb"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/1CRN.pdb"
        "${CMAKE_CURRENT_SOURCE_DIR}/test/data/water.xyz"
        "${CMAKE_CURRENT_SOURCE_DIR}/test/data/mini.cif"
        "${CMAKE_CURRENT_SOURCE_DIR}/test/data/secondary.mmcif"
        "${CMAKE_CURRENT_SOURCE_DIR}/test/data/alternate.pdb")
    if(TARGET chemfiles)
        add_executable(molvantage_trajectory_tests test/trajectory_tests.cpp)
        target_compile_options(molvantage_trajectory_tests PRIVATE ${molvantage_test_asserts})
        target_link_libraries(molvantage_trajectory_tests PRIVATE molvantage_core chemfiles)
        if(NOT MOLVANTAGE_USE_SYSTEM_CHEMFILES)
            target_compile_definitions(molvantage_trajectory_tests PRIVATE MOLVANTAGE_TEST_ROTATED_CELL_IMPORT=1)
        endif()
        add_test(NAME native_trajectory COMMAND molvantage_trajectory_tests)
        if(MOLVANTAGE_EMBEDDED_JULIA)
            add_test(NAME scientific_reference COMMAND molvantage --scientific-test)
            set_tests_properties(scientific_reference PROPERTIES
                ENVIRONMENT "JULIA_DEPOT_PATH=${CMAKE_BINARY_DIR}/julia-depot"
                TIMEOUT 90)
            if(WIN32)
                set_tests_properties(scientific_reference PROPERTIES
                    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${JULIA_ROOT}/bin")
            endif()
        endif()
    endif()
endif()

