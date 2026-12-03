import sys
sys.path.insert(0, sys.argv[1])
import iiPresetManager as presets

request = presets.DefineRequest()
request.id, request.name, request.category, request.payload_ref = "p1", "Grid", "Pattern", "data:v1"
created = presets.define([], request)
assert created.error == presets.Error.none and created.preset.version == 1
request.policy = presets.CollisionPolicy.replace
request.replace_id, request.expected_version, request.payload_ref = "p1", 1, "data:v2"
replaced = presets.define(created.catalog, request)
assert replaced.error == presets.Error.none and replaced.preset.version == 2
assert replaced.preset.id == "p1" and created.preset.version == 1
assert presets.define(replaced.catalog, request).error == presets.Error.stale_version
