"""Explicit-library ctypes binding for ii3DScene's transactional scene state."""
import ctypes as C

class _Target(C.Structure):
    """C target view; string storage remains owned by its creating caller."""
    _fields_ = [("object", C.c_uint64), ("geometry", C.c_char_p), ("surface", C.c_char_p), ("material_slot", C.c_uint32), ("uv_set", C.c_uint32)]

class _Command(C.Structure):
    """One borrowed C command; arrays must outlive the synchronous native call."""
    _fields_ = [("operation", C.c_uint32), ("id", C.c_uint64), ("parent", C.c_uint64), ("flag", C.c_int), ("has_bounds", C.c_int), ("matrix", C.c_double*16), ("minimum", C.c_double*3), ("maximum", C.c_double*3), ("height", C.c_double), ("geometry", C.c_char_p), ("ids", C.POINTER(C.c_uint64)), ("id_count", C.c_size_t), ("targets", C.POINTER(_Target)), ("target_count", C.c_size_t)]

class _GroundPack(C.Structure):
    """Packing values and borrowed IDs, retained by Python for the call."""
    _fields_ = [("ids", C.POINTER(C.c_uint64)), ("id_count", C.c_size_t),
                ("minimum_x", C.c_double), ("maximum_x", C.c_double),
                ("minimum_z", C.c_double), ("maximum_z", C.c_double),
                ("height", C.c_double), ("clearance", C.c_double),
                ("maximum_nodes", C.c_size_t), ("maximum_comparisons", C.c_size_t)]

class _Object(C.Structure):
    """Snapshot row whose geometry pointer is copied before scene mutation."""
    _fields_ = [("id", C.c_uint64), ("parent", C.c_uint64), ("kind", C.c_int), ("has_bounds", C.c_int), ("matrix", C.c_double*16), ("minimum", C.c_double*3), ("maximum", C.c_double*3), ("geometry", C.c_char_p)]

_IDENTITY = (1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1)
_OPERATIONS = {"insert":1, "erase":2, "transform":3, "geometry":4, "reparent":5, "group":6, "ungroup":7, "ground":8, "paint_targets":9}

def _integer(value, bits):
    """Reject truncation before passing caller data into a fixed-width C field."""
    if not isinstance(value, int) or isinstance(value, bool) or value<0 or value>=(1<<bits):
        raise ValueError("ID or index is outside its unsigned integer range")
    return value

def _encode(value):
    """Encode a C-compatible string without silently truncating embedded NUL."""
    if not isinstance(value,str) or "\0" in value:
        raise ValueError("strings must not contain NUL")
    return value.encode("utf-8")

