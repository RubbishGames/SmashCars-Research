# Extract only the fixed input files used by the workbench.
cmake_minimum_required(VERSION 3.21)
if(NOT DEFINED EXPORT_ZIP OR NOT DEFINED EXPORT_DIR)
    message(FATAL_ERROR "Supply -DEXPORT_ZIP=... and -DEXPORT_DIR=...")
endif()
if(EXISTS "${EXPORT_DIR}")
    message(FATAL_ERROR "Choose a new export directory.")
endif()
file(MAKE_DIRECTORY "${EXPORT_DIR}")
file(ARCHIVE_EXTRACT INPUT "${EXPORT_ZIP}" DESTINATION "${EXPORT_DIR}"
    PATTERNS functions.csv calls.csv strings.csv string_xrefs.csv all_functions.c.txt summary.txt memory_map.csv)
