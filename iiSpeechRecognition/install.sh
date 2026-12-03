#!/bin/sh
set -eu
project=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
builder=${IISDK_BUILDER:-"$project/../iiSDKBuilder/build/iisdk-builder"}
if [ ! -x "$builder" ] && [ -z "${IISDK_BUILDER:-}" ]; then
    builder="$HOME/.local/SDK/iiSDKBuilder/bin/iisdk-builder"
fi
"$builder" build --mode library --project "$project" --project-build-directory --platform host
ctest --test-dir "$project/build" --output-on-failure --no-tests=error
if [ -n "${IISDK_INSTALL_PREFIX:-}" ]; then
    cmake --install "$project/build" --prefix "$IISDK_INSTALL_PREFIX"
else
    cmake --install "$project/build"
fi
