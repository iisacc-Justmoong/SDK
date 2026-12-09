#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
prefix=${1:-${INSTALL_PREFIX:-"$root/build/install"}}
if [ -n "${IISDK_BUILDER:-}" ]; then
    builder=$IISDK_BUILDER
elif [ -x "$root/../iiSDKBuilder/build/iisdk-builder" ]; then
    builder="$root/../iiSDKBuilder/build/iisdk-builder"
else
    builder="$HOME/.local/SDK/iiSDKBuilder/bin/iisdk-builder"
fi
config=${IICOMMANDREGISTRY_BUILD_CONFIG:-}
if [ -z "$config" ] && [ -f "$root/build/CMakeCache.txt" ]; then
    config=$(sed -n 's/^CMAKE_BUILD_TYPE:[^=]*=//p' "$root/build/CMakeCache.txt")
fi
config=${config:-Release}
"$builder" build --mode library --project "$root" --project-build-directory --platform host --configuration "$config"
ctest --test-dir "$root/build" -C "$config" --output-on-failure --no-tests=error
cmake --install "$root/build" --config "$config" --prefix "$prefix"
