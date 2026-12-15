#!/usr/bin/env python3
"""Reject accidentally tracked private files and likely real credentials."""
from pathlib import Path
import re, subprocess
ROOT=Path(__file__).resolve().parents[1]
files=subprocess.check_output(['git','ls-files','-z','--cached'],cwd=ROOT).decode().split('\0')
errors=[]
for name in filter(None,files):
    parts=Path(name).parts;basename=Path(name).name
    if (basename.startswith('.env') and basename!='.env.example') or any(p in ['.private','backups','recordings','exports'] for p in parts) or basename.endswith(('.jks','.keystore','.pem','.p12')):
        errors.append(name+': private file is tracked');continue
    path=ROOT/name
    if not path.is_file() or path.stat().st_size>4*1024*1024:continue
    raw=path.read_bytes()
    if b'\x00' in raw:continue
    text=raw.decode('utf-8',errors='replace')
    if re.search(r'(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,}|-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----)',text):errors.append(name+': likely private credential')
for name in ['.env','.env.local','.private/avatar.jpg','backups/flash.bin','android/app/signing.keystore','android/local.properties']:
    if subprocess.run(['git','check-ignore','-q',name],cwd=ROOT).returncode:errors.append(name+': missing ignore rule')
if errors:raise SystemExit('\n'.join(errors))
print('Private paths ignored; no high-confidence credential pattern in tracked files.')
