# ii3DScene

A C++23 value-based editing scene for stable object IDs, parent-child relations, affine transforms, grouping, grounding and surface-paint targets. Geometry stays in caller-owned assets; grouping never merges meshes. The application owns the scene, schedules edits, and forwards returned revision and changed IDs to its observers.

`ii::scene::apply` validates an input scene and returns a new scene or a detailed error without modifying the input. `world_transform` resolves a node's world matrix. See [the contract](docs/contract.md) for bounds, coordinate and lifetime rules and [the mesh-processing decision](docs/mesh-processing-decision.md) for the separate topology boundary.

Use iiSDKBuilder and the installed iiSDKCore Contracts component:

```sh
IISDKCORE_ROOT="$HOME/.local/SDK/iiSDKCore" \
  "$HOME/.local/SDK/iiSDKBuilder/bin/iisdk-builder" build \
  --mode library --project . --platform host
```

`./install.sh` builds with iiSDKBuilder and installs to `~/.local/SDK/ii3DScene`. Override `IISDKBUILDER`, `IISDKCORE_ROOT` or `IISDK_INSTALL_PREFIX` explicitly when needed. For CMake consumers, use `find_package(ii3DScene CONFIG REQUIRED)` and link `ii3DScene::ii3DScene` or call `ii3dscene_use(target)`. Include `<ii3DScene>`. `BUILD_SHARED_LIBS`, `II3DSCENE_BUILD_EXAMPLES`, `II3DSCENE_BUILD_PYTHON` and `BUILD_TESTING` are configurable. Python uses the same native implementation through `src/python/ii3dscene.py` and an explicit shared-library path.

```python
from ii3dscene import Scene
with Scene(library_path) as scene:
    changes = scene.execute("insert", id=1, geometry="asset-1", bounds=((-1,-1,-1),(1,1,1)))
    world_matrix = scene.execute("world_transform", id=1)
    snapshot = scene.execute("snapshot")
```

Automated tests use `ctest --test-dir build --output-on-failure`. The library has no file, rendering or mesh-algorithm dependencies. Platform execution beyond the tested host requires its own toolchain and verification.
