import sys
sys.path.insert(0,sys.argv[2])
from ii3drender import render
scene=dict(ambient=1,background=(0,0,1,1),materials=[(1,0,0,1)],triangles=[dict(a=(-2,-2,0),b=(2,-2,0),c=(0,2,0),material=0)])
image=render(sys.argv[1],scene,width=5,height=5)
assert image[48:52]==bytes((255,0,0,255)) and image[0:4]==bytes((0,0,255,255))
try:
    render(sys.argv[1],scene,width=5,height=5,max_work=1)
    raise AssertionError("work limit ignored")
except ValueError:
    pass
