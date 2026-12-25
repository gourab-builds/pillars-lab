#!/usr/bin/env python3
"""Copy only runtime files for static hosting; verify every compressed volume part."""
from pathlib import Path
import json,shutil,gzip
root=Path(__file__).resolve().parent;dist=root/"dist";assets=root/"assets"
meta=json.loads((assets/"nasa-volume.json").read_text())
names=["nasa-volume.json","favicon.svg","social-preview.jpg",*meta["parts"]]
if meta.get("preview"):names.append(meta["preview"]["name"])
raw=b"".join((assets/n).read_bytes() for n in meta["parts"])
assert len(raw)==meta["compressedBytes"]
assert len(gzip.decompress(raw))==meta["size"]**3*4
if meta.get("preview"):
 p=meta["preview"];b=(assets/p["name"]).read_bytes();assert len(b)==p["compressedBytes"];assert len(gzip.decompress(b))==p["size"]**3*4
if dist.exists():shutil.rmtree(dist)
(dist/"assets").mkdir(parents=True)
for name in ("index.html","style.css","app.js","shader.glsl","_headers","robots.txt","sitemap.xml"):shutil.copy2(root/name,dist/name)
for name in names:
 assert (assets/name).stat().st_size <25*1024*1024,name
 shutil.copy2(assets/name,dist/"assets"/name)
print(f"Static build ready: {dist}, {meta['size']}³ validated voxels, {len(names)} assets")
