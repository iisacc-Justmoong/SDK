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
class _Paintability(C.Structure):
    """Explicit orientation and UV sampling bounds for a paintable mask."""
    _fields_=[("minimum_angle_degrees",C.c_double),("maximum_angle_degrees",C.c_double),
              ("minimum_texels_per_pixel",C.c_double),("maximum_texels_per_pixel",C.c_double),
              ("default_texture_width",C.c_uint32),("default_texture_height",C.c_uint32)]

class _Vec2(C.Structure):
    """Finite, repeating texture coordinate with a top-left origin."""
    _fields_=[("u",C.c_double),("v",C.c_double)]
class _TriangleV2(C.Structure):
    """Triangle with one texture coordinate per vertex."""
    _fields_=[("a",_Vec),("b",_Vec),("c",_Vec),("material",C.c_uint32),("uv",_Vec2*3)]
class _MaterialV2(C.Structure):
    """Linear base color and an optional texture index."""
    _fields_=[("color",_Color),("has_texture",C.c_uint32),("texture",C.c_uint32)]
class _TextureV2(C.Structure):
    """Borrowed linear RGBA color array, valid for one call."""
    _fields_=[("width",C.c_uint32),("height",C.c_uint32),("pixels",C.POINTER(_Color)),("pixel_count",C.c_size_t)]
class _SnapshotV2(C.Structure):
    """Independent borrowed arrays for the versioned textured C interface."""
    _fields_=[("position",_Vec),("target",_Vec),("up",_Vec),("fov",C.c_double),("near_plane",C.c_double),
              ("far_plane",C.c_double),("triangles",C.POINTER(_TriangleV2)),("triangle_count",C.c_size_t),
              ("materials",C.POINTER(_MaterialV2)),("material_count",C.c_size_t),
              ("textures",C.POINTER(_TextureV2)),("texture_count",C.c_size_t),
              ("lights",C.POINTER(_Light)),("light_count",C.c_size_t),("ambient",C.c_double),("background",_Color)]
class _MaterialV3(C.Structure):
    """Linear material with explicit sidedness and alpha treatment."""
    _fields_=[("color",_Color),("has_texture",C.c_uint32),("texture",C.c_uint32),
              ("double_sided",C.c_uint32),("alpha_mode",C.c_uint32),("alpha_cutoff",C.c_double)]
class _SnapshotV3(C.Structure):
    """Borrowed material policies and scene arrays for one render."""
    _fields_=[("position",_Vec),("target",_Vec),("up",_Vec),("fov",C.c_double),("near_plane",C.c_double),
              ("far_plane",C.c_double),("triangles",C.POINTER(_TriangleV2)),("triangle_count",C.c_size_t),
              ("materials",C.POINTER(_MaterialV3)),("material_count",C.c_size_t),
              ("textures",C.POINTER(_TextureV2)),("texture_count",C.c_size_t),
              ("lights",C.POINTER(_Light)),("light_count",C.c_size_t),("ambient",C.c_double),("background",_Color)]
class _TriangleV4(C.Structure):
    """Editable UV and optional world-space smooth normals for one triangle."""
    _fields_=[("a",_Vec),("b",_Vec),("c",_Vec),("material",C.c_uint32),("uv",_Vec2*3),
              ("has_uv",C.c_uint32),("paintable",C.c_uint32),("has_vertex_normals",C.c_uint32),
              ("normals",_Vec*3)]
class _SnapshotV4(C.Structure):
    """Borrowed triangle paint policies and material arrays for one call."""
    _fields_=[("position",_Vec),("target",_Vec),("up",_Vec),("fov",C.c_double),("near_plane",C.c_double),
              ("far_plane",C.c_double),("triangles",C.POINTER(_TriangleV4)),("triangle_count",C.c_size_t),
              ("materials",C.POINTER(_MaterialV3)),("material_count",C.c_size_t),
              ("textures",C.POINTER(_TextureV2)),("texture_count",C.c_size_t),
              ("lights",C.POINTER(_Light)),("light_count",C.c_size_t),("ambient",C.c_double),("background",_Color)]
