# -------------------------------------------------
# MediaMTX sidecar (Share on network)
# -------------------------------------------------
# Downloads the pinned MediaMTX release for the target platform at configure time, verifies its
# SHA-256 against the values pinned below, and extracts it into the build tree. The binary is never
# committed to the repository.
#
# Pinned release: https://github.com/bluenviron/mediamtx/releases/tag/v1.22.1 (published 2026-12-03).
# Hashes taken on 2026-12-05 from the release's checksums.sha256, whose own SHA-256
# (e048479aae6e2609d5e171719151b2737e6f6f900416e5920fe0bdf654dad6a4) matched the release page.
# GitHub attestations can additionally be checked with:
#   gh attestation verify <archive> --repo bluenviron/mediamtx
#
# Windows ARM64 uses the windows_amd64 binary under x64 emulation (no arm64 build is published).
# Linux: linux_amd64 or linux_arm64 (enabled 2026-12-05 with the K24 VLC snap fix).
#
# Offline builds: -DDMH_MEDIAMTX_ARCHIVE=<path to the release archive>. Its hash is still verified.
#
# Results:
#   DMH_MEDIAMTX_ENABLED   ON when a verified binary is available
#   DMH_MEDIAMTX_BINARY    path of the extracted executable
#   DMH_MEDIAMTX_LICENSE   path of the extracted LICENSE file
# Function:
#   dmh_mediamtx_deploy(<target>)  copies the binary and licence next to the executable after each build

set(DMH_MEDIAMTX_VERSION "v1.22.1")
set(DMH_MEDIAMTX_BASE_URL "https://github.com/bluenviron/mediamtx/releases/download/${DMH_MEDIAMTX_VERSION}")
set(DMH_MEDIAMTX_ARCHIVE "" CACHE FILEPATH "Pre-downloaded MediaMTX release archive (optional, for offline builds)")

set(_dmh_mtx_sha_windows_amd64 "6e089bab90e6bc95ac1493665935c27c6f0c317df085785f14ed704c366b80a2")
set(_dmh_mtx_sha_darwin_amd64  "f6b1df4e97b18c1e0ca1a76e4f687c2afcb78b4c49521680565b28262204ad51")
set(_dmh_mtx_sha_darwin_arm64  "eb73011e3fc8ad2e709bf962e7101417cfcf700d465125d55686bbe6a50e85ce")
set(_dmh_mtx_sha_linux_amd64   "654fefeaefacec7af6b439ab918cddef24189111a50a6df23ee29aa0c0c31d13")
set(_dmh_mtx_sha_linux_arm64   "8e87db9faa4f875a1edbae708cfc817ded30ea24a0a249a7f30ae46015d53bf7")

set(DMH_MEDIAMTX_ENABLED OFF)
set(DMH_MEDIAMTX_BINARY "")
set(DMH_MEDIAMTX_LICENSE "")

if (WIN32)
    set(_dmh_mtx_platform "windows_amd64")
    set(_dmh_mtx_ext "zip")
    set(_dmh_mtx_exe "mediamtx.exe")
