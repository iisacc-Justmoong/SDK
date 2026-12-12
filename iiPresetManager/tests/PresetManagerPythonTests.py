import os
import sys
sys.path.insert(0, sys.argv[1])
import iiPresetManager as presets

if sys.platform == "win32" and os.environ.get("IISDK_EXPECT_SHARED") == "1":
    import ctypes
    from pathlib import Path
    native = Path(presets.__file__).with_name("iiPresetManager.dll")
    assert native.is_file()
    ctypes.WinDLL(str(native))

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

# The new kind preserves the same validation and revision behavior in Python.
brush = presets.DefineRequest()
brush.id, brush.kind = "b1", presets.Kind.brush
brush.name, brush.category, brush.payload_ref = "Grid", "Brushes", "brush:v1"
created_brush = presets.define(created.catalog, brush)
assert created_brush.error == presets.Error.none and created_brush.preset.version == 1
assert presets.define(created_brush.catalog, brush).error == presets.Error.name_conflict
brush.policy, brush.replace_id, brush.expected_version = presets.CollisionPolicy.replace, "b1", 1
brush.payload_ref = "brush:v2"
updated_brush = presets.define(created_brush.catalog, brush)
assert updated_brush.error == presets.Error.none and updated_brush.preset.version == 2
assert presets.define(updated_brush.catalog, brush).error == presets.Error.stale_version
