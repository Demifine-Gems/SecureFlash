# SecureFlash coding standard

## Language and portability

Use ISO C11 for the flash layer and ISO C++20 for the remaining modules.
Use standard libraries and explicit-width integer types when representing
binary data. Avoid compiler-specific extensions and undefined behavior.
Keep platform-specific code isolated. Check every I/O result, validate
buffers and offsets, and document ownership and synchronization contracts.

This is a project-specific style based on LLVM, not a claim of MISRA or
AUTOSAR compliance.

## Naming and layout

- C functions: snake_case with a module prefix (flash_read).
- C++ classes and types: PascalCase (CryptoEngine).
- C++ methods, functions and local variables: snake_case (read_record).
- C++ private data members: m_ prefix (m_key).
- Macros and enumerated constants: UPPER_SNAKE_CASE.
- Four spaces, no tabs; 100-column limit; Allman braces.
- Use braces for every if, else, for and while body.
- Place pointer/reference symbols next to the declarator (FlashByte *buffer).
- Keep comments and identifiers in English.
- Use RAII for C++ resources, const correctness, and explicit error handling.

The .clang-format file is the source of truth for automatic layout.
Do not rely on formatting to detect memory-safety or security problems.

## Doxygen

Document public declarations in headers, rather than duplicating their
documentation in implementation files. Document source files with @file
and @brief. Use short implementation comments to explain non-obvious
decisions, not to restate code.

Use the same block-comment syntax in C and C++:

    /**
     * @brief Read bytes from the device.
     * @param[in] address Starting byte offset.
     * @param[out] buffer Destination buffer.
     * @param[in] size Number of bytes to read.
     * @return Status of the operation.
     * @warning The caller must serialize access to the device.
     */
    FlashStatus flash_read(size_t address, FlashByte *buffer, size_t size);

Use @retval for meaningful return codes, @pre for preconditions,
@note for caveats and ownership, @warning for important limitations,
and @throws for C++ functions that can throw. Add a @class or @struct
description for public types.

## Checks and documentation

Project targets use strict compiler warnings by default, with warnings
treated as errors (GCC/Clang: -Wall -Wextra -Wpedantic -Wshadow -Werror;
MSVC: /W4 /WX, and /permissive- for C++). External libraries are not
subjected to project warning flags. Use secureflash_enable_warnings
for every new project target.

Install clang-format (prefer a consistent LLVM version across machines,
such as 18) and Doxygen, then reconfigure:

    cmake --preset default
    cmake --build --preset debug --target format-check
    cmake --build --preset debug --target format
    cmake --build --preset debug --target docs

format-check reports differences without editing files; format edits files.
The generated HTML documentation is build/native/docs/html/index.html.
The format and docs targets are available only when their tools are installed.

To require formatting before compiling:

    cmake --preset default -DSECUREFLASH_CHECK_FORMAT=ON
    cmake --build --preset debug

Set SECUREFLASH_CHECK_FORMAT=OFF to disable the required format check.
For temporary diagnosis, SECUREFLASH_WARNINGS_AS_ERRORS=OFF keeps warnings
enabled while allowing the build to continue. Fix warnings rather than
permanently disabling this setting.
