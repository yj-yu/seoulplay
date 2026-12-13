"""Build the articulated courier and rain suit with Blender 4.3."""
import bpy, math
from math import sin,cos,pi
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
colors=dict(shell='f36a19', panel='f1e1c6', boots='18191f', pants='202631',joint='10131a',sole='777b80',rim='444852',silver='c6cfd5',visor='233f57',tape='cfff50',bag='282931')
mats={}
for k,c in colors.items():
 m=bpy.data.materials.new(k); m.diffuse_color=[(int(c[i:i+2],16)/255)**2.2 for i in range(0,6,2)]+[1]
 m.metallic=.82 if k in ['visor','silver','rim'] else .04
 m.roughness=.09 if k=='visor' else .32 if k in ['boots','silver','rim'] else .76
 mats[k]=m
def obj(name,p,parent=None):
 o=bpy.data.objects.new(name,None);bpy.context.collection.objects.link(o);o.location=(p[0],-p[2],p[1]);o.parent=parent
 return o
V=[];F=[];M=[]
def loft(col,rows,pleat=0,n=24):
 start=len(V)
 for i,row in enumerate(rows):
  h,w,d,*v=row
  x,z=(v+[0,0])[:2]
  for j in range(n):
   a=2*pi*j/n
   t=1+pleat*(sin(a*5+i*.83)+.3*sin(a*9-i))*.023
   V.append((x+w*cos(a)*t,-z+d*sin(a)*t,h+pleat*.009*sin(a*3+i**1.3)))
   if i:
    a0=start+(i-1)*n+j; b0=start+(i-1)*n+(j+1)%n
    F.append((a0,b0,b0+n,a0+n));M.append(col if type(col)==str else col[i-1])
 F.extend([tuple(reversed(range(start,start+n))),tuple(range(len(V)-n,len(V)))])
 M.extend([col if type(col)==str else col[0],col if type(col)==str else col[-1]])
def oval(col,x,h,z,w,r,d):
 loft(col,[(h+r*sin(a*pi/16),w*cos(a*pi/16),d*cos(a*pi/16),x,z) for a in range(-8,9)])
def panel(col,x,h,z,w,r,d,rot=0):
 # rounded rectangular horizontal cross section
 start=len(V)
 for i,k in enumerate([.88,1,1,.88]):
  for j in range(24):
   a=2*pi*j/24; f=lambda x:math.copysign(abs(x)**.32,x)
   X=w*f(cos(a))*k; H=r*[-1,-.85,.85,1][i]
   V.append((x+X*cos(rot)-H*sin(rot),-z+d*k*f(sin(a)),h+H*cos(rot)+X*sin(rot)))
   if i:
    l=start+(i-1)*24+j;b=start+(i-1)*24+(j+1)%24
    F.append((l,b,b+24,l+24));M.append(col)
 F.extend([tuple(range(start+23,start-1,-1)),tuple(range(start+72,start+96))]);M.extend([col,col])
def finish(name,p,parent=None):
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(V,[],F)
 o=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(o);o.location=(p[0],-p[2],p[1]);o.parent=parent
 for m in dict.fromkeys(M):mesh.materials.append(mats[m])
 for poly,k in zip(mesh.polygons,M):poly.material_index=mesh.materials.find(k);poly.use_smooth=True
 V.clear();F.clear();M.clear()
 return o
hips=obj('Pelvis',(0,.95,0))
oval('pants',0,-.024,.018,.174,.126,.131)
loft('joint',[(-.01,.172,.139),(.056,.169,.137)])
loft('shell',[(.013,.163,.129),(.05,.186,.15),(.071,.181,.141),(.094,.19,.147),(.115,.172,.143),(.16,.18,.144),(.215,.19,.144),(.27,.197,.154),(.36,.216,.16),(.395,.214,.15),(.445,.192,.123),(.482,.111,.103)],1)
loft('joint',[(.44,.10,.104),(.58,.075,.08)])
loft('panel',[(.435,.17,.13),(.474,.15,.12),(.513,.119,.118)])
panel('joint',0,.226,-.151,.009,.196,.01)
for s in [-1,1]:
 panel('boots',s*.116,.32,-.123,.026,.16,.019,-s*.25)
 panel('boots',s*.119,.32,.118,.032,.16,.025,s*.21)
 panel('rim',s*.117,.30,-.15,.031,.022,.012)
