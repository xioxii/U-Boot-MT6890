#!/usr/bin/env python3
"""Build-only CPE source preparation. Preserve the vendor baseline."""
from pathlib import Path
import os, shutil, subprocess, sys, tempfile
if len(sys.argv)!=4: raise SystemExit('usage: prepare-cpe-atf.py VENDOR_ATF PACKAGE BUILD_DIR')
a,k,b=map(lambda p:Path(p).resolve(),sys.argv[1:]); top=k.parents[4]
if b.name!='atf' or not b.is_relative_to(top/'build_dir') or not a.is_dir(): raise SystemExit('invalid ATF staging paths')
b.mkdir(parents=True,exist_ok=True)
q=k/'source-fixes'
subprocess.run(['sh',str(k/'verify-mpu-source.sh'),str(a),str(k)],check=True)
subprocess.run(['sha256sum','--strict','-c',str(q/'cpe-atf-base.sha256')],cwd=a,check=True)
for p in a.rglob('*'):
    if p.is_symlink() and (os.path.isabs(os.readlink(p)) or not p.resolve().is_relative_to(a)): raise SystemExit('external vendor source symlink '+str(p))
    if not (p.is_symlink() or p.is_dir() or p.is_file()): raise SystemExit('special source file '+str(p))
with tempfile.TemporaryDirectory(prefix='.atf-stage-',dir=b) as t:
    s=Path(t)/'source'; shutil.copytree(a,s,symlinks=True,ignore=shutil.ignore_patterns('.git'))
    with (q/'0005-mt6890-cpe-emi-rng.patch').open('rb') as f: subprocess.run(['patch','--batch','--forward','--fuzz=0','-p1'],cwd=s,stdin=f,check=True)
    subprocess.run(['sha256sum','--strict','-c',str(q/'cpe-atf-source.sha256')],cwd=s,check=True)
    for p in (b/'source',b/'out'):
        if p.is_symlink() or (p.exists() and not p.is_dir()): raise SystemExit('invalid generated path '+str(p))
    for p in (b/'source',b/'out'):
        if p.exists(): shutil.rmtree(p)
    s.rename(b/'source')
print('MT6890_CPE_ATF_SOURCE_READY')
