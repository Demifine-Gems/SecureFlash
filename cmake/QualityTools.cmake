option(SECUREFLASH_WARNINGS_AS_ERRORS "Treat project compiler warnings as errors" ON)
option(SECUREFLASH_CHECK_FORMAT "Require clang-format checks before building" OFF)

find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format-18 clang-format NO_CMAKE_FIND_ROOT_PATH)
if(CLANG_FORMAT_EXECUTABLE)
    file(GLOB_RECURSE SECUREFLASH_FORMAT_SOURCES CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/libs/*.c" "${PROJECT_SOURCE_DIR}/libs/*.h"
        "${PROJECT_SOURCE_DIR}/libs/*.cpp" "${PROJECT_SOURCE_DIR}/libs/*.hpp"
        "${PROJECT_SOURCE_DIR}/examples/*.c" "${PROJECT_SOURCE_DIR}/examples/*.h"
        "${PROJECT_SOURCE_DIR}/examples/*.cpp" "${PROJECT_SOURCE_DIR}/examples/*.hpp"
        "${PROJECT_SOURCE_DIR}/tests/*.c" "${PROJECT_SOURCE_DIR}/tests/*.h"
        "${PROJECT_SOURCE_DIR}/tests/*.cpp" "${PROJECT_SOURCE_DIR}/tests/*.hpp"
        "${PROJECT_SOURCE_DIR}/app/*.c" "${PROJECT_SOURCE_DIR}/app/*.h"
        "${PROJECT_SOURCE_DIR}/app/*.cpp" "${PROJECT_SOURCE_DIR}/app/*.hpp"
    )
    add_custom_target(format
        COMMAND "${CLANG_FORMAT_EXECUTABLE}" --style=file -i ${SECUREFLASH_FORMAT_SOURCES}
        COMMENT "Formatting project source files" VERBATIM)
    add_custom_target(format-check
        COMMAND "${CLANG_FORMAT_EXECUTABLE}" --style=file --dry-run --Werror ${SECUREFLASH_FORMAT_SOURCES}
        COMMENT "Checking project source formatting" VERBATIM)
elseif(SECUREFLASH_CHECK_FORMAT)
    message(FATAL_ERROR "SECUREFLASH_CHECK_FORMAT requires clang-format")
else()
    message(STATUS "clang-format not found; format targets unavailable")
endif()

function(secureflash_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 $<$<COMPILE_LANGUAGE:CXX>:/permissive->)
        if(SECUREFLASH_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE
            "$<$<COMPILE_LANG_AND_ID:C,GNU,Clang,AppleClang>:-Wall;-Wextra;-Wpedantic;-Wshadow>"
            "$<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>:-Wall;-Wextra;-Wpedantic;-Wshadow>")
        if(SECUREFLASH_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE
                $<$<COMPILE_LANG_AND_ID:C,GNU,Clang,AppleClang>:-Werror>
                $<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>:-Werror>)
        endif()
    endif()
    if(SECUREFLASH_CHECK_FORMAT)
        add_dependencies(${target} format-check)
    endif()
endfunction()

find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    set(DOXYGEN_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/docs")
    set(DOXYGEN_GENERATE_HTML YES)
    set(DOXYGEN_GENERATE_LATEX NO)
    set(DOXYGEN_EXTRACT_ALL NO)
    set(DOXYGEN_EXTRACT_STATIC NO)
    set(DOXYGEN_RECURSIVE YES)
    set(DOXYGEN_FILE_PATTERNS *.h *.hpp *.c *.cpp)
    doxygen_add_docs(docs "${PROJECT_SOURCE_DIR}/libs" "${PROJECT_SOURCE_DIR}/examples"
        COMMENT "Generating SecureFlash API documentation")
else()
    message(STATUS "Doxygen not found; docs target unavailable")
endif()
