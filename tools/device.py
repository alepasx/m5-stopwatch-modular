#!/usr/bin/env python3
"""Inspect, back up and restore a C152 without putting private flash data in Git."""
from pathlib import Path
import argparse, hashlib, json, os, struct, subprocess, sys
ROOT=Path(__file__).resolve().parents[1]

def configuration():
    values={}
    env=ROOT/'.env'
    if env.is_file():
        for line in env.read_text().splitlines():
            if not line.strip() or line.lstrip().startswith('#'):continue
            key,separator,value=line.partition('=')
            if separator:values[key.strip()]=value.strip().strip('"').strip("'")
    for key in ['DEVICE_PORT','PRIVATE_DATA_DIR']:
        if key in os.environ:values[key]=os.environ[key]
    private=Path(values.get('PRIVATE_DATA_DIR',str(Path.home()/'.local/share/m5-stopwatch-modular'))).expanduser().resolve()
    if private.is_relative_to(ROOT):raise SystemExit('PRIVATE_DATA_DIR must be outside the repository')
    private.mkdir(parents=True,exist_ok=True);private.chmod(0o700)
    return values.get('DEVICE_PORT','/dev/ttyACM0'),private

def run_esptool(port,private,*args):
    with (private/'device-command.log').open('w') as log:
        result=subprocess.run([sys.executable,'-m','esptool','--port',port,'--baud','921600',*args],stdout=log,stderr=subprocess.STDOUT)
    if result.returncode:raise SystemExit('Device operation failed. See the command log in PRIVATE_DATA_DIR.')

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=['inspect','backup','restore']);args=p.parse_args()
    port,private=configuration()
    if not Path(port).exists():raise SystemExit('Device port unavailable; connect the M5 or change DEVICE_PORT in .env')
    if args.action=='inspect':
        run_esptool(port,private,'flash-id')
        for line in (private/'device-command.log').read_text().splitlines():
            if any(value in line for value in ['Chip type:','Detected flash size:','Crystal frequency:','USB mode:']):print(line.strip())
    elif args.action=='backup':
        target=private/'original-flash.bin'
        if target.exists():raise SystemExit('A backup already exists. Keep it; use a different PRIVATE_DATA_DIR for another backup.')
        temp=private/'original-flash.partial'
        run_esptool(port,private,'read-flash','0','ALL',str(temp))
        raw=temp.read_bytes()
        if len(raw)!=16*1024*1024:raise SystemExit('Expected a complete 16 MiB C152 dump; partial file retained privately')
        rows=[]
        for at in range(0x8000,0x9000,32):
            if raw[at:at+2]!=b'\xaa\x50':break
            _,kind,sub,offset,size,label,flags=struct.unpack('<HBBII16sI',raw[at:at+32])
            rows.append(dict(name=label.split(b'\0')[0].decode(),type=kind,subtype=sub,offset=hex(offset),size=size))
        temp.rename(target);target.chmod(0o600)
        (private/'backup-metadata.json').write_text(json.dumps(dict(bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest(),partitions=rows),indent=2)+'\n')
        print('Complete 16 MiB backup saved and SHA-256 metadata recorded outside Git.')
    else:
        backup=private/'original-flash.bin';metadata=private/'backup-metadata.json'
        if not backup.is_file() or not metadata.is_file():raise SystemExit('Verified original backup not found')
        info=json.loads(metadata.read_text());raw=backup.read_bytes()
        if len(raw)!=info['bytes'] or hashlib.sha256(raw).hexdigest()!=info['sha256']:raise SystemExit('Backup checksum mismatch; restore aborted')
        run_esptool(port,private,'write-flash','0',str(backup));print('Original flash restored. Device rebooted.')
if __name__=='__main__':main()