elseif (APPLE)
    if (DMH_MACOS_ARCH STREQUAL "arm64" OR
        (DMH_MACOS_ARCH STREQUAL "" AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64"))
        set(_dmh_mtx_platform "darwin_arm64")
    else()
        set(_dmh_mtx_platform "darwin_amd64")
    endif()
    set(_dmh_mtx_ext "tar.gz")
    set(_dmh_mtx_exe "mediamtx")
elseif (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    if (CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
        set(_dmh_mtx_platform "linux_arm64")
    else()
        set(_dmh_mtx_platform "linux_amd64")
    endif()
    set(_dmh_mtx_ext "tar.gz")
    set(_dmh_mtx_exe "mediamtx")
else()
    message(STATUS "MediaMTX: not available for ${CMAKE_SYSTEM_NAME}")
    return()
endif()

set(_dmh_mtx_file "mediamtx_${DMH_MEDIAMTX_VERSION}_${_dmh_mtx_platform}.${_dmh_mtx_ext}")
set(_dmh_mtx_sha "${_dmh_mtx_sha_${_dmh_mtx_platform}}")
set(_dmh_mtx_dir "${CMAKE_BINARY_DIR}/_deps/mediamtx/${DMH_MEDIAMTX_VERSION}/${_dmh_mtx_platform}")
set(_dmh_mtx_archive "${_dmh_mtx_dir}/${_dmh_mtx_file}")
set(_dmh_mtx_extract "${_dmh_mtx_dir}/extract")

if (DMH_MEDIAMTX_ARCHIVE)
    set(_dmh_mtx_archive "${DMH_MEDIAMTX_ARCHIVE}")
endif()

# Verify an existing archive (pre-downloaded or from an earlier configure); download if missing or wrong.
set(_dmh_mtx_have_archive OFF)
if (EXISTS "${_dmh_mtx_archive}")
    file(SHA256 "${_dmh_mtx_archive}" _dmh_mtx_actual)
    if (_dmh_mtx_actual STREQUAL _dmh_mtx_sha)
        set(_dmh_mtx_have_archive ON)
    elseif (DMH_MEDIAMTX_ARCHIVE)
        message(FATAL_ERROR "MediaMTX: ${DMH_MEDIAMTX_ARCHIVE} has SHA-256 ${_dmh_mtx_actual}, expected ${_dmh_mtx_sha} for ${_dmh_mtx_file}")
    endif()
endif()

if (NOT _dmh_mtx_have_archive)
    message(STATUS "MediaMTX: downloading ${_dmh_mtx_file}")
    file(DOWNLOAD "${DMH_MEDIAMTX_BASE_URL}/${_dmh_mtx_file}" "${_dmh_mtx_archive}"
        EXPECTED_HASH SHA256=${_dmh_mtx_sha}
        TLS_VERIFY ON
        STATUS _dmh_mtx_status)
    list(GET _dmh_mtx_status 0 _dmh_mtx_status_code)
    if (NOT _dmh_mtx_status_code EQUAL 0)
        file(REMOVE "${_dmh_mtx_archive}")
        message(FATAL_ERROR "MediaMTX: download or SHA-256 check of ${_dmh_mtx_file} failed: ${_dmh_mtx_status}")
    endif()
endif()

# Extract once per verified archive.
set(_dmh_mtx_stamp "${_dmh_mtx_extract}/.dmh_extracted_${_dmh_mtx_sha}")
if (NOT EXISTS "${_dmh_mtx_stamp}")
    file(REMOVE_RECURSE "${_dmh_mtx_extract}")
    file(MAKE_DIRECTORY "${_dmh_mtx_extract}")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E tar xf "${_dmh_mtx_archive}"
        WORKING_DIRECTORY "${_dmh_mtx_extract}"
        RESULT_VARIABLE _dmh_mtx_tar_result)
    if (NOT _dmh_mtx_tar_result EQUAL 0)
        message(FATAL_ERROR "MediaMTX: could not extract ${_dmh_mtx_archive}")
    endif()
    file(WRITE "${_dmh_mtx_stamp}" "${_dmh_mtx_file}\n")
endif()

if (NOT EXISTS "${_dmh_mtx_extract}/${_dmh_mtx_exe}" OR NOT EXISTS "${_dmh_mtx_extract}/LICENSE")
    message(FATAL_ERROR "MediaMTX: ${_dmh_mtx_exe} or LICENSE missing from ${_dmh_mtx_file}")
endif()

set(DMH_MEDIAMTX_ENABLED ON)
set(DMH_MEDIAMTX_BINARY "${_dmh_mtx_extract}/${_dmh_mtx_exe}")
set(DMH_MEDIAMTX_LICENSE "${_dmh_mtx_extract}/LICENSE")
message(STATUS "MediaMTX: ${DMH_MEDIAMTX_VERSION} (${_dmh_mtx_platform}) ready at ${DMH_MEDIAMTX_BINARY}")

function(dmh_mediamtx_deploy target)
    if (NOT DMH_MEDIAMTX_ENABLED)
        return()
    endif()
    set(_sign_command "")
    if (APPLE)
        # Xcode signs the bundle after this step and accepts only signed code in Contents/Helpers. So the licence
        # goes to Contents/Resources, and the binary is signed here (the darwin_amd64 release has no signature).
        set(_dest "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Helpers")
        set(_license_dest "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Resources")
        set(_license_name "mediamtx-LICENSE")
        set(_sign_command COMMAND /usr/bin/codesign --force --sign - --timestamp=none "${_dest}/mediamtx")
    else()
        set(_dest "$<TARGET_FILE_DIR:${target}>/mediamtx")
        set(_license_dest "${_dest}")
        set(_license_name "LICENSE")
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_dest}" "${_license_dest}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${DMH_MEDIAMTX_BINARY}" "${_dest}/"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${DMH_MEDIAMTX_LICENSE}" "${_license_dest}/${_license_name}"
        ${_sign_command}
        COMMENT "Deploying MediaMTX ${DMH_MEDIAMTX_VERSION}"
        VERBATIM)
endfunction()