class Scene:
    """Owns a native scene; provide the library path explicitly and synchronize access."""
    def __init__(self, library_path):
        self._lib = C.CDLL(str(library_path))
        lib = self._lib
        lib.ii3dscene_create.restype = C.c_void_p
        lib.ii3dscene_destroy.argtypes = [C.c_void_p]
        lib.ii3dscene_apply.argtypes = [C.c_void_p, C.POINTER(_Command), C.POINTER(C.c_char_p)]
        lib.ii3dscene_apply.restype = C.c_int
        lib.ii3dscene_pack.argtypes = [C.c_void_p, C.POINTER(_GroundPack), C.POINTER(C.c_char_p)]
        lib.ii3dscene_pack.restype = C.c_int
        lib.ii3dscene_revision.argtypes = [C.c_void_p]; lib.ii3dscene_revision.restype = C.c_uint64
        lib.ii3dscene_object_count.argtypes = [C.c_void_p]; lib.ii3dscene_object_count.restype = C.c_size_t
        lib.ii3dscene_object_at.argtypes = [C.c_void_p,C.c_size_t,C.POINTER(_Object)]; lib.ii3dscene_object_at.restype = C.c_int
        lib.ii3dscene_target_count.argtypes = [C.c_void_p]; lib.ii3dscene_target_count.restype = C.c_size_t
        lib.ii3dscene_target_at.argtypes = [C.c_void_p,C.c_size_t,C.POINTER(_Target)]; lib.ii3dscene_target_at.restype = C.c_int
        for kind in ("touched", "removed"):
            count=getattr(lib,"ii3dscene_"+kind+"_count"); count.argtypes=[C.c_void_p]; count.restype=C.c_size_t
            at=getattr(lib,"ii3dscene_"+kind+"_at"); at.argtypes=[C.c_void_p,C.c_size_t]; at.restype=C.c_uint64
        lib.ii3dscene_world.argtypes=[C.c_void_p,C.c_uint64,C.POINTER(C.c_double),C.POINTER(C.c_char_p)]; lib.ii3dscene_world.restype=C.c_int
        self._handle = lib.ii3dscene_create()
        if not self._handle: raise MemoryError("cannot allocate scene")

    def close(self):
        """Release this handle; snapshots already returned remain Python-owned."""
        if self._handle:
            self._lib.ii3dscene_destroy(self._handle); self._handle = None

    def __enter__(self): return self
    def __exit__(self, *_): self.close()
    def __del__(self):
        if getattr(self,"_handle",None): self.close()

    def execute(self, operation, *, id=0, parent=0, group=False, preserve_world=True, matrix=_IDENTITY, geometry="", bounds=None, members=(), height=0, targets=(), plate=None, clearance=0, maximum_nodes=0, maximum_comparisons=0):
        """Execute one edit or read-only query; failures preserve the scene.

        ``snapshot`` returns Python-owned state, ``world_transform`` resolves an
        ID, and editing operations return touched/removed IDs. The caller owns
        serialization and synchronizes concurrent access to this native handle.
        """
        if not self._handle: raise ValueError("scene is closed")
        if operation=="world_transform":
            _integer(id,64); output=(C.c_double*16)(); error=C.c_char_p()
            if not self._lib.ii3dscene_world(self._handle,id,output,C.byref(error)):
                raise ValueError(error.value.decode("utf-8") if error.value else "scene failure")
            return list(output)
        if operation=="snapshot":
            objects=[]; selected=[]; lib=self._lib
            for i in range(lib.ii3dscene_object_count(self._handle)):
                o=_Object(); lib.ii3dscene_object_at(self._handle,i,C.byref(o))
                objects.append(dict(id=o.id,parent=o.parent,group=bool(o.kind),matrix=list(o.matrix),geometry=o.geometry.decode("utf-8"),bounds=(list(o.minimum),list(o.maximum)) if o.has_bounds else None))
            for i in range(lib.ii3dscene_target_count(self._handle)):
                t=_Target(); lib.ii3dscene_target_at(self._handle,i,C.byref(t))
                selected.append(dict(object=t.object,geometry=t.geometry.decode("utf-8"),surface=t.surface.decode("utf-8"),material_slot=t.material_slot,uv_set=t.uv_set))
            return dict(revision=lib.ii3dscene_revision(self._handle),objects=objects,paint_targets=selected)
        if operation=="pack_on_ground":
            if plate is None or len(plate)!=4: raise ValueError("plate must contain minimum and maximum X and Z")
            size_bits=C.sizeof(C.c_size_t)*8
            _integer(maximum_nodes,size_bits); _integer(maximum_comparisons,size_bits)
            if len(members)>maximum_nodes: raise ValueError("packing selection exceeds its size allowance")
            for member in members: _integer(member,64)
            ids=(C.c_uint64*len(members))(*members)
            request=_GroundPack(ids,len(members),*plate,height,clearance,maximum_nodes,maximum_comparisons)
            error=C.c_char_p()
            if not self._lib.ii3dscene_pack(self._handle,C.byref(request),C.byref(error)):
                raise ValueError(error.value.decode("utf-8") if error.value else "scene failure")
            return {kind:[getattr(self._lib,"ii3dscene_"+kind+"_at")(self._handle,i) for i in range(getattr(self._lib,"ii3dscene_"+kind+"_count")(self._handle))] for kind in ("touched","removed")}
        if operation not in _OPERATIONS: raise ValueError("unknown scene operation")
        if len(matrix)!=16: raise ValueError("matrix must have 16 elements")
        _integer(id,64); _integer(parent,64)
        for member in members: _integer(member,64)
        command=_Command(); command.operation=_OPERATIONS[operation]; command.id=id; command.parent=parent
        command.flag=int(group if operation=="insert" else preserve_world)
        command.matrix[:]=matrix; command.geometry=_encode(geometry); command.height=height
        if bounds is not None:
            if len(bounds)!=2 or len(bounds[0])!=3 or len(bounds[1])!=3: raise ValueError("bounds must contain two 3-vectors")
            command.has_bounds=1; command.minimum[:]=bounds[0]; command.maximum[:]=bounds[1]
        ids=(C.c_uint64*len(members))(*members); command.ids=ids; command.id_count=len(members)
        keep=[]; ts=(_Target*len(targets))()
        for i,t in enumerate(targets):
            _integer(t["object"],64); _integer(t.get("material_slot",0),32); _integer(t.get("uv_set",0),32)
            geo=_encode(t["geometry"]); surface=_encode(t["surface"]); keep.extend((geo,surface))
            ts[i]=_Target(t["object"],geo,surface,t.get("material_slot",0),t.get("uv_set",0))
        command.targets=ts; command.target_count=len(targets)
        error=C.c_char_p()
        if not self._lib.ii3dscene_apply(self._handle,C.byref(command),C.byref(error)):
            raise ValueError(error.value.decode("utf-8") if error.value else "scene failure")
        return {kind:[getattr(self._lib,"ii3dscene_"+kind+"_at")(self._handle,i) for i in range(getattr(self._lib,"ii3dscene_"+kind+"_count")(self._handle))] for kind in ("touched","removed")}