class _MaterialV5(C.Structure):
    """Surface policy and independently indexed auxiliary texture maps."""
    _fields_=[("color",_Color),("has_texture",C.c_uint32),("texture",C.c_uint32),
              ("double_sided",C.c_uint32),("alpha_mode",C.c_uint32),("alpha_cutoff",C.c_double),
              ("auxiliary_mask",C.c_uint32),("auxiliary_textures",C.c_uint32*8),("roughness",C.c_double)]
class _SurfaceMapPolicy(C.Structure):
    """Explicit world-space height and specular response parameters."""
    _fields_=[("bump_scale",C.c_double),("depth_scale",C.c_double),("specular_scale",C.c_double),
              ("minimum_exponent",C.c_double),("maximum_exponent",C.c_double),("reflection_scale",C.c_double)]
class _SnapshotV5(C.Structure):
    """Versioned snapshot with editable geometry and material-map inputs."""
    _fields_=[("position",_Vec),("target",_Vec),("up",_Vec),("fov",C.c_double),("near_plane",C.c_double),
              ("far_plane",C.c_double),("triangles",C.POINTER(_TriangleV4)),("triangle_count",C.c_size_t),
              ("materials",C.POINTER(_MaterialV5)),("material_count",C.c_size_t),
              ("textures",C.POINTER(_TextureV2)),("texture_count",C.c_size_t),
              ("lights",C.POINTER(_Light)),("light_count",C.c_size_t),("ambient",C.c_double),("background",_Color),
              ("surface_maps",_SurfaceMapPolicy)]
class _ProjectionSample(C.Structure):
    """One owned projected screen sample with its material and unwrapped UV."""
    _fields_=[("x",C.c_uint32),("y",C.c_uint32),("triangle",C.c_size_t),("material",C.c_uint32),
              ("uv",_Vec2),("uv_dx",_Vec2),("uv_dy",_Vec2),("coverage",C.c_double)]
class _PaintTarget(C.Structure):
    """Optional material-to-texture mapping for one synchronous stroke."""
    _fields_=[("enabled",C.c_uint32),("texture",C.c_uint32)]
class _TextureSize(C.Structure):
    """Dimensions of one selected target map, in render material order."""
    _fields_=[("width",C.c_uint32),("height",C.c_uint32)]
class _PaintTexture(C.Structure):
    """Borrowed immutable pixels and distinct caller-owned output storage."""
    _fields_=[("width",C.c_uint32),("height",C.c_uint32),("pixels",C.POINTER(_Color)),
              ("pixel_count",C.c_size_t),("output",C.POINTER(_Color)),("output_count",C.c_size_t)]

def render(library_path, snapshot, *, width, height, samples=1, max_work=100000000):
    """Render one immutable mapping; raise ValueError on invalid input or work limit.

    Triangle entries have a/b/c three-vectors and a material index; materials
    are RGBA tuples, lights have direction and intensity. The returned bytes
    have no native lifetime. library_path is always supplied by the caller.
    """
    if not (0<width<=0xffffffff and 0<height<=0xffffffff and samples in (1,4) and 0<max_work<=0xffffffffffffffff):
        raise ValueError("invalid dimensions, samples or work limit")
    triangles=snapshot.get("triangles",()); materials=snapshot.get("materials",()); lights=snapshot.get("lights",())
    if len(materials)>max_work or len(triangles)+len(lights)>max_work or width*height*samples>max_work: raise ValueError("render exceeds work limit")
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

