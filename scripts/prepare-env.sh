#!/usr/bin/env bash
# Source this script to prepare GCC and configure the native CMake build.
# Linux uses system OpenSSL development packages, not vcpkg.
if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
    printf '%s\n' 'Run: source ./scripts/prepare-env.sh' >&2
    exit 1
fi

_secureflash_prepare_env()
{
    local tool
    for tool in cmake ctest ninja gcc g++; do
        if ! command -v "$tool" >/dev/null 2>&1; then
            printf 'Required tool not found: %s\n' "$tool" >&2
            return 1
        fi
    done

    export CC=gcc
    export CXX=g++

    # pkg-config is optional; CMake is the authoritative dependency check.
    if command -v pkg-config >/dev/null 2>&1; then
        if pkg-config --atleast-version=3.0 libcrypto; then
            printf 'OpenSSL libcrypto: %s\n' "$(pkg-config --modversion libcrypto)"
        else
            printf '%s\n' 'OpenSSL 3 development files not found by pkg-config; checking with CMake.' >&2
        fi
    fi

    if ! (cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && cmake --preset default); then
        printf '%s\n' 'CMake configuration failed. See the error above.' >&2
        printf '%s\n' 'If OpenSSL is missing, install libssl-dev (Debian/Ubuntu) or openssl-devel (Fedora).' >&2
        return 1
    fi

    printf '%s\n' 'Environment ready. Run cmake --build --preset debug or release.'
}

if _secureflash_prepare_env; then
    unset -f _secureflash_prepare_env
    return 0
else
    unset -f _secureflash_prepare_env
    return 1
fi
