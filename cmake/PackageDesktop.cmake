if(WIN32 AND NOT MSVC)
    message(FATAL_ERROR "The Windows installer requires an MSVC-compatible compiler and Qt kit.")
endif()
if(NOT MOLVANTAGE_EMBEDDED_JULIA OR NOT MOLVANTAGE_USE_CHEMFILES OR MOLVANTAGE_USE_SYSTEM_CHEMFILES)
    message(FATAL_ERROR "Desktop packages require embedded Julia and the bundled Chemfiles build.")
endif()

include(GNUInstallDirs)
if(NOT CMAKE_INSTALL_BINDIR STREQUAL "bin" OR NOT CMAKE_INSTALL_LIBDIR STREQUAL "lib")
    message(FATAL_ERROR "The portable layout uses bin and lib. Set CMAKE_INSTALL_BINDIR=bin and CMAKE_INSTALL_LIBDIR=lib.")
endif()

install(TARGETS molvantage molvantage_core
    RUNTIME DESTINATION bin COMPONENT MolVantageDesktop
    LIBRARY DESTINATION lib COMPONENT MolVantageDesktop)
molvantage_install_project("share/molvantage")

if(WIN32)
    if(Qt6_VERSION VERSION_LESS 6.7)
        message(FATAL_ERROR "The Windows installer requires Qt 6.7 or newer.")
    endif()
    # Julia's DLL must sit beside molvantage.exe before the Windows loader starts the process.
    install(DIRECTORY "${JULIA_ROOT}/" DESTINATION . USE_SOURCE_PERMISSIONS COMPONENT MolVantageDesktop
        PATTERN "*.pdb" EXCLUDE)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION bin)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT MolVantageDesktop)
    include(InstallRequiredSystemLibraries)
    # The Qt kit's legacy software OpenGL DLL cannot render the OpenGL 4.1 viewport.
    qt_generate_deploy_app_script(TARGET molvantage OUTPUT_SCRIPT deploy_desktop
        NO_COMPILER_RUNTIME NO_TRANSLATIONS DEPLOY_TOOL_OPTIONS --no-opengl-sw)

    set(CPACK_GENERATOR WIX)
    set(CPACK_WIX_UPGRADE_GUID "CEB5A879-433C-44B5-83FC-3A2798669D13")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "MolVantage")
    set(CPACK_PACKAGE_EXECUTABLES "molvantage" "MolVantage")
else()
    install(DIRECTORY "${JULIA_ROOT}/" DESTINATION lib/molvantage/Julia USE_SOURCE_PERMISSIONS COMPONENT MolVantageDesktop)
    set_target_properties(molvantage PROPERTIES INSTALL_RPATH "$ORIGIN/../lib;$ORIGIN/../lib/molvantage/Julia/lib")
    set_target_properties(molvantage_core PROPERTIES INSTALL_RPATH "$ORIGIN")
    # The core and Julia already have install rules and must retain their own layouts.
    qt_generate_deploy_app_script(TARGET molvantage OUTPUT_SCRIPT deploy_desktop NO_TRANSLATIONS
        PRE_EXCLUDE_REGEXES "^libmolvantage_core[.]so$" "^libjulia[.]so$" "^libjulia[.]so[.]")
    set(CPACK_GENERATOR TGZ)
endif()
install(SCRIPT "${deploy_desktop}" COMPONENT MolVantageDesktop)

set(CPACK_PACKAGE_NAME "MolVantage")
set(CPACK_PACKAGE_VENDOR "MolVantage contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Julia-powered molecular visualization")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
configure_file("${PROJECT_SOURCE_DIR}/LICENSE" "${CMAKE_CURRENT_BINARY_DIR}/MolVantage-License.txt" COPYONLY)
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_BINARY_DIR}/MolVantage-License.txt")
set(CPACK_PACKAGE_FILE_NAME "MolVantage-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
# Package only the app's install rules, including the generated Qt deployment step.
set(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};${PROJECT_NAME};MolVantageDesktop;/")
include(CPack)
