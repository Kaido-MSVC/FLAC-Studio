include(FetchContent)
set(STUDIO_METADATA_ARCHIVES "" CACHE PATH "Optional directory with the pinned TagLib and utfcpp source archives")

function(studio_add_taglib)
    set(taglib_url "https://codeload.github.com/taglib/taglib/tar.gz/deadc2990767dfbda0701e0ab35fdeea653db08f")
    set(utfcpp_url "https://codeload.github.com/nemtrif/utfcpp/tar.gz/2d8e20b22dcb3e9b3c4f52103182ebda949c6089")
    if(STUDIO_METADATA_ARCHIVES)
        set(taglib_url "${STUDIO_METADATA_ARCHIVES}/taglib-2.3.2.tar.gz")
        set(utfcpp_url "${STUDIO_METADATA_ARCHIVES}/utfcpp-4.2.0.tar.gz")
    endif()
    FetchContent_Declare(studio_utfcpp URL "${utfcpp_url}"
        URL_HASH SHA256=406eaa9369a9050027763a7a0e0683d8e5fa28105738ae4622f2e7387c2a2684
        SOURCE_SUBDIR _download_only)
    FetchContent_Declare(studio_taglib URL "${taglib_url}"
        URL_HASH SHA256=98956c96c1c52df4747f619a4c4a3760d162e53dd0335dd09e6d59bf82a5dfba
        SOURCE_SUBDIR _download_only)
    FetchContent_MakeAvailable(studio_utfcpp studio_taglib)
    set(CMAKE_DISABLE_FIND_PACKAGE_utf8cpp TRUE)
    set(utf8cpp_INCLUDE_DIR "${studio_utfcpp_SOURCE_DIR}/source")
    foreach(feature IN ITEMS APE ASF DSF MATROSKA MOD MP4 RIFF SHORTEN TRUEAUDIO VORBIS ZLIB)
        set(WITH_${feature} OFF)
    endforeach()
    set(BUILD_SHARED_LIBS OFF)
    set(BUILD_BINDINGS OFF)
    set(BUILD_TESTING OFF)
    set(BUILD_EXAMPLES OFF)
    add_subdirectory("${studio_taglib_SOURCE_DIR}" "${studio_taglib_BINARY_DIR}" EXCLUDE_FROM_ALL)
    foreach(path IN ITEMS taglib taglib/toolkit taglib/mpeg/id3v2 taglib/mpeg/id3v2/frames)
        target_include_directories(tag SYSTEM INTERFACE "$<BUILD_INTERFACE:${studio_taglib_SOURCE_DIR}/${path}>")
    endforeach()
    target_include_directories(tag SYSTEM INTERFACE
        "$<BUILD_INTERFACE:${studio_taglib_BINARY_DIR}>" "$<BUILD_INTERFACE:${studio_taglib_BINARY_DIR}/taglib>")
    if(STUDIO_ASAN)
        target_compile_options(tag PRIVATE /fsanitize=address /Z7)
    endif()
endfunction()

studio_add_taglib()
