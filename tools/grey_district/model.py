"""Binary glTF. Share one flat-shaded unit cube across the district."""
import json
import math
import struct

GREY = dict(tower=.42, wall=.29, cover=.24, ledge=.68, landmark=.84, pinch=.19)


def cube():
    points,normals,indices = [],[],[]
    for axis in range(3):
        for sign in (-1,1):
            start = len(points)
            normal = [0,0,0]
            normal[axis] = sign
            for u,v in ((-1,-1),(1,-1),(1,1),(-1,1)):
                p = normal.copy()
                p[(axis+1)%3] = u
                p[(axis+2)%3] = v*sign
                points.append(p)
                normals.append(normal)
            indices.extend(start+i for i in (0,1,2,0,2,3))
    return points,normals,indices


def encode(scene):
    vertices,normals,indices = cube()
    binary = b''.join(struct.pack('<3f',*p) for p in vertices+normals)+bytes(indices)
    kinds = sorted({b['kind'] for b in scene['blocks']})
    materials,meshes,nodes = [],[],[]
    for i,k in enumerate(kinds):
        materials.append(dict(name=k,pbrMetallicRoughness=dict(
            baseColorFactor=[GREY[k]]*3+[1],metallicFactor=0,roughnessFactor=1)))
        meshes.append(dict(primitives=[dict(attributes=dict(POSITION=0,NORMAL=1),indices=2,material=i)]))
    for b in scene['blocks']:
        x,y,z = [v-o for v,o in zip(b['centre'],scene['origin'])]
        a,c,h = b['half']
        angle = math.radians(b['yaw'])/2
        nodes.append(dict(mesh=kinds.index(b['kind']),translation=[x,z,-y],
                          scale=[a,h,c],rotation=[0,math.sin(angle),0,math.cos(angle)]))
    doc = dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=list(range(len(nodes))))],
               nodes=nodes,meshes=meshes,materials=materials,buffers=[dict(byteLength=len(binary))],
               bufferViews=[dict(buffer=0,byteOffset=i*288,byteLength=n,target=target)
                            for i,(n,target) in enumerate([(288,34962),(288,34962),(36,34963)])],
               accessors=[dict(bufferView=0,componentType=5126,count=24,type='VEC3',min=[-1]*3,max=[1]*3),
                          dict(bufferView=1,componentType=5126,count=24,type='VEC3'),
                          dict(bufferView=2,componentType=5121,count=36,type='SCALAR')])
    raw = json.dumps(doc,separators=(',',':'),allow_nan=False).encode()
    raw += b' '*(-len(raw)%4)
    return (struct.pack('<4sIII4s',b'glTF',2,28+len(raw)+len(binary),len(raw),b'JSON')
            +raw+struct.pack('<I4s',len(binary),b'BIN\0')+binary)


def verify(data,scene):
    """Read back chunks, geometry and transforms."""
    magic,version,size,n,tag = struct.unpack_from('<4sIII4s',data)
    if (magic,version,size,tag)!=(b'glTF',2,len(data),b'JSON') or n%4:
        raise ValueError('invalid GLB header')
    doc = json.loads(data[20:20+n])
    binary = data[28+n:]
    if (struct.unpack_from('<I4s',data,20+n)!=(len(binary),b'BIN\0') or
            len(binary)!=doc['buffers'][0]['byteLength'] or doc['asset']['version']!='2.0'):
        raise ValueError('invalid GLB payload')
    for accessor,values in zip(doc['accessors'],cube(),strict=True):
        view = doc['bufferViews'][accessor['bufferView']]
        i = view['byteOffset']
        payload = binary[i:i+view['byteLength']]
        if accessor['type']=='VEC3':
            actual = [list(p) for p in struct.iter_unpack('<3f',payload)]
        else:
            actual = list(payload)
        if actual!=values or len(actual)!=accessor['count']:
            raise ValueError('bad geometry')
    for i,b in zip(doc['scenes'][0]['nodes'],scene['blocks'],strict=True):
        node = doc['nodes'][i]
        prim = doc['meshes'][node['mesh']]['primitives'][0]
        x,z,south = node['translation']
        a,h,c = node['scale']
        yaw = 2*math.degrees(math.atan2(node['rotation'][1],node['rotation'][3]))
        centre = [o+v for o,v in zip(scene['origin'],(x,-south,z))]
        if (math.dist(centre,b['centre'])>1e-6 or math.dist((a,c,h),b['half'])>1e-6
                or min(a,c,h)<=0 or abs(yaw-b['yaw'])>1e-6
                or doc['materials'][prim['material']]['name']!=b['kind']):
            raise ValueError('bad node '+str(i))
    return doc
