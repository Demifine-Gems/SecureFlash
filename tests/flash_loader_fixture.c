/**
 * @file flash_loader_fixture.c
 * @brief Deliberately incomplete flash library for rejection tests.
 */
#include <stdint.h>

#if defined(_WIN32)
#define FIXTURE_EXPORT __declspec(dllexport)
#define FIXTURE_CALL __cdecl
#else
#define FIXTURE_EXPORT __attribute__((visibility("default")))
#define FIXTURE_CALL
#endif

/* A wrong ABI must be rejected before attempting to resolve any other symbol.
 * With ABI 1, the loader must reject the missing flash_get_version symbol. */
FIXTURE_EXPORT uint32_t FIXTURE_CALL flash_get_abi_version(void)
{
    return FIXTURE_ABI;
}