def render_textured(library_path, snapshot, *, width, height, samples=1, max_work=100000000,
                    _paintability=None, _projection=None):
    """Render owned texture and scene values with bounded alpha compositing.

    Each texture has width, height and top-to-bottom linear RGBA tuples.
    Materials have ``color``, optional ``texture``, ``double_sided``,
    ``alpha_mode`` (blend, opaque or mask) and ``alpha_cutoff``; triangles have
    three ``uv`` pairs in vertex order. All arrays are copied for this call.
    The returned linear, straight-alpha RGBA8 bytes own no native resources.
    """
    if not (0<width<=0xffffffff and 0<height<=0xffffffff and samples in (1,4) and 0<max_work<=0xffffffffffffffff):
        raise ValueError("invalid dimensions, samples or work limit")
    triangles=snapshot.get("triangles",());materials=snapshot.get("materials",());lights=snapshot.get("lights",())
    textures=snapshot.get("textures",())
    if _projection is not None:
        mask,maximum_samples,target_sizes=_projection
        if not _paintability or not isinstance(mask,(bytes,bytearray)) or len(mask)!=width*height or \
           isinstance(maximum_samples,bool) or not isinstance(maximum_samples,int) or not 0<maximum_samples<=max_work:
            raise ValueError("invalid projection mask or sample limit")
        rays=sum(value!=0 for value in mask)
        if width*height+rays*samples>max_work:
            raise ValueError("projection exceeds work limit")
    elif width*height*samples>max_work:
        raise ValueError("render exceeds work limit")
    if len(materials)>max_work or len(triangles)+len(lights)>max_work or len(textures)>max_work:
        raise ValueError("scene exceeds work limit")
    arrays=[];texture_values=[];total=0
    for t in textures:
        w,h=t["width"],t["height"];values=t["pixels"]
        if not (isinstance(w,int) and isinstance(h,int) and 0<w<=0xffffffff and 0<h<=0xffffffff and len(values)==w*h):
            raise ValueError("invalid texture dimensions")
        total+=len(values)
        if total>max_work: raise ValueError("texture work limit exceeded")
        array=(_Color*len(values))(*(_Color(*p) for p in values));arrays.append(array)
        texture_values.append(_TextureV2(w,h,array,len(array)))
    tex=(_TextureV2*len(texture_values))(*texture_values)
    material_values=[];use_v5="surface_maps" in snapshot or any("auxiliary_textures" in m for m in materials)
    auxiliary_names=("bump","specular_color","opacity","shininess","self_illumination","reflectivity","roughness","depth")
    for m in materials:
        sided=m.get("double_sided",True);mode=m.get("alpha_mode","blend")
        if not isinstance(sided,bool) or mode not in ("blend","opaque","mask"):
            raise ValueError("invalid material surface policy")
        common=(_Color(*m["color"]),int(m.get("texture") is not None),m.get("texture") or 0,
                int(sided),{"blend":0,"opaque":1,"mask":2}[mode],m.get("alpha_cutoff",0.5))
        if use_v5:
            extra=m.get("auxiliary_textures",{})
            if not isinstance(extra,dict) or any(name not in auxiliary_names for name in extra):
                raise ValueError("invalid auxiliary texture slots")
            indices=[0]*8;bits=0
            for index,name in enumerate(auxiliary_names):
                value=extra.get(name)
                if value is None: continue
                if isinstance(value,bool) or not isinstance(value,int) or not 0<=value<len(textures):
                    raise ValueError("invalid auxiliary texture index")
                indices[index]=value;bits|=1<<index
            material_values.append(_MaterialV5(*common,bits,(C.c_uint32*8)(*indices),m.get("roughness",0.5)))
        else: material_values.append(_MaterialV3(*common))
    material_type=_MaterialV5 if use_v5 else _MaterialV3
    ms=(material_type*len(material_values))(*material_values)
    if _paintability or use_v5:
        values=[]
        for t in triangles:
            has_uv=t.get("has_uv", "uv" in t);paintable=t.get("paintable",True);normals=t.get("normals")
            if not isinstance(has_uv,bool) or not isinstance(paintable,bool):
                raise ValueError("triangle UV and paintable flags must be boolean")
            if normals is not None and len(normals)!=3:
                raise ValueError("triangle normals must contain three vectors")
            values.append(_TriangleV4(_Vec(*t["a"]),_Vec(*t["b"]),_Vec(*t["c"]),t["material"],
                (_Vec2*3)(*(_Vec2(*uv) for uv in t.get("uv",((0,0),(0,0),(0,0))))),
                int(has_uv),int(paintable),int(normals is not None),
                (_Vec*3)(*(_Vec(*n) for n in (normals if normals is not None else ((0,0,0),)*3)))))
        ts=(_TriangleV4*len(values))(*values)
    else:
        ts=(_TriangleV2*len(triangles))(*(_TriangleV2(_Vec(*t["a"]),_Vec(*t["b"]),_Vec(*t["c"]),t["material"],
                         (_Vec2*3)(*(_Vec2(*uv) for uv in t.get("uv",((0,0),(0,0),(0,0)))))) for t in triangles))
    ls=(_Light*len(lights))(*(_Light(_Vec(*l["direction"]),l["intensity"]) for l in lights));camera=snapshot.get("camera",{})
    snapshot_type=_SnapshotV5 if use_v5 else _SnapshotV4 if _paintability else _SnapshotV3
    snapshot_values=(_Vec(*camera.get("position",(0,0,3))),_Vec(*camera.get("target",(0,0,0))),
        _Vec(*camera.get("up",(0,1,0))),camera.get("fov",45),camera.get("near_plane",0.01),camera.get("far_plane",1000),
        ts,len(ts),ms,len(ms),tex,len(tex),ls,len(ls),snapshot.get("ambient",0),_Color(*snapshot.get("background",(0,0,0,1))))
    if use_v5:
        policy=snapshot.get("surface_maps",{})
        if not isinstance(policy,dict): raise ValueError("invalid surface-map policy")
        snapshot_values+=(_SurfaceMapPolicy(policy.get("bump_scale",0),policy.get("depth_scale",0),policy.get("specular_scale",0),
            policy.get("minimum_exponent",1),policy.get("maximum_exponent",1),policy.get("reflection_scale",0)),)
    s=snapshot_type(*snapshot_values)
    options=_Options(width,height,samples,max_work);error=C.create_string_buffer(1024)
    lib=C.CDLL(str(library_path))
    if _projection is not None:
        mask,maximum_samples,target_sizes=_projection
        mask_array=(C.c_uint8*len(mask)).from_buffer_copy(mask)
        output=(_ProjectionSample*maximum_samples)();written=C.c_size_t()
        if use_v5:
            if target_sizes is not None and (len(target_sizes)!=len(materials) or any(len(v)!=2 or any(isinstance(n,bool) or not isinstance(n,int) or not 0<n<=0xffffffff for n in v) for v in target_sizes)):
                raise ValueError("invalid paint target dimensions")
            sizes=(_TextureSize*len(target_sizes))(*(_TextureSize(*v) for v in target_sizes)) if target_sizes is not None else None
            call=lib.ii3drender_project_targets_v5
            call.argtypes=[C.POINTER(_SnapshotV5),C.POINTER(_Options),C.POINTER(_Paintability),C.POINTER(_TextureSize),C.c_size_t,
                C.POINTER(C.c_uint8),C.c_size_t,C.POINTER(_ProjectionSample),C.c_size_t,C.POINTER(C.c_size_t),C.c_char_p,C.c_size_t]
            call.restype=C.c_int
            ok=call(C.byref(s),C.byref(options),C.byref(_paintability),sizes,0 if sizes is None else len(sizes),mask_array,
                    len(mask_array),output,len(output),C.byref(written),error,len(error))
        elif target_sizes is None:
            call=lib.ii3drender_project_v4
            call.argtypes=[C.POINTER(_SnapshotV4),C.POINTER(_Options),C.POINTER(_Paintability),
                C.POINTER(C.c_uint8),C.c_size_t,C.POINTER(_ProjectionSample),C.c_size_t,C.POINTER(C.c_size_t),C.c_char_p,C.c_size_t]
            call.restype=C.c_int
            ok=call(C.byref(s),C.byref(options),C.byref(_paintability),mask_array,len(mask_array),output,len(output),C.byref(written),error,len(error))
        else:
            if len(target_sizes)!=len(materials) or any(len(v)!=2 or any(isinstance(n,bool) or not isinstance(n,int) or not 0<n<=0xffffffff for n in v) for v in target_sizes):
                raise ValueError("invalid paint target dimensions")
            sizes=(_TextureSize*len(target_sizes))(*(_TextureSize(*v) for v in target_sizes))
            call=lib.ii3drender_project_targets_v4
            call.argtypes=[C.POINTER(_SnapshotV4),C.POINTER(_Options),C.POINTER(_Paintability),C.POINTER(_TextureSize),C.c_size_t,
                C.POINTER(C.c_uint8),C.c_size_t,C.POINTER(_ProjectionSample),C.c_size_t,C.POINTER(C.c_size_t),C.c_char_p,C.c_size_t]
            call.restype=C.c_int
            ok=call(C.byref(s),C.byref(options),C.byref(_paintability),sizes,len(sizes),mask_array,len(mask_array),
                    output,len(output),C.byref(written),error,len(error))
    elif _paintability:
        output=(C.c_uint8*(width*height))()
        call=lib.ii3drender_paintable_v5 if use_v5 else lib.ii3drender_paintable_v4
        call.argtypes=[C.POINTER(snapshot_type),C.POINTER(_Options),C.POINTER(_Paintability),C.POINTER(C.c_uint8),C.c_size_t,C.c_char_p,C.c_size_t];call.restype=C.c_int
        ok=call(C.byref(s),C.byref(options),C.byref(_paintability),output,len(output),error,len(error))
    else:
        output=(C.c_uint8*(width*height*4))()
        call=lib.ii3drender_render_v5 if use_v5 else lib.ii3drender_render_v3
        call.argtypes=[C.POINTER(snapshot_type),C.POINTER(_Options),C.POINTER(C.c_uint8),C.c_size_t,C.c_char_p,C.c_size_t];call.restype=C.c_int
        ok=call(C.byref(s),C.byref(options),output,len(output),error,len(error))
    if not ok: raise ValueError(error.value.decode("utf-8"))
    if _projection is not None:
        return [{"x":p.x,"y":p.y,"triangle":p.triangle,"material":p.material,
                 "uv":(p.uv.u,p.uv.v),"uv_dx":(p.uv_dx.u,p.uv_dx.v),
                 "uv_dy":(p.uv_dy.u,p.uv_dy.v),"coverage":p.coverage} for p in output[:written.value]]
    return bytes(output)

