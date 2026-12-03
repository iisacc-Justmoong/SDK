"""Render a fixed scene into a caller-owned linear RGBA8 byte string."""
import ctypes as C

class _Vec(C.Structure):
    """Finite world-space vector passed by value across the C boundary."""
    _fields_=[("x",C.c_double),("y",C.c_double),("z",C.c_double)]
class _Color(C.Structure):
    """Linear straight-alpha color; native validation owns range checking."""
    _fields_=[("r",C.c_double),("g",C.c_double),("b",C.c_double),("a",C.c_double)]
class _Triangle(C.Structure):
    """World-space triangle with an index into the borrowed material array."""
    _fields_=[("a",_Vec),("b",_Vec),("c",_Vec),("material",C.c_uint32)]
class _Light(C.Structure):
    """Directional light pointing from a surface toward the light source."""
    _fields_=[("direction",_Vec),("intensity",C.c_double)]
class _Snapshot(C.Structure):
    """Borrowed arrays remain valid for the synchronous render call only."""
    _fields_=[("position",_Vec),("target",_Vec),("up",_Vec),("fov",C.c_double),("near_plane",C.c_double),("far_plane",C.c_double),("triangles",C.POINTER(_Triangle)),("triangle_count",C.c_size_t),("materials",C.POINTER(_Color)),("material_count",C.c_size_t),("lights",C.POINTER(_Light)),("light_count",C.c_size_t),("ambient",C.c_double),("background",_Color)]
class _Options(C.Structure):
    """Output dimensions and explicit bound on per-ray scene work."""
    _fields_=[("width",C.c_uint32),("height",C.c_uint32),("samples",C.c_uint32),("max_work",C.c_uint64)]

def render(library_path, snapshot, *, width, height, samples=1, max_work=100000000):
    """Render one immutable mapping; raise ValueError on invalid input or work limit.

    Triangle entries have a/b/c three-vectors and a material index; materials
    are RGBA tuples, lights have direction and intensity. The returned bytes
    have no native lifetime. library_path is always supplied by the caller.
    """
    if not (0<width<=0xffffffff and 0<height<=0xffffffff and samples in (1,4) and 0<max_work<=0xffffffffffffffff):
        raise ValueError("invalid dimensions, samples or work limit")
    triangles=snapshot.get("triangles",()); materials=snapshot.get("materials",()); lights=snapshot.get("lights",())
    if len(materials)>max_work or width*height*samples*max(1,len(triangles)+len(lights))>max_work: raise ValueError("render exceeds work limit")
    ts=(_Triangle*len(triangles))(*(_Triangle(_Vec(*t["a"]),_Vec(*t["b"]),_Vec(*t["c"]),t["material"]) for t in triangles))
    ms=(_Color*len(materials))(*(_Color(*m) for m in materials))
    ls=(_Light*len(lights))(*(_Light(_Vec(*l["direction"]),l["intensity"]) for l in lights))
    camera=snapshot.get("camera",{})
    s=_Snapshot(_Vec(*camera.get("position",(0,0,3))),_Vec(*camera.get("target",(0,0,0))),_Vec(*camera.get("up",(0,1,0))),camera.get("fov",45),camera.get("near_plane",0.01),camera.get("far_plane",1000),ts,len(ts),ms,len(ms),ls,len(ls),snapshot.get("ambient",0),_Color(*snapshot.get("background",(0,0,0,1))))
    options=_Options(width,height,samples,max_work); output=(C.c_uint8*(width*height*4))(); error=C.create_string_buffer(1024)
    lib=C.CDLL(str(library_path)); call=lib.ii3drender_render
    call.argtypes=[C.POINTER(_Snapshot),C.POINTER(_Options),C.POINTER(C.c_uint8),C.c_size_t,C.c_char_p,C.c_size_t]; call.restype=C.c_int
    if not call(C.byref(s),C.byref(options),output,len(output),error,len(error)): raise ValueError(error.value.decode("utf-8"))
    return bytes(output)
