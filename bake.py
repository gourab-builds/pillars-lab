#!/usr/bin/env python3
"""Build the local deterministic C++ volume generator and regenerate the dataset."""
from pathlib import Path
import argparse, json, shutil, subprocess
root=Path(__file__).resolve().parent
p=argparse.ArgumentParser();p.add_argument("--size",type=int,default=176);p.add_argument("--seed",type=int,default=20261225);a=p.parse_args()
if not 64<=a.size<=192: p.error("size must be 64–192")
compiler=shutil.which("clang++") or shutil.which("g++")
if not compiler: raise SystemExit("Install Xcode Command Line Tools or a C++17 compiler. The prebuilt volume works without one.")
(root/"assets").mkdir(exist_ok=True)
exe=root/".volume-generator";subprocess.run([compiler,"-std=c++17","-O3","-pthread",str(root/"generate.cpp"),"-o",str(exe)],check=True)
subprocess.run([str(exe),str(a.size),str(root/"assets/nebula.rgba"),str(a.seed)],check=True)
(root/"assets/volume.json").write_text(json.dumps({"size":a.size,"seed":a.seed,"channels":["dust density","diffuse gas","illuminated rim","fine detail"]})+"\n")