def paintable_coverage(library_path, snapshot, *, width, height, minimum_angle, maximum_angle,
                       minimum_texels_per_pixel, maximum_texels_per_pixel, default_texture_width,
                       default_texture_height, samples=1, max_work=100000000):
    """Return alpha for visible paint targets, optionally using vertex normals.

    Triangle mappings accept ``normals`` (three world-space vectors),
    ``has_uv`` and ``paintable``. All scene values are copied for this call.
    """
    if any(isinstance(v,bool) or not isinstance(v,int) or not 0<v<=0xffffffff
           for v in (default_texture_width,default_texture_height)):
        raise ValueError("default texture dimensions must be positive 32-bit integers")
    policy=_Paintability(minimum_angle,maximum_angle,minimum_texels_per_pixel,maximum_texels_per_pixel,
                         default_texture_width,default_texture_height)
    return render_textured(library_path,snapshot,width=width,height=height,samples=samples,max_work=max_work,_paintability=policy)

def project_paint(library_path, snapshot, mask, *, width, height, minimum_angle, maximum_angle,
                  minimum_texels_per_pixel, maximum_texels_per_pixel, default_texture_width,
                  default_texture_height, maximum_samples, samples=1, max_work=100000000,target_texture_dimensions=None):
    """Project a screen-space alpha mask to visible UVs without mutating textures.

    The caller supplies the shared library, all scene values, mask, density and
    work limits. Each returned value owns its coordinates and coverage weight.
    """
    if any(isinstance(v,bool) or not isinstance(v,int) or not 0<v<=0xffffffff
           for v in (default_texture_width,default_texture_height)):
        raise ValueError("default texture dimensions must be positive 32-bit integers")
    policy=_Paintability(minimum_angle,maximum_angle,minimum_texels_per_pixel,maximum_texels_per_pixel,
                         default_texture_width,default_texture_height)
    return render_textured(library_path,snapshot,width=width,height=height,samples=samples,max_work=max_work,
                           _paintability=policy,_projection=(mask,maximum_samples,target_texture_dimensions))

