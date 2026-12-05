cmake_minimum_required(VERSION 3.28)
project(FLACStudio VERSION 1.1.0 LANGUAGES C CXX RC)

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "FLAC Studio requires an x64 MSVC environment.")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_VS_GLOBALS "VcpkgEnabled=false")
option(STUDIO_ANALYZE "Run MSVC code analysis on FLAC Studio sources" OFF)
option(STUDIO_ASAN "Build with MSVC AddressSanitizer" OFF)
option(STUDIO_METADATA_ORACLES "Test cross-format metadata with Mutagen and SoundFile" OFF)
option(STUDIO_TAK "Enable TAK 2.3.3 decoding" OFF)
set(STUDIO_TAK_SDK "" CACHE PATH "External TAK 2.3.3 SDK archive root")

find_package(Qt6 6.12.1 EXACT REQUIRED COMPONENTS Core Widgets Multimedia LinguistTools)
find_package(Git REQUIRED)
include(CTest)
if(BUILD_TESTING)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
endif()
include(cmake/Flac.cmake)
include(cmake/TagLib.cmake)
include(cmake/WindowsResources.cmake)
include(cmake/StudioInformation.cmake)

function(studio_target target)
    target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4;/utf-8;/permissive-;/Zc:__cplusplus>)
    target_compile_definitions(${target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN
        STUDIO_VERSION="${PROJECT_VERSION}")
    if(STUDIO_ANALYZE)
        target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/analyze>)
    endif()
    if(STUDIO_ASAN)
        target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/fsanitize=address;/Z7>)
        target_link_options(${target} PRIVATE /INCREMENTAL:NO /DEBUG)
    endif()
endfunction()

