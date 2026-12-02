# Run a copy of the probe beside a deliberately missing or incompatible module.
if(NOT DEFINED PROBE OR NOT DEFINED WORK_DIR OR NOT DEFINED EXPECTED)
    message(FATAL_ERROR "PROBE, WORK_DIR and EXPECTED are required")
endif()
if(NOT EXISTS "${WORK_DIR}/.secureflash-test-directory")
    message(FATAL_ERROR "Refusing to modify an unmarked test directory")
endif()
file(REMOVE "${WORK_DIR}/flash.dll" "${WORK_DIR}/flash.so" "${WORK_DIR}/flash.bin")
file(COPY "${PROBE}" DESTINATION "${WORK_DIR}")
if(DEFINED MODULE)
    file(COPY "${MODULE}" DESTINATION "${WORK_DIR}")
endif()
get_filename_component(probe_name "${PROBE}" NAME)
execute_process(COMMAND "${WORK_DIR}/${probe_name}"
    WORKING_DIRECTORY "${WORK_DIR}"
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
    RESULT_VARIABLE result
    TIMEOUT 10)
if(NOT result STREQUAL "1")
    message(FATAL_ERROR "Expected a loader failure, got ${result}\n${output}\n${errors}")
endif()
string(FIND "${errors}" "${EXPECTED}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "Missing diagnostic: ${EXPECTED}\n${errors}")
endif()
if(EXISTS "${WORK_DIR}/flash.bin")
    message(FATAL_ERROR "An invalid library must be rejected before opening flash")
endif()