def paint_textures(library_path, projection, brush, textures, material_textures, *, width, height,
                   maximum_touched_pixels, max_work=100000000, erase=False):
    """Deposit projected samples into owned copies of linear RGBA textures.

    ``projection`` has the shape returned by :func:`project_paint`; ``brush``
    contains width*height linear RGBA tuples and its alpha was already folded
    into each sample's coverage. ``material_textures`` contains texture indices
    or None. Return (textures, changed); no input or native storage is retained.
    """
    whole=lambda value,limit: isinstance(value,int) and not isinstance(value,bool) and 0<=value<=limit
    if not all(whole(v,0xffffffff) and v for v in (width,height)) or not whole(max_work,0xffffffffffffffff) or not max_work or \
       not whole(maximum_touched_pixels,0xffffffffffffffff) or not maximum_touched_pixels or not isinstance(erase,bool):
        raise ValueError("invalid texture paint dimensions or limits")
    if len(brush)!=width*height or len(brush)>max_work or len(projection)>max_work or \
       len(textures)>max_work or len(material_textures)>max_work:
        raise ValueError("texture paint input exceeds its work limit")
    source=(_Color*len(brush))(*(_Color(*p) for p in brush))
    inputs=[];outputs=[];entries=[];total=0
    for texture in textures:
        w,h=texture["width"],texture["height"];values=texture["pixels"]
        if not all(whole(v,0xffffffff) and v for v in (w,h)) or len(values)!=w*h:
            raise ValueError("invalid paint texture dimensions")
        total+=len(values)
        if total>max_work: raise ValueError("paint textures exceed work limit")
        original=(_Color*len(values))(*(_Color(*p) for p in values));out=(_Color*len(values))()
        inputs.append(original);outputs.append(out);entries.append(_PaintTexture(w,h,original,len(original),out,len(out)))
    native_textures=(_PaintTexture*len(entries))(*entries)
    target_values=[]
    for target in material_textures:
        if target is not None and (not whole(target,0xffffffff) or target>=len(entries)):
            raise ValueError("invalid material paint target")
        target_values.append(_PaintTarget(int(target is not None),target or 0))
    native_targets=(_PaintTarget*len(target_values))(*target_values)
    values=[]
    for sample in projection:
        if not whole(sample["x"],0xffffffff) or not whole(sample["y"],0xffffffff) or \
           not whole(sample["material"],0xffffffff) or not whole(sample["triangle"],C.c_size_t(-1).value):
            raise ValueError("invalid projected sample identity")
        values.append(_ProjectionSample(sample["x"],sample["y"],sample["triangle"],sample["material"],
            _Vec2(*sample["uv"]),_Vec2(*sample["uv_dx"]),_Vec2(*sample["uv_dy"]),sample["coverage"]))
    hits=(_ProjectionSample*len(values))(*values);changed=C.c_uint32();error=C.create_string_buffer(1024)
    lib=C.CDLL(str(library_path));call=lib.ii3drender_paint_textures
    call.argtypes=[C.c_uint32,C.c_uint32,C.POINTER(_Color),C.c_size_t,C.POINTER(_PaintTexture),C.c_size_t,
        C.POINTER(_PaintTarget),C.c_size_t,C.POINTER(_ProjectionSample),C.c_size_t,C.c_uint32,C.c_size_t,
        C.c_uint64,C.POINTER(C.c_uint32),C.c_char_p,C.c_size_t]
    call.restype=C.c_int
    if not call(width,height,source,len(source),native_textures,len(entries),native_targets,len(target_values),
                hits,len(values),int(erase),maximum_touched_pixels,max_work,C.byref(changed),error,len(error)):
        raise ValueError(error.value.decode("utf-8"))
    return ([{"width":texture["width"],"height":texture["height"],
              "pixels":[(p.r,p.g,p.b,p.a) for p in output]}
             for texture,output in zip(textures,outputs)],bool(changed.value))