panel('joint',0,.235,.175,.151,.211,.064)
panel('bag',0,.25,.215,.144,.18,.058)
panel('boots',0,.129,.249,.132,.064,.04)
panel('rim',0,.207,.273,.13,.005,.005)
for s in [-1,1]:
 panel('joint',.103*s,.261,.276,.012,.149,.006)
 panel('silver',.103*s,.241,.284,.014,.018,.009)
 panel('tape',s*.03,.302,.277,.014,.046,.005,-.43)
 panel('panel',0,.097,.292,.099,.004,.003)
body=finish('Jacket',(0,0,0),hips)
oval('boots',0,.065,-.008,.136,.154,.154)
loft('panel',[(-.015,.122,.144,0,-.023),(.03,.137,.166,0,-.016),(.092,.141,.164,0,-.017),(.139,.123,.138),(.18,.086,.106),(.201,.051,.062),(.209,.001,.001)])
oval('visor',0,.069,-.075,.144,.084,.133)
loft('boots',[(-.065,.109,.149,0,-.045),(-.06,.125,.165,0,-.043),(-.004,.136,.178,0,-.036),(.017,.132,.178,0,-.036)])
for s in [-1,1]:
 oval('rim',s*.139,.066,-.022,.014,.035,.035)
 oval('joint',s*.149,.066,-.022,.011,.023,.023)
panel('joint',0,.05,.143,.059,.02,.006)
panel('tape',0,.05,.149,.041,.005,.003)
finish('Helmet',(0,.551,-.023),body)
for s,d in [(-1,'L'),(1,'R')]:
 x=.022*s
 loft(['joint','shell','shell','panel','panel','shell','shell','shell','shell'],[(-.325,.061,.061,x),(-.287,.069,.071,x),(-.26,.064,.063,x),(-.201,.076,.078,x),(-.18,.078,.079,x),(-.126,.079,.085,x),(-.09,.084,.088,x),(-.046,.086,.094,x),(.02,.071,.077),(.045,.035,.043)],.65)
 arm=finish('Arm'+d,(s*.209,.377,0),body)
 loft('shell',[(-.254,.043,.045),(-.216,.054,.055),(-.202,.049,.05),(-.18,.057,.064),(-.125,.07,.072),(-.09,.063,.062),(-.062,.07,.068),(0,.063,.063),(.039,.05,.054)],.7)
 loft('joint',[(-.27,.047,.046),(-.22,.051,.051)])
 oval('boots',0,-.316,0,.043,.088,.051)
 oval('joint',-s*.031,-.296,-.036,.019,.052,.021)
 finish('Glove'+d,(x,-.295,0),arm)
 loft('pants',[(-.458,.067,.068),(-.413,.073,.084),(-.38,.082,.088),(-.35,.077,.084),(-.27,.093,.093),(-.19,.095,.102),(-.09,.1,.123),(0,.092,.106),(.04,.071,.083)],.68)
 panel('bag',s*.083,-.226,.004,.03,.092,.08)
 panel('boots',s*.109,-.167,.004,.01,.025,.081)
 leg=finish('Hip'+d,(s*.095,0,0),hips)
 loft('pants',[(-.376,.054,.058),(-.335,.061,.065),(-.30,.054,.061),(-.28,.067,.071),(-.244,.059,.069),(-.214,.071,.079),(-.128,.083,.091,0,.016),(-.072,.073,.074),(-.044,.077,.089),(-.022,.073,.078),(.04,.066,.078)],.75)
 shin=finish('Knee'+d,(0,-.428,0),leg)
 panel('joint',0,-.069,-.053,.067,.027,.143)
 panel('panel',0,-.058,-.053,.068,.018,.143)
 panel('boots',0,-.02,-.054,.067,.053,.138)
 panel('rim',0,.004,.008,.068,.078,.073)
 for i in range(4):panel('sole',0,.036+i*.008,-.117+i*.016,.039,.005,.005)
 finish('Boot'+d,(0,-.422,0),shin)
bpy.ops.export_scene.gltf(filepath=bpy.path.abspath('//')+'courier.glb' if bpy.data.filepath else __import__('os').path.abspath('assets/courier.glb'),export_format='GLB',export_yup=True)
