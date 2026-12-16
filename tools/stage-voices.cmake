# Run after the asset copy on every build. A missing or intentionally disabled
# local mix must also remove an earlier mix in the same build directory.
cmake_minimum_required(VERSION 3.18)
if(NOT IS_DIRECTORY "${RUNTIME}" OR NOT EXISTS "${RUNTIME}/dialogue.dcv")
    message(FATAL_ERROR "Stage the source assets before the voice bank")
endif()
if(PRIVATE_CAST AND EXISTS "${BANK}")
    configure_file("${BANK}" "${RUNTIME}/cast.dcv" COPYONLY)
else()
    file(REMOVE "${RUNTIME}/cast.dcv")
endif()
