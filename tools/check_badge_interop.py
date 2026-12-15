#!/usr/bin/env python3
"""Read an Android-generated fixture with the actual firmware's SWB1 parser."""
from pathlib import Path
import shutil, subprocess, sys, tempfile
root=Path(__file__).resolve().parents[1]
fixture=Path(sys.argv[1]) if len(sys.argv)>1 else root/'android/app/build/badge-fixture.swb'
if not fixture.is_file():raise SystemExit('Run Android unit tests to generate the badge fixture first')
compiler=shutil.which('clang++') or shutil.which('g++')
with tempfile.TemporaryDirectory(prefix='badge-interop-') as tmp:
    binary=Path(tmp)/'badge'
    subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror','-I'+str(root/'firmware/include'),str(root/'firmware/tests/badge_test.cpp'),'-lz','-o',str(binary)],check=True)
    subprocess.run([str(binary),str(fixture.resolve())],check=True)
