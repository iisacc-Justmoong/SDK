import sys
sys.path.insert(0,sys.argv[2])
from ii3dscene import Scene
with Scene(sys.argv[1]) as scene:
    change=scene.execute("insert", id=1, geometry="shape", bounds=((-1,-1,-1),(1,1,1)))
    assert change==dict(touched=[1],removed=[]) and scene.execute("world_transform",id=1)[15]==1
    scene.execute("paint_targets", targets=[dict(object=1, geometry="shape", surface="face")])
    before=scene.execute("snapshot")
    try:
        scene.execute("reparent", id=1, parent=1)
        raise AssertionError("cycle accepted")
    except ValueError:
        pass
    assert scene.execute("snapshot")==before
    for bad in (dict(id=-1,geometry="shape"),dict(id=2,geometry="bad\0name")):
        try:
            scene.execute("insert",**bad)
            raise AssertionError("invalid Python input accepted")
        except ValueError:
            pass
    assert scene.execute("snapshot")==before
    scene.execute("geometry",id=1,geometry="new")
    assert scene.execute("snapshot")["paint_targets"]==[]
