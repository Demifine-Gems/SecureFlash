# The flash library has its own release and ABI version.
set(FLASH_VERSION 1.0.0)
string(REGEX MATCH "^[0-9]+" FLASH_ABI_VERSION "${FLASH_VERSION}")

configure_file(flash_version.h.in "${CMAKE_CURRENT_BINARY_DIR}/flash_version.h" @ONLY)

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
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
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
install(FILES flash.h "${CMAKE_CURRENT_BINARY_DIR}/flash_version.h"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