if(BUILD_TESTING)
    add_executable(studio_dependency_test tests/dependencies.cpp)
    target_link_libraries(studio_dependency_test PRIVATE FLAC::FLAC Qt6::Core)
    studio_target(studio_dependency_test)
    add_test(NAME dependencies COMMAND studio_dependency_test)
    set_tests_properties(dependencies PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

add_library(studio_core STATIC src/core/audio.cpp src/core/wav.cpp src/core/aiff.cpp src/core/flac.cpp src/core/options.cpp src/core/metadata.cpp src/core/batch.cpp src/core/report.cpp src/core/benchmark.cpp src/core/windows_file.cpp src/core/language.cpp src/core/text.cpp)
target_sources(studio_core PRIVATE src/core/container_tags.cpp src/core/id3.cpp src/core/flac_edit.cpp src/core/playback.cpp)
target_include_directories(studio_core PUBLIC src/core)
target_link_libraries(studio_core PUBLIC Qt6::Core Qt6::Gui PRIVATE FLAC::FLAC tag ntdll)
studio_target(studio_core)
if(STUDIO_TAK)
    if(NOT IS_ABSOLUTE "${STUDIO_TAK_SDK}" OR
       NOT EXISTS "${STUDIO_TAK_SDK}/Sdk/Header/tak_deco_lib.h")
        message(FATAL_ERROR "STUDIO_TAK requires STUDIO_TAK_SDK to point to the external TAK 2.3.3 archive.")
    endif()
    target_sources(studio_core PRIVATE src/core/tak.cpp)
    target_include_directories(studio_core SYSTEM PRIVATE "${STUDIO_TAK_SDK}/Sdk/Header")
    target_compile_definitions(studio_core PRIVATE STUDIO_TAK)
    if(BUILD_TESTING)
        add_executable(studio_tak_probe tests/tak_probe.cpp)
        target_include_directories(studio_tak_probe SYSTEM PRIVATE "${STUDIO_TAK_SDK}/Sdk/Header")
        target_link_libraries(studio_tak_probe PRIVATE studio_core FLAC::FLAC)
        studio_target(studio_tak_probe)
        add_test(NAME tak_core COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/tak.py"
            $<TARGET_FILE:studio_tak_probe> "${STUDIO_TAK_SDK}" "${CMAKE_BINARY_DIR}/tak-evidence")
        set_tests_properties(tak_core PROPERTIES TIMEOUT 120
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endif()
if(BUILD_TESTING)
    add_executable(studio_core_test tests/core.cpp)
    target_link_libraries(studio_core_test PRIVATE studio_core FLAC::FLAC)
    studio_target(studio_core_test)
    add_test(NAME core_audio COMMAND studio_core_test)
    set_tests_properties(core_audio PROPERTIES TIMEOUT 60
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
endif()

add_executable(flac-studio-cli src/cli/main.cpp)
target_link_libraries(flac-studio-cli PRIVATE studio_core)
studio_target(flac-studio-cli)
studio_windows_resources(flac-studio-cli "FLAC Studio Command-Line Tool")
set(studio_window_sources
    src/gui/studio_window.cpp src/gui/pages.cpp src/gui/benchmark_page.cpp
    src/gui/information.cpp src/gui/flac_editor.cpp src/gui/playback_page.cpp src/gui/playback_output.cpp)
qt_add_executable(FLACStudio WIN32 src/gui/main.cpp ${studio_window_sources})
target_link_libraries(FLACStudio PRIVATE studio_core Qt6::Widgets Qt6::Multimedia)
studio_target(FLACStudio)
studio_windows_resources(FLACStudio "FLAC Studio")
studio_information(FLACStudio)
set_target_properties(FLACStudio PROPERTIES AUTORCC ON AUTOMOC ON)
target_sources(FLACStudio PRIVATE assets/studio.qrc)

# 本機建置與發布套件使用相同的靜態匯入搜尋規則，不從工作目錄或 PATH 找 DLL。
file(GENERATE OUTPUT "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/qt.conf" CONTENT "[Paths]\nPrefix = .\nPlugins = .\n")
add_custom_target(studio_qt_runtime
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/imageformats"
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/platforms" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/styles"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        $<TARGET_FILE:Qt6::Core> $<TARGET_FILE:Qt6::Gui> $<TARGET_FILE:Qt6::Widgets>
        $<TARGET_FILE:Qt6::Multimedia> $<TARGET_FILE:Qt6::Network>
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different $<TARGET_FILE:Qt6::QJpegPlugin>
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/imageformats"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different $<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/platforms"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different $<TARGET_FILE:Qt6::QModernWindowsStylePlugin>
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/styles"
    VERBATIM)
foreach(app IN ITEMS FLACStudio flac-studio-cli)
    add_dependencies(${app} studio_qt_runtime)
    if(NOT STUDIO_ASAN)
        target_link_options(${app} PRIVATE $<$<CONFIG:Release>:/DEPENDENTLOADFLAG:0xA00>)
    endif()
endforeach()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME cli_workflows COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tests/cli.py" $<TARGET_FILE:flac-studio-cli> ${PROJECT_VERSION})
    set_tests_properties(cli_workflows PROPERTIES TIMEOUT 90
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    add_test(NAME long_wave_workflows COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tests/long_wave.py" $<TARGET_FILE:flac-studio-cli>)
    set_tests_properties(long_wave_workflows PROPERTIES TIMEOUT 90
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    add_test(NAME aiff_workflows COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tests/aiff.py" $<TARGET_FILE:flac-studio-cli>)
    set_tests_properties(aiff_workflows PROPERTIES TIMEOUT 90
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    if(STUDIO_METADATA_ORACLES)
        add_test(NAME metadata_workflows COMMAND "${Python3_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/tests/metadata.py" $<TARGET_FILE:flac-studio-cli>)
        set_tests_properties(metadata_workflows PROPERTIES TIMEOUT 120
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
        add_test(NAME flac_editor_workflows COMMAND "${Python3_EXECUTABLE}"
            "${PROJECT_SOURCE_DIR}/tests/metadata.py" $<TARGET_FILE:flac-studio-cli> --editor)
        set_tests_properties(flac_editor_workflows PROPERTIES TIMEOUT 90
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endif()

set(QT_I18N_SOURCE_LANGUAGE en_US)
set(QT_NO_MISSING_CATALOG_LANGUAGE_WARNING ON)
set(studio_translation_targets FLACStudio flac-studio-cli)
if(BUILD_TESTING)
    add_executable(studio_gui_test tests/gui.cpp ${studio_window_sources} assets/studio.qrc)
    add_dependencies(studio_gui_test studio_qt_runtime)
    target_include_directories(studio_gui_test PRIVATE src/gui)
    target_link_libraries(studio_gui_test PRIVATE studio_core Qt6::Widgets Qt6::Multimedia)
    studio_target(studio_gui_test)
    studio_information(studio_gui_test)
    set_target_properties(studio_gui_test PROPERTIES AUTORCC ON AUTOMOC ON)
    if(STUDIO_TAK)
        add_test(NAME tak_frontends COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/tak_frontends.py"
            $<TARGET_FILE:flac-studio-cli> $<TARGET_FILE:studio_gui_test> "${STUDIO_TAK_SDK}"
            "${CMAKE_BINARY_DIR}/tak-evidence")
        set_tests_properties(tak_frontends PROPERTIES TIMEOUT 120 RUN_SERIAL TRUE
            ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1")
    endif()
    foreach(scale IN ITEMS 1 1.25 1.5 2)
        add_test(NAME gui_scale_${scale} COMMAND studio_gui_test)
        set_tests_properties(gui_scale_${scale} PROPERTIES TIMEOUT 60 RUN_SERIAL TRUE
            ENVIRONMENT "QT_SCALE_FACTOR=${scale};QT_PLUGIN_PATH=;QT_QPA_PLATFORM_PLUGIN_PATH="
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endforeach()
    list(APPEND studio_translation_targets studio_core_test studio_gui_test)
endif()
qt_add_translations(TARGETS ${studio_translation_targets}
    SOURCE_TARGETS FLACStudio flac-studio-cli studio_core
    TS_FILES translations/studio_zh_TW.ts translations/studio_ja_JP.ts translations/studio_en_US.ts
    NO_GENERATE_PLURALS_TS_FILE
    LUPDATE_OPTIONS -no-obsolete -locations none
    LRELEASE_OPTIONS -fail-on-unfinished
    MERGE_QT_TRANSLATIONS
    QT_TRANSLATION_CATALOGS qtbase)
