set(TARGET_NAME "mresdk")

set(MRE_SDK "$ENV{MRE_SDK}" CACHE PATH "Path to MRE SDK directory")

if(NOT MRE_SDK)
    message(FATAL_ERROR "Variable MRE_SDK is not set. Please set the ENV variable or pass -DMRE_SDK=...")
endif()

SET(MRE_SDK_INCLUDE_DIR "${MRE_SDK}/include")

if(NOT EXISTS "${MRE_SDK_INCLUDE_DIR}")
    message(FATAL_ERROR "Include directory not found: ${MRE_SDK_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${MRE_SDK_INCLUDE_DIR}/vmsys.h")
    message(FATAL_ERROR "Header file not found: ${MRE_SDK_INCLUDE_DIR}/vmsys.h")
endif()

message(STATUS "Found MRE_SDK: ${MRE_SDK}")

set(PATCHED_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/mre_sdk_patched")

file(COPY "${MRE_SDK_INCLUDE_DIR}/"
     DESTINATION "${PATCHED_INCLUDE_DIR}"
     FILES_MATCHING
     PATTERN "*.h"
     PATTERN "vmsys.h" EXCLUDE
)

set(PATCHED_VMSYS "${PATCHED_INCLUDE_DIR}/vmsys.h")
file(READ "${MRE_SDK_INCLUDE_DIR}/vmsys.h" VMSYS_CONTENT)

string(REGEX REPLACE
    "typedef[ \t]+unsigned[ \t]+long[ \t]+VMUINT32;"
    "typedef unsigned int VMUINT32;"
    VMSYS_CONTENT "${VMSYS_CONTENT}"
)
string(REGEX REPLACE
    "typedef[ \t]+long[ \t]+VMINT32;"
    "typedef int VMINT32;"
    VMSYS_CONTENT "${VMSYS_CONTENT}"
)

set(TMP_VMSYS "${CMAKE_CURRENT_BINARY_DIR}/vmsys.h.tmp")
file(WRITE "${TMP_VMSYS}" "${VMSYS_CONTENT}")
configure_file("${TMP_VMSYS}" "${PATCHED_VMSYS}" COPYONLY)

file(GLOB sdk_headers CONFIGURE_DEPENDS "${PATCHED_INCLUDE_DIR}/*.h")
file(GLOB local_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(${TARGET_NAME} STATIC ${sdk_headers} ${local_headers} null.c)

target_include_directories(${TARGET_NAME} PUBLIC
    "${PATCHED_INCLUDE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

source_group("MRE SDK" FILES ${sdk_headers})
source_group("Local Headers" FILES ${local_headers})