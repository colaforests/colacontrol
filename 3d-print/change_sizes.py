# ColaControl printed parts. Change the numbers at the top to fit your parts, then run again.
import numpy as np, trimesh, sys, os
from manifold3d import Manifold as M
OUT=sys.argv[1]; os.makedirs(OUT,exist_ok=True)
W,H,D,T=130,90,42,2.6          # station box: outside width, height, depth, wall
WIN_W,WIN_H=60,46              # screen window
POLE=19.5                      # tent pole diameter plus a little room: MEASURE YOURS
box=lambda x,y,z,X,Y,Z:M.cube([x,y,z]).translate([X,Y,Z])
cyl=lambda h,r,X,Y,Z:M.cylinder(h,r,r,64).translate([X,Y,Z])
def save(m,n):
    q=m.to_mesh(); t=trimesh.Trimesh(np.array(q.vert_properties)[:,:3],np.array(q.tri_verts))
    t.export(f'{OUT}/{n}.stl'); print(n,'watertight',t.is_watertight,'size mm',t.extents.round(1),'pieces',len(m.decompose()))
b=box(W,H,D,0,0,0)-box(W-2*T,H-2*T,D,T,T,T)
for x in(8,W-8):
    for y in(8,H-8): b+=cyl(D-T-3,4.2,x,y,T-.1)-cyl(D,1.35,x,y,T+4)
for i in range(6): b-=box(3,40,T+2,W/2-27+i*10,H/2-20,-1)     # vents in the back
for x in(24,46,68,90): b-=M.cylinder(T*3,4,4,48).rotate([90,0,0]).translate([x,T*2,D/2])  # cable holes, bottom edge
b-=box(T*3,12,9,-T,H/2-6,T+6)                                  # USB slot, left side
save(b,'station_box')
l=box(W,H,T,0,0,0)+(box(W-2*T-.6,H-2*T-.6,2,T+.3,T+.3,T-.01)-box(W-4*T,H-4*T,4,2*T,2*T,T-1))
for x in(8,W-8):
    for y in(8,H-8): l-=cyl(9,7,x,y,T); l-=cyl(20,1.7,x,y,-5)
l-=box(WIN_W,WIN_H,20,(W-WIN_W)/2-12,(H-WIN_H)/2,-5)
l-=cyl(20,6.2,W-20,H/2,-5)                                     # button hole
save(l,'station_lid')
c=(cyl(16,POLE/2+3.2,0,0,0)+box(9,30,16,POLE/2,-15,0))-cyl(20,POLE/2,0,0,-1)-box(40,POLE*.8,20,-40,-POLE*.4,-1)
for y in(-10,10): c-=M.cylinder(40,1.8,1.8,32).rotate([0,90,0]).translate([POLE/2-6,y,8])
save(c,'pole_clip_print_2')
s=None                                                          # airy cover that shades the canopy sensors
for i in range(5):
    r=M.cylinder(3,34,30,96)-cyl(5,22,0,0,-1); r=r.translate([0,0,i*8]); s=r if s is None else s+r
for a in range(3):
    x,y=26*np.cos(a*2.0944),26*np.sin(a*2.0944); s+=cyl(38,2.6,x,y,0)
s+=cyl(2.6,30,0,0,35)-cyl(9,4,0,0,32)
save(s,'canopy_sensor_shade')
