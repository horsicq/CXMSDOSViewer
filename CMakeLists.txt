cmake_minimum_required(VERSION 3.21)
project(CXMSDOSViewer VERSION 0.1.0 DESCRIPTION "MS-DOS (MZ executable) viewer: console, terminal and native GUI" LANGUAGES C)

include(CTest)
include(GNUInstallDirs)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

option(CXMSDOSVIEWER_BUILD_CONSOLE "Build the console viewer" ON)
option(CXMSDOSVIEWER_BUILD_TUI "Build the terminal viewer" ON)
option(CXMSDOSVIEWER_BUILD_GUI "Build the native desktop viewer" ON)
if(NOT CXMSDOSVIEWER_BUILD_CONSOLE AND NOT CXMSDOSVIEWER_BUILD_TUI AND NOT CXMSDOSVIEWER_BUILD_GUI)
    message(FATAL_ERROR "Enable at least one CXMSDOSViewer frontend")
endif()

set(_cxmsdos_dependencies "${CMAKE_CURRENT_SOURCE_DIR}/../_mylibs")
if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/dep")
    set(_cxmsdos_dependencies "${CMAKE_CURRENT_SOURCE_DIR}/dep")
endif()
set(XXFORMATVIEWER_SOURCE_DIR "${_cxmsdos_dependencies}/xxformatviewer" CACHE PATH "xxformatviewer checkout")

# xxformatviewer brings xxfclib (with cdisasm), xxdatastructs, xxdemangle and,
# for the TUI/GUI, xxwidgets from the sibling checkouts.
if(NOT TARGET xxformatviewer::xxformatviewer)
    function(cxmsdosviewer_add_formatviewer)
        set(XXFORMATVIEWER_BUILD_UI OFF)
        if(CXMSDOSVIEWER_BUILD_TUI OR CXMSDOSVIEWER_BUILD_GUI)
            set(XXFORMATVIEWER_BUILD_UI ON)
        endif()
        set(XXFORMATVIEWER_BUILD_TESTS ${BUILD_TESTING})
        foreach(_lib xxfclib xxdatastructs xxdemangle cdisasm xxwidgets)
            string(TOUPPER ${_lib} _upper)
            set(XXFORMATVIEWER_${_upper}_DIR "${_cxmsdos_dependencies}/${_lib}")
        endforeach()
        if(XXFORMATVIEWER_BUILD_UI AND NOT CXMSDOSVIEWER_BUILD_GUI)
            # TUI only: no native backend (its CMake 3.20 cache semantics can remove a normal binding).
            if(DEFINED CACHE{XXWIDGETS_NATIVE_BACKEND})
                set(_saved_backend "$CACHE{XXWIDGETS_NATIVE_BACKEND}")
                set(_had_backend ON)
            endif()
            set(XXWIDGETS_NATIVE_BACKEND none CACHE STRING "Native xxwidgets backend" FORCE)
        elseif(CXMSDOSVIEWER_BUILD_GUI AND XXWIDGETS_NATIVE_BACKEND STREQUAL "none")
            message(FATAL_ERROR "CXMSDOSVIEWER_BUILD_GUI needs a native xxwidgets backend")
        endif()
        add_subdirectory("${XXFORMATVIEWER_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/deps/xxformatviewer")
        if(XXFORMATVIEWER_BUILD_UI AND NOT CXMSDOSVIEWER_BUILD_GUI)
            if(_had_backend)
                set(XXWIDGETS_NATIVE_BACKEND "${_saved_backend}" CACHE STRING "Native xxwidgets backend" FORCE)
            else()
                unset(XXWIDGETS_NATIVE_BACKEND CACHE)
            endif()
        endif()
    endfunction()
    cxmsdosviewer_add_formatviewer()
endif()

