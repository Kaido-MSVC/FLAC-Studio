function(studio_information target)
    execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PROJECT_SOURCE_DIR}" rev-parse --show-toplevel
        OUTPUT_VARIABLE git_root OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    file(REAL_PATH "${PROJECT_SOURCE_DIR}" project_root)
    if(git_root STREQUAL project_root)
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PROJECT_SOURCE_DIR}" rev-parse HEAD
            OUTPUT_VARIABLE studio_source_revision OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PROJECT_SOURCE_DIR}" rev-parse --path-format=absolute --git-path HEAD
            OUTPUT_VARIABLE git_head OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PROJECT_SOURCE_DIR}" symbolic-ref -q HEAD
            OUTPUT_VARIABLE git_ref OUTPUT_STRIP_TRAILING_WHITESPACE)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${git_head}")
        if(git_ref)
            execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${PROJECT_SOURCE_DIR}" rev-parse --path-format=absolute --git-path "${git_ref}"
                OUTPUT_VARIABLE git_ref_file OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
            if(EXISTS "${git_ref_file}")
                set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${git_ref_file}")
            endif()
        endif()
    else()
        file(STRINGS "${PROJECT_SOURCE_DIR}/cmake/SourceRevision.txt" studio_source_revision LIMIT_COUNT 1)
        if(NOT studio_source_revision MATCHES "^[0-9a-f]+$")
            set(studio_source_revision "")
        endif()
    endif()
    configure_file("${PROJECT_SOURCE_DIR}/cmake/studio_build.hpp.in" "${CMAKE_BINARY_DIR}/generated/studio_build.hpp" @ONLY)
    target_include_directories(${target} PRIVATE "${CMAKE_BINARY_DIR}/generated")

    set(licenses "${PROJECT_SOURCE_DIR}/licenses")
    file(GLOB_RECURSE vendor_licenses CONFIGURE_DEPENDS "${licenses}/*")
    qt_add_resources(${target} studio_vendor_licenses PREFIX "/licenses" BASE "${licenses}" FILES ${vendor_licenses})

    set(built_licenses "${CMAKE_BINARY_DIR}/licenses")
    configure_file("${PROJECT_SOURCE_DIR}/LICENSE" "${built_licenses}/FLAC-Studio.txt" COPYONLY)
    qt_add_resources(${target} studio_project_licenses PREFIX "/licenses" BASE "${built_licenses}"
        FILES "${built_licenses}/FLAC-Studio.txt" "${built_licenses}/libFLAC.txt")
    set_property(TARGET ${target} APPEND PROPERTY QT_EXCLUDE_SOURCES_FROM_TRANSLATION
        ${vendor_licenses} "${built_licenses}/FLAC-Studio.txt" "${built_licenses}/libFLAC.txt")
endfunction()
