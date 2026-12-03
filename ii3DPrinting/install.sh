#!/bin/sh
# Build through iiSDKBuilder, then publish the validated kit into the requested prefix.
set -eu
module_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
: "${IISDKBUILDER:=$HOME/.local/SDK/iiSDKBuilder/bin/iisdk-builder}"
: "${IISDKCORE_ROOT:=$HOME/.local/SDK/iiSDKCore}"
: "${IISDK_INSTALL_PREFIX:=$HOME/.local/SDK/ii3DPrinting}"
export IISDKCORE_ROOT
"$IISDKBUILDER" build --mode library --project "$module_dir" --platform host
kit_prefix=$(python3 -c 'import json,sys; r=json.load(open(sys.argv[1], encoding="utf-8")); assert r["succeeded"] and len(r["kits"]) == 1; print(r["kits"][0]["installedPrefix"])' "$module_dir/build/iiSDKBuilder/report.json")
cmake -E make_directory "$IISDK_INSTALL_PREFIX"
cmake -E copy_directory "$kit_prefix" "$IISDK_INSTALL_PREFIX"
