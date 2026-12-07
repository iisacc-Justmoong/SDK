"""Prepare one indexed triangle mesh; encoding and delivery stay with the host."""
import ctypes as C
class _Vec(C.Structure):
    """A caller-owned coordinate passed by value to the native function."""
    _fields_=[("x",C.c_double),("y",C.c_double),("z",C.c_double)]
class _Triangle(C.Structure):
    """Three indices into the request vertex array; winding is significant."""
    _fields_=[("a",C.c_uint32),("b",C.c_uint32),("c",C.c_uint32)]
class _Request(C.Structure):
    """Borrowed mesh arrays and explicit units, device dimensions and limits."""
    _fields_=[("vertices",C.POINTER(_Vec)),("vertex_count",C.c_size_t),("triangles",C.POINTER(_Triangle)),("triangle_count",C.c_size_t),("unit",C.c_int),("device",_Vec),("placement_mm",_Vec),("max_vertices",C.c_size_t),("max_triangles",C.c_size_t)]
_UNITS={"mm":0,"cm":1,"m":2,"in":3}
class PreparationError(ValueError):
    """Native rejection with stable category code and a human-readable reason."""
    def __init__(self,code,message): super().__init__(message); self.code=code

def prepare(library_path, vertices, triangles, *, unit, device_mm, placement_mm=(0,0,0), max_vertices=10000000, max_triangles=20000000, max_shell_tests=100000000):
    """Return owned millimetre vertices, triangles and bounds; retain no pointers."""
    if unit not in _UNITS: raise ValueError("unit must be mm, cm, m or in")
    if max_vertices<=0 or max_triangles<=0 or max_shell_tests<=0: raise ValueError("limits must be positive")
    if len(vertices)>max_vertices or len(triangles)>max_triangles: raise PreparationError(2,"mesh exceeds input limits")
    for t in triangles:
        if len(t)!=3 or any(i<0 or i>0xffffffff for i in t): raise ValueError("triangle indices must be unsigned 32-bit integers")
    vs=(_Vec*len(vertices))(*(_Vec(*v) for v in vertices)); ts=(_Triangle*len(triangles))(*(_Triangle(*t) for t in triangles))
    r=_Request(vs,len(vs),ts,len(ts),_UNITS[unit],_Vec(*device_mm),_Vec(*placement_mm),max_vertices,max_triangles)
    out=(_Vec*len(vertices))(); bounds=(_Vec*2)(); code=C.c_int(); error=C.create_string_buffer(1024)
    lib=C.CDLL(str(library_path)); call=lib.ii3dprinting_prepare_with_work_limit
    call.argtypes=[C.POINTER(_Request),C.c_size_t,C.POINTER(_Vec),C.c_size_t,C.POINTER(_Vec),C.POINTER(C.c_int),C.c_char_p,C.c_size_t];call.restype=C.c_int
    if not call(C.byref(r),max_shell_tests,out,len(out),bounds,C.byref(code),error,len(error)): raise PreparationError(code.value,error.value.decode("utf-8"))
    unpack=lambda v:(v.x,v.y,v.z)
    return dict(vertices_mm=[unpack(v) for v in out],triangles=[tuple(t) for t in triangles],minimum_mm=unpack(bounds[0]),maximum_mm=unpack(bounds[1]),unit="mm",up_axis="z")

class _DeliveryFile(C.Structure):
    """Borrowed encoded file view retained only for delivery validation."""
    _fields_=[("relative_path",C.c_char_p),("content_type",C.c_char_p),("data",C.POINTER(C.c_uint8)),("size",C.c_size_t)]
class _Delivery(C.Structure):
    """Borrowed destination and bundle metadata, never an implicit transfer."""
    _fields_=[("destination",C.c_char_p),("main_file",C.c_char_p),("unit",C.c_int),("up_axis",C.c_int),("files",C.POINTER(_DeliveryFile)),("file_count",C.c_size_t),("max_files",C.c_size_t),("max_bytes",C.c_size_t)]
class _DeliverySummary(C.Structure):
    """Native-validated counts; the payload remains owned by the caller."""
    _fields_=[("file_count",C.c_size_t),("byte_count",C.c_size_t)]

def validate_delivery(library_path, *, destination, main_file, unit, up_axis, files, max_files=1024, max_bytes=256*1024*1024):
    """Validate a borrowed encoded bundle; no publication or decoding occurs."""
    if unit not in _UNITS or up_axis not in ("x","y","z"): raise ValueError("invalid encoded unit or up axis")
    if max_files<=0 or max_bytes<=0: raise ValueError("delivery limits must be positive")
    if len(files)>max_files: raise PreparationError(2,"delivery file count exceeds limit")
    if sum(len(f["data"]) for f in files)>max_bytes: raise PreparationError(2,"delivery byte limit exceeded")
    def encode(s):
        if "\0" in s: raise ValueError("NUL is not allowed in delivery strings")
        return s.encode("utf-8")
    keep=[]; fs=(_DeliveryFile*len(files))()
    for i,f in enumerate(files):
        name=encode(f["path"]); content_type=encode(f["content_type"]); data=bytes(f["data"])
        buffer=(C.c_uint8*len(data)).from_buffer_copy(data); keep.extend((name,content_type,buffer))
        fs[i]=_DeliveryFile(name,content_type,buffer,len(data))
    request=_Delivery(encode(destination),encode(main_file),_UNITS[unit],("x","y","z").index(up_axis),fs,len(files),max_files,max_bytes)
    result=_DeliverySummary(); code=C.c_int(); error=C.create_string_buffer(1024)
    lib=C.CDLL(str(library_path)); call=lib.ii3dprinting_validate_delivery
    call.argtypes=[C.POINTER(_Delivery),C.POINTER(_DeliverySummary),C.POINTER(C.c_int),C.c_char_p,C.c_size_t]; call.restype=C.c_int
    if not call(C.byref(request),C.byref(result),C.byref(code),error,len(error)): raise PreparationError(code.value,error.value.decode("utf-8"))
    return dict(file_count=result.file_count,byte_count=result.byte_count)
