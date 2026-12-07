import sys
sys.path.insert(0,sys.argv[2])
from ii3dprinting import prepare, validate_delivery, PreparationError
v=[(0,0,0),(1,0,0),(0,1,0),(0,0,1)]
t=[(0,2,1),(0,1,3),(0,3,2),(1,2,3)]
a=prepare(sys.argv[1],v,t,unit="in",device_mm=(30,30,30))
assert abs(a["maximum_mm"][0]-25.4)<1e-9 and a["triangles"]==t
try:
    prepare(sys.argv[1],v,t[:-1],unit="mm",device_mm=(30,30,30))
    raise AssertionError("open mesh accepted")
except PreparationError as e:
    assert e.code==4 and "open" in str(e)

outer=[(0,0,0),(10,0,0),(0,10,0),(0,0,10)]
inner=[(1,1,1),(2,1,1),(1,2,1),(1,1,2)]
cavity=t+[(a+4,c+4,b+4) for a,b,c in t]
prepared=prepare(sys.argv[1],outer+inner,cavity,unit="mm",device_mm=(30,30,30))
assert prepared["triangles"]==cavity
try:
    prepare(sys.argv[1],outer+inner,cavity,unit="mm",device_mm=(30,30,30),max_shell_tests=1)
    raise AssertionError("shell containment budget was ignored")
except PreparationError as e:
    assert e.code==2

files=[dict(path="part.stl",content_type="model/stl",data=b"123")]
assert validate_delivery(sys.argv[1],destination="printer",main_file="part.stl",unit="m",up_axis="y",files=files)==dict(file_count=1,byte_count=3)
try:
    validate_delivery(sys.argv[1],destination="printer",main_file="../escape",unit="m",up_axis="y",files=files)
    raise AssertionError("unsafe delivery path accepted")
except PreparationError:
    pass
