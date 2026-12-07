"""Exercise the installed binding and its explicitly selected native library."""
import sys
from pathlib import Path

prefix=Path(sys.argv[1])
sys.path.insert(0,str(prefix/"share/ii3DScene/python"))
from ii3dscene import Scene

with Scene(prefix/"lib/libii3DScene.dylib") as scene:
    scene.execute("insert",id=1,geometry="mesh",bounds=((0,0,0),(1,1,1)))
    changed=scene.execute("pack_on_ground",members=(1,),plate=(0,4,0,4),
                          maximum_nodes=8,maximum_comparisons=1000)
    assert changed=={"touched":[1],"removed":[]}
    assert scene.execute("snapshot")["revision"]==2
print("GROUND_PACK_INSTALLED_PYTHON_OK")
