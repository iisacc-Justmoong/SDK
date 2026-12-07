"""Verify bounded ground packing through the public Python scene interface."""

import sys

sys.path.insert(0, sys.argv[2])
from ii3dscene import Scene


def translated(x, y, z):
    return (1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, z, 0, 0, 0, 1)


with Scene(sys.argv[1]) as scene:
    scene.execute("insert", id=1, geometry="one", bounds=((0, 0, 0), (2, 3, 2)),
                  matrix=translated(-10, 4, -10))
    scene.execute("insert", id=2, geometry="two", bounds=((0, 0, 0), (3, 2, 1)),
                  matrix=translated(20, 2, 20))
    scene.execute("insert", id=3, geometry="obstacle", bounds=((0, 0, 0), (2, 1, 2)))
    before = scene.execute("snapshot")
    settings = dict(members=(1, 2), plate=(-2, 10, -2, 10), height=0, clearance=0.5,
                    maximum_nodes=32, maximum_comparisons=100000)
    changed = scene.execute("pack_on_ground", **settings)
    assert changed == {"touched": [1, 2], "removed": []}
    after = scene.execute("snapshot")
    assert after["revision"] == before["revision"] + 1
    assert after["objects"][2] == before["objects"][2]
    assert scene.execute("world_transform", id=1)[7] == 0
    assert scene.execute("world_transform", id=2)[7] == 0

    for replacement in ({"members": (1, 1)}, {"maximum_comparisons": 0},
                        {"plate": (0, 1, 0, 1)}, {"clearance": float("nan")}):
        try:
            scene.execute("pack_on_ground", **dict(settings, **replacement))
        except ValueError:
            pass
        else:
            raise AssertionError("an invalid packing request was accepted")
        assert scene.execute("snapshot") == after

print("GROUND_PACKING_PYTHON_OK")
