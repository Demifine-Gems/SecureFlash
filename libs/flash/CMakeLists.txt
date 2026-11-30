# flash.h is the single source of truth for the release and ABI versions.
set(flash_header "${CMAKE_CURRENT_SOURCE_DIR}/flash.h")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${flash_header}")

file(STRINGS "${flash_header}" version_line REGEX "^#define FLASH_VERSION_STRING ")
if(NOT version_line MATCHES "^#define FLASH_VERSION_STRING \"([0-9]+[.][0-9]+[.][0-9]+)\"$")
    message(FATAL_ERROR "Invalid FLASH_VERSION_STRING in flash.h")
endif()
set(FLASH_VERSION "${CMAKE_MATCH_1}")

file(STRINGS "${flash_header}" abi_line REGEX "^#define FLASH_ABI_VERSION ")
if(NOT abi_line MATCHES "^#define FLASH_ABI_VERSION ([0-9]+)u$")
    message(FATAL_ERROR "Invalid FLASH_ABI_VERSION in flash.h")
endif()
set(FLASH_ABI_VERSION "${CMAKE_MATCH_1}")

string(REGEX MATCH "^[0-9]+" flash_major "${FLASH_VERSION}")
if(NOT FLASH_ABI_VERSION STREQUAL flash_major)
    message(FATAL_ERROR "Flash ABI version must match the release major version")
endif()

add_library(flash_lib SHARED flash.c)
set_target_properties(flash_lib PROPERTIES
    OUTPUT_NAME flash
    VERSION "${FLASH_VERSION}"
    SOVERSION "${FLASH_ABI_VERSION}"
    C_VISIBILITY_PRESET hidden
    WINDOWS_EXPORT_ALL_SYMBOLS OFF
)
if(WIN32)
    # A breaking ABI change must produce a differently named DLL.
    set_target_properties(flash_lib PROPERTIES OUTPUT_NAME "flash-${FLASH_ABI_VERSION}")
endif()

target_compile_definitions(flash_lib PRIVATE FLASH_BUILDING_LIBRARY)
target_include_directories(flash_lib PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    "$<INSTALL_INTERFACE:include>"
)
secureflash_enable_warnings(flash_lib)
if(MSVC)
    target_compile_definitions(flash_lib PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

include(GNUInstallDirs)
install(TARGETS flash_lib
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
)
install(FILES flash.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
