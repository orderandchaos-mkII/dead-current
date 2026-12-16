# One resource set for the command-line build and the Finder bundle.
# RUNTIME is the build/assets directory. With STAGE, copy and verify another tree.
cmake_minimum_required(VERSION 3.18)
if(NOT IS_DIRECTORY "${RUNTIME}")
    message(FATAL_ERROR "Missing build assets at ${RUNTIME}")
endif()
if(DEFINED STAGE)
    file(MAKE_DIRECTORY "${STAGE}/audio")
endif()
get_filename_component(source "${CMAKE_CURRENT_LIST_DIR}/../assets" ABSOLUTE)
set(required
    soundbank.dcb kestrel.bin.gz silt.bin.gz finds.bin.gz horrors.bin.gz items.bin.gz traders.bin.gz folio.bin
    motions.bin.gz brush.bin.gz prints.bin.gz paint.glsl scene.vert scene.frag tape.frag
    fonts/Inter-SemiBold.ttf fonts/OverpassMono-Bold.ttf fonts/OFL.txt fonts/README.md)
# Include newly authored atlases, shaders, fonts and optional audio automatically.
# The five escape illustrations are authoring inputs already baked into items.bin.gz.
file(GLOB extra RELATIVE "${source}"
    "${source}/*.bin.gz" "${source}/*.bin" "${source}/*.glsl" "${source}/*.vert"
    "${source}/*.frag" "${source}/fonts/*.ttf" "${source}/fonts/*.otf"
    "${source}/fonts/*.txt" "${source}/audio/*.wav")
list(REMOVE_ITEM extra escape-items.bin.gz)
list(APPEND required ${extra})
list(REMOVE_DUPLICATES required)
foreach(asset IN LISTS required)
    set(input "${RUNTIME}/${asset}")
    if(NOT EXISTS "${input}")
        message(FATAL_ERROR "Missing runtime resource ${asset}")
    endif()
    file(SIZE "${input}" size)
    if(size EQUAL 0)
        message(FATAL_ERROR "Empty runtime resource ${asset}")
    endif()
    file(SHA256 "${input}" digest)
    if(NOT asset STREQUAL "soundbank.dcb")
        file(SHA256 "${source}/${asset}" original)
        if(NOT original STREQUAL digest)
            message(FATAL_ERROR "Stale runtime resource ${asset}")
        endif()
    endif()
    if(DEFINED STAGE)
        get_filename_component(parent "${STAGE}/${asset}" DIRECTORY)
        file(MAKE_DIRECTORY "${parent}")
        configure_file("${input}" "${STAGE}/${asset}" COPYONLY)
        file(SHA256 "${STAGE}/${asset}" installed)
        if(NOT installed STREQUAL digest)
            message(FATAL_ERROR "Incorrect bundled resource ${asset}")
        endif()
    endif()
endforeach()
list(LENGTH required count)
message(STATUS "Verified ${count} runtime resources")
