#!/usr/bin/env python3
"""Generate the optional high-fidelity NASA/STScI-derived artistic density volume from the official STL."""
from pathlib import Path
import argparse,gzip,json,shutil,subprocess,os
root=Path(__file__).resolve().parent
p=argparse.ArgumentParser();p.add_argument("--size",type=int,default=256);p.add_argument("--seed",type=int,default=32741);a=p.parse_args()
if not 96<=a.size<=256:p.error("size must be 96–256")
cc=shutil.which("clang++") or shutil.which("g++")
if not cc:raise SystemExit("A C++17 compiler is necessary to regenerate the data. The prebuilt gzip volume works without one.")
exe=root/".nasa-generator";raw=root/"assets/nasa-volume.rgba.tmp";target=root/"assets/nasa-volume.rgba.gz.tmp"
subprocess.run([cc,"-std=c++17","-O3","-pthread",str(root/"nasa_volume.cpp"),"-o",str(exe)],check=True)
subprocess.run([str(exe),str(a.size),str(root/"source-data/nasa-pillars-positions.stl"),str(raw),str(a.seed)],check=True)
with raw.open("rb") as inp,gzip.open(target,"wb",compresslevel=6) as out:shutil.copyfileobj(inp,out)
data=target.read_bytes()
parts=[]
for index,start in enumerate(range(0,len(data),16*1024*1024),1):
 name=f"nasa-volume.part{index}.bin"; temp=root/"assets"/(name+".tmp");temp.write_bytes(data[start:start+16*1024*1024]);os.replace(temp,root/"assets"/name);parts.append(name)
preview=None
if a.size>=128 and a.size%2==0:
 n=a.size;source=raw.read_bytes();small=bytearray()
 for z in range(0,n,2):
  for y in range(0,n,2):
   row=source[4*(z*n*n+y*n):4*(z*n*n+(y+1)*n)]
   for x in range(0,n,2):small.extend(row[4*x:4*x+4])
 b=gzip.compress(small,compresslevel=5,mtime=0)
 temp=root/"assets/preview-volume.bin.tmp";temp.write_bytes(b);os.replace(temp,root/"assets/preview-volume.bin")
 preview={"size":n//2,"name":"preview-volume.bin","compressedBytes":len(b)}
raw.unlink();target.unlink()
(root/"assets/nasa-volume.json").write_text(json.dumps({"size":a.size,"seed":a.seed,"encoding":"gzip","source":"NASA/STScI positioning model (artistic procedural density)","parts":parts,"compressedBytes":len(data),"preview":preview,"channels":["dust density","diffuse gas","illuminated skin","fine detail"]})+"\n")
print("Compressed volume:",round(len(data)/1024**2,1),"MiB",len(parts),"parts")