function(cxmsdosviewer_configure target)
    target_compile_features(${target} PRIVATE c_std_11)
    target_compile_definitions(${target} PRIVATE CXMSDOSVIEWER_VERSION="${PROJECT_VERSION}")
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_definitions(${target} PRIVATE _FILE_OFFSET_BITS=64)
    endif()
endfunction()

add_library(cxmsdosviewer_app STATIC src/app.c src/app.h)
target_include_directories(cxmsdosviewer_app PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(cxmsdosviewer_app PUBLIC xxformatviewer::xxformatviewer)
cxmsdosviewer_configure(cxmsdosviewer_app)

set(_cxmsdos_frontends)
if(CXMSDOSVIEWER_BUILD_CONSOLE)
    add_executable(CXMSDOSViewer src/cli.c)
    set_target_properties(CXMSDOSViewer PROPERTIES OUTPUT_NAME cxmsdosviewer)
    target_link_libraries(CXMSDOSViewer PRIVATE cxmsdosviewer_app)
    cxmsdosviewer_configure(CXMSDOSViewer)
    list(APPEND _cxmsdos_frontends CXMSDOSViewer)
endif()
if(CXMSDOSVIEWER_BUILD_TUI)
    add_executable(CXMSDOSViewerTUI src/tui.c)
    set_target_properties(CXMSDOSViewerTUI PROPERTIES OUTPUT_NAME cxmsdosviewer-tui)
    target_link_libraries(CXMSDOSViewerTUI PRIVATE cxmsdosviewer_app xxformatviewer::xxformatviewer_ui)
    cxmsdosviewer_configure(CXMSDOSViewerTUI)
    list(APPEND _cxmsdos_frontends CXMSDOSViewerTUI)
endif()
if(CXMSDOSVIEWER_BUILD_GUI)
    add_executable(CXMSDOSViewerGUI WIN32 MACOSX_BUNDLE src/gui.c)
    set_target_properties(CXMSDOSViewerGUI PROPERTIES
        OUTPUT_NAME cxmsdosviewer-gui
        MACOSX_BUNDLE_BUNDLE_NAME CXMSDOSViewer
        MACOSX_BUNDLE_GUI_IDENTIFIER org.horsicq.CXMSDOSViewer
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
    target_link_libraries(CXMSDOSViewerGUI PRIVATE cxmsdosviewer_app xxformatviewer::xxformatviewer_ui)
    if(WIN32 AND NOT MSVC)
        target_link_options(CXMSDOSViewerGUI PRIVATE -municode) # wWinMain
    endif()
    cxmsdosviewer_configure(CXMSDOSViewerGUI)
    list(APPEND _cxmsdos_frontends CXMSDOSViewerGUI)
endif()

install(TARGETS ${_cxmsdos_frontends}
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    BUNDLE DESTINATION .)
install(FILES README.md LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/CXMSDOSViewer")
foreach(_lib xxformatviewer xxfclib xxdatastructs xxdemangle cdisasm xxwidgets)
    if(EXISTS "${_cxmsdos_dependencies}/${_lib}/LICENSE")
        install(FILES "${_cxmsdos_dependencies}/${_lib}/LICENSE"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/CXMSDOSViewer/licenses" RENAME ${_lib}-LICENSE)
    endif()
endforeach()

if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/private_tests/test_core.c")
    # Real MS-DOS MZ files only (no synthetic files); see README "Tests". These
    # are byte-exact copies of corpus files under F:/out_iso/out_tmp2/MSDOS.
    set(CXMSDOSVIEWER_TEST_FILES
        "F:/ownCloud_build/CXMSDOSViewer/testfiles/corpus/dos_reloc.exe"
        "F:/ownCloud_build/CXMSDOSViewer/testfiles/corpus/dos_overlay.exe"
        "F:/ownCloud_build/CXMSDOSViewer/testfiles/corpus/dos_pklite.exe"
        "F:/ownCloud_build/CXMSDOSViewer/testfiles/corpus/dos_lzexe.exe"
        "F:/ownCloud_build/CXMSDOSViewer/testfiles/corpus/dos_tlink.exe"
        CACHE STRING "MS-DOS files the tests open (relocations, overlay, PKLITE, LZEXE, TLINK)")
    set(CXMSDOSVIEWER_PYTHON "C:/Python313/python.exe" CACHE FILEPATH "Python for the console and GUI test scripts")
    if(NOT EXISTS "${CXMSDOSVIEWER_PYTHON}")
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            set(CXMSDOSVIEWER_PYTHON "${Python3_EXECUTABLE}" CACHE FILEPATH "" FORCE)
        endif()
    endif()
    set(_cxmsdos_work "${CMAKE_BINARY_DIR}/tests")
    file(MAKE_DIRECTORY "${_cxmsdos_work}")
    add_executable(cxmsdosviewer_core_tests private_tests/test_core.c)
    target_link_libraries(cxmsdosviewer_core_tests PRIVATE cxmsdosviewer_app)
    cxmsdosviewer_configure(cxmsdosviewer_core_tests)
    add_test(NAME cxmsdosviewer.core COMMAND cxmsdosviewer_core_tests "${_cxmsdos_work}/core" ${CXMSDOSVIEWER_TEST_FILES})
    set_tests_properties(cxmsdosviewer.core PROPERTIES TIMEOUT 900)
    if(CXMSDOSVIEWER_BUILD_CONSOLE)
        add_test(NAME cxmsdosviewer.help COMMAND CXMSDOSViewer --help)
        set_tests_properties(cxmsdosviewer.help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: cxmsdosviewer")
        add_test(NAME cxmsdosviewer.version COMMAND CXMSDOSViewer --version)
        set_tests_properties(cxmsdosviewer.version PROPERTIES PASS_REGULAR_EXPRESSION "CXMSDOSViewer ${PROJECT_VERSION}")
        add_test(NAME cxmsdosviewer.usage COMMAND CXMSDOSViewer --no-such-option)
        set_tests_properties(cxmsdosviewer.usage PROPERTIES WILL_FAIL ON)
        if(EXISTS "${CXMSDOSVIEWER_PYTHON}")
            add_test(NAME cxmsdosviewer.cli COMMAND "${CXMSDOSVIEWER_PYTHON}" -I -B "${CMAKE_CURRENT_SOURCE_DIR}/private_tests/cli.py"
                "$<TARGET_FILE:CXMSDOSViewer>" "${_cxmsdos_work}/cli" ${CXMSDOSVIEWER_TEST_FILES})
            set_tests_properties(cxmsdosviewer.cli PROPERTIES TIMEOUT 900)
        endif()
    endif()
    if(CXMSDOSVIEWER_BUILD_TUI)
        add_test(NAME cxmsdosviewer.tui.version COMMAND CXMSDOSViewerTUI --version)
        set_tests_properties(cxmsdosviewer.tui.version PROPERTIES PASS_REGULAR_EXPRESSION "cxmsdosviewer-tui ${PROJECT_VERSION}")
    endif()
    # The terminal viewer needs a real terminal; it shares the window code
    # with the GUI, which the smoke test drives hidden.
    if(CXMSDOSVIEWER_BUILD_GUI AND (APPLE OR WIN32 OR DEFINED ENV{DISPLAY}) AND EXISTS "${CXMSDOSVIEWER_PYTHON}")
        add_test(NAME cxmsdosviewer.gui COMMAND "${CXMSDOSVIEWER_PYTHON}" -I -B "${CMAKE_CURRENT_SOURCE_DIR}/private_tests/gui.py"
            "$<TARGET_FILE:CXMSDOSViewerGUI>" "${_cxmsdos_work}/gui" ${CXMSDOSVIEWER_TEST_FILES})
        set_tests_properties(cxmsdosviewer.gui PROPERTIES TIMEOUT 1200)
    endif()
endif()