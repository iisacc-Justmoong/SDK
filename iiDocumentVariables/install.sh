#!/bin/sh
set -eu
project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
builder=${IISDK_BUILDER:-iisdk-builder}
core_prefix=${IISDK_CORE_PREFIX:-"$HOME/.local/SDK/iiSDKCore"}
binding_prefix=${PYBIND11_PREFIX:-}
prefix=${IISDK_PREFIX:-"$HOME/.local/SDK/iiDocumentVariables"}
case $(uname -s) in
  Darwin) platform=macos ;;
  Linux) platform=linux ;;
  MINGW*|MSYS*|CYGWIN*) platform=windows ;;
  *) printf '%s\n' 'Set up an iiSDKBuilder kit for this host.' >&2; exit 1 ;;
esac
manifest=$(mktemp "$project_dir/resources/host.local.XXXXXX")
trap 'rm -f "$manifest"' EXIT HUP INT TERM
python3 - "$manifest" "$core_prefix" "$binding_prefix" "$platform" <<'PY'
import json
import sys
path, core, binding, platform = sys.argv[1:]
prefixes = [core] + ([binding] if binding else [])
manifest = {"schema": 1, "mode": "library",
    "project": {"name": "iiDocumentVariables", "source": "..", "targets": [],
                "cache": {"BUILD_TESTING": "ON", "IIDOCUMENTVARIABLES_BUILD_PYTHON": "ON"}},
    "projectBuildDirectory": True,
    "kits": [{"id": "host", "platform": platform, "prefixes": prefixes}]}
with open(path, "w", encoding="utf-8") as stream:
    json.dump(manifest, stream)
PY
"$builder" build --manifest "$manifest" --platform host
ctest --test-dir "$project_dir/build" --output-on-failure
cmake --install "$project_dir/build" --prefix "$prefix"
