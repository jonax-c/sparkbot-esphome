#!/usr/bin/env python3
"""Render the five upstream Lottie vector files to native 240x240 RGB565 RLE.
Build-time optional; the generated header is included, ESPHome doesn't need rlottie.
Usage: pip install rlottie-python==1.3.8 pillow; python tools/render_faces.py
"""
from pathlib import Path
import json
from itertools import groupby
from hashlib import sha256
from collections import defaultdict
from rlottie_python import LottieAnimation
from PIL import Image, ImageDraw

BASE=Path(__file__).resolve().parent.parent
ASSETS=BASE/'assets/lottie'
FACES=['look','ask','think','speak','running']
W=H=240
data=[]; frame_refs=[]; definitions=[]; offsets=[]; frames_by_digest={}
previews=[]
manifest={}
def rgb565(p):
    r,g,b=p
    return ((r&0xf8)<<8)|((g&0xfc)<<3)|(b>>3)
for name in FACES:
    path=ASSETS/f'{name}.json'
    raw=path.read_bytes(); spec=json.loads(raw)
    num=int(spec['op']-spec['ip']); fps=int(spec['fr'])
    animation=LottieAnimation.from_file(str(path))
    begin=len(frame_refs)
    pics=[]; local_unique=set()
    for index in range(num):
        # rlottie uses a BGRA premultiplied renderer (black background in assets).
        im=animation.render_pillow_frame(index,width=W,height=H).convert('RGB')
        pixels=tuple(map(rgb565,im.get_flattened_data()))
        # Deduplicate repeated frames by exact RGB565 values.
        frame_key=sha256(bytes(im.tobytes())).digest()
        if frame_key not in frames_by_digest:
            runs=[]
            for value,g in groupby(pixels):
                n=sum(1 for _ in g)
                while n:
                    k=min(n,65535); runs.append((k<<16)|value); n-=k
            assert sum(v>>16 for v in runs)==W*H
            ref=len(offsets)
            offsets.append((len(data),len(runs)))
            data.extend(runs);frames_by_digest[frame_key]=ref
        ref=frames_by_digest[frame_key]
        frame_refs.append(ref);local_unique.add(ref)
        if index in {0,num//3,2*num//3,num-1}: pics.append((index,im))
    # Original running UI restricts to frames 18..37, loop only this segment.
    first,last=(18,37) if name=='running' else (0,num-1)
    definitions.append((begin,num,fps,first,last))
    previews.append((name,pics))
    manifest[name]={'original_frames':num,'fps':fps,'unique_frames':len(local_unique),'loop':[first,last],'source_sha256':sha256(raw).hexdigest()}
# Header generated with inline constexpr arrays; data uses native uint32 (length16 / RGB565 big endian color value).
def arr(name,ctype,vals,formatter,cols=10):
    lines=[f'inline constexpr {ctype} {name}[] = {{']
    for i in range(0,len(vals),cols):
        lines.append('  '+', '.join(formatter(x) for x in vals[i:i+cols])+',')
    lines.append('};')
    return '\n'.join(lines)
out=['#pragma once','#include <cstdint>','namespace sparkbot_faces {',
     '// Generated from original SparkBot Lottie assets by tools/render_faces.py.',
     'struct FrameRef { uint32_t offset; uint16_t count; };',
     'struct FaceDef { uint16_t begin; uint16_t count; uint8_t fps; uint8_t first; uint8_t last; };',
     arr('RUNS','uint32_t',data,lambda x:f'0x{x:08x}u',12),
     arr('FRAMES','FrameRef',offsets,lambda x:'{'+str(x[0])+','+str(x[1])+'}',8),
     arr('FRAME_IDS','uint16_t',frame_refs,str,18),
     arr('FACES','FaceDef',definitions,lambda x:'{'+','.join(map(str,x))+'}',5),
     '} // namespace sparkbot_faces','']
(BASE/'components/sparkbot_head/sparkbot_face_data.h').write_text('\n'.join(out))
manifest['total']={'frames':len(frame_refs),'unique':len(offsets),'runs':len(data),'run_bytes':len(data)*4}
(BASE/'assets/face-manifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
print(manifest)
# Generate representative contact sheet from actual source frames for QA.
sheet=Image.new('RGB',(4*180,5*202),(230,235,239));d=ImageDraw.Draw(sheet)
for j,(name,pics) in enumerate(previews):
 for i,(index,im) in enumerate(pics):
    im=im.resize((180,180),Image.Resampling.LANCZOS);sheet.paste(im,(i*180,j*202))
    d.text((i*180+6,j*202+183),f'{name}: {index}',fill=(20,30,40))
sheet.save(BASE/'assets/face-preview.jpg',quality=95)
