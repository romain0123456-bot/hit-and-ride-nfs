#!/usr/bin/env python3
"""french_cars.py name file.glb
Gives the French cars of the traffic the names src/cars.mm goes by (paint, glass, wheels) and takes out what is not
part of the car. Only the description inside the file changes, the shapes stay as their authors made them."""
import io,json,struct,sys
from PIL import Image,ImageDraw

MATERIALS={'hvan':{'Material_362':'decal'},                                                    # the lettering on its side
           'r4':{'metal':'body','windowsBorder':'trim','lightFrontAlimnium':'alu'},
           'p504':{'metal':'body'},
           'deuche':{'Trasnparent':'glass','Trasnparent_transp.png':'glass_side'}}
DROP={'r4':{'mesh':['Object_5'],'material':['material']}}                                        # the shadow under it, a stray green pane
KEEP={'r208':['Circle.000__0','Cube.004__0','Cube.003__0','Plane.000__0','Sphere.001__0']}       # the file holds two cars
WHEELS={'r205':['FLW_','FRW_','RLW_','RRW_']}

def picture(name,p):
    """two cars whose one picture needs a touch"""
    W,H=p.size; box=lambda a,b,c,d:(int(a*W),int(b*H),int(c*W),int(d*H))
    if name=='r205':                                                    # a palette: the body black -> red, the windscreen white -> dark glass
        for at,k in ((box(.11,.11,1,1),(2.1,.16,.13)),(box(.329,0,.436,.108),(.22,.26,.32))):
            q=p.crop(at); p.paste(Image.merge('RGB',[c.point(lambda v,m=m:min(255,int(v*m))) for c,m in zip(q.split(),k)]),at)
    if name=='r208':
        h,s,v=p.convert('HSV').split(); mask=Image.composite(s.point(lambda x:255 if x>90 else 0),Image.new('L',p.size,0),h.point(lambda x:255 if 18<x<48 else 0))
        p.paste(Image.merge('RGB',[v.point(lambda x,m=m:int(x*m)) for m in (.90,.92,.94)]),(0,0),mask)          # the yellow paint -> silver white
        d=ImageDraw.Draw(p); d.rectangle(box(.545,.406,.598,.612),fill=(232,232,228))                          # no number on the plate
        d.rectangle(box(.447,.885,.604,1),fill=(20,20,22))                                                  # no maker's name
    return p

def repaint(name,g,rest):
    """the binary chunk with the picture of the body redone"""
    bin_=bytearray(rest[8:]); used={g['textures'][t['index']]['source'] for m in g.get('materials',[]) for t in [m.get('pbrMetallicRoughness',{}).get('baseColorTexture')] if t}
    for i in used:
        im=g['images'][i]; v=g['bufferViews'][im['bufferView']]; at=v.get('byteOffset',0); f=io.BytesIO()
        picture(name,Image.open(io.BytesIO(bytes(bin_[at:at+v['byteLength']]))).convert('RGB')).save(f,'JPEG',quality=92); d=f.getvalue()
        while len(bin_)%4: bin_.append(0)
        v['byteOffset']=len(bin_); v['byteLength']=len(d); im['mimeType']='image/jpeg'; bin_+=d
    while len(bin_)%4: bin_.append(0)
    g['buffers'][0]['byteLength']=len(bin_)
    return struct.pack('<I4s',len(bin_),b'BIN\0')+bytes(bin_)

def fix(name,path):
    b=open(path,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; g=json.loads(b[20:20+n]); rest=b[20+n:]
    meshes=g.get('meshes',[]); materials=g.get('materials',[]); drop=DROP.get(name,{})
    names={i:m.get('name','') for i,m in enumerate(meshes)}
    gone={i for i,m in names.items() if m in drop.get('mesh',[]) or (name in KEEP and m not in KEEP[name])}
    for i,m in enumerate(meshes):
        had=m['primitives']; m['primitives']=[p for p in had if 'material' not in p or materials[p['material']].get('name') not in drop.get('material',[])]
        if not m['primitives']: gone.add(i); m['primitives']=had          # a mesh must not be empty, and no node shows it any more
    for node in g.get('nodes',[]):
        k=node.get('mesh')
        if k is None: continue
        if k in gone: del node['mesh']
        elif any(names[k].startswith(w) for w in WHEELS.get(name,[])): node['name']='Wheel_'+names[k]
    for m in materials: m['name']=MATERIALS.get(name,{}).get(m.get('name',''),m.get('name',''))
    if name in ('r205','r208'): rest=repaint(name,g,rest)
    j=json.dumps(g,separators=(',',':')).encode(); j+=b' '*(-len(j)%4)
    open(path,'wb').write(struct.pack('<4sII',b'glTF',2,20+len(j)+len(rest))+struct.pack('<I4s',len(j),b'JSON')+j+rest)

if __name__=='__main__': fix(sys.argv[1],sys.argv[2])
