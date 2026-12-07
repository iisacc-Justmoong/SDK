"""Check that the additive C entry point rejects invalid borrowed inputs."""

import ctypes as C
import sys


class GroundPack(C.Structure):
    _fields_ = [("ids", C.POINTER(C.c_uint64)), ("id_count", C.c_size_t),
                ("minimum_x", C.c_double), ("maximum_x", C.c_double),
                ("minimum_z", C.c_double), ("maximum_z", C.c_double),
                ("height", C.c_double), ("clearance", C.c_double),
                ("maximum_nodes", C.c_size_t), ("maximum_comparisons", C.c_size_t)]


library = C.CDLL(sys.argv[1])
library.ii3dscene_create.restype = C.c_void_p
library.ii3dscene_destroy.argtypes = [C.c_void_p]
library.ii3dscene_revision.argtypes = [C.c_void_p]
library.ii3dscene_revision.restype = C.c_uint64
library.ii3dscene_pack.argtypes = [C.c_void_p, C.POINTER(GroundPack), C.POINTER(C.c_char_p)]
library.ii3dscene_pack.restype = C.c_int

scene = library.ii3dscene_create()
assert scene
try:
    error = C.c_char_p()
    assert not library.ii3dscene_pack(scene, None, C.byref(error)) and error.value
    missing = GroundPack(None, 1, 0, 10, 0, 10, 0, 0, 10, 100)
    assert not library.ii3dscene_pack(scene, C.byref(missing), C.byref(error)) and error.value
    # The supplied count exceeds authority; the intentionally invalid address
    # must never be dereferenced before this request is rejected.
    bad_pointer = C.cast(C.c_void_p(1), C.POINTER(C.c_uint64))
    oversized = GroundPack(bad_pointer, 2, 0, 10, 0, 10, 0, 0, 1, 100)
    assert not library.ii3dscene_pack(scene, C.byref(oversized), C.byref(error)) and error.value
    assert library.ii3dscene_revision(scene) == 0
finally:
    library.ii3dscene_destroy(scene)

print("GROUND_PACKING_C_ABI_OK")
