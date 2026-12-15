#!/usr/bin/env python3
"""Check 64-bit native libraries for Android 16 KiB page alignment."""
from pathlib import Path
import struct,sys,zipfile
root=Path(__file__).resolve().parents[1]
apk=Path(sys.argv[1]) if len(sys.argv)>1 else root/'android/app/build/outputs/apk/debug/app-debug.apk'
checked=0
with zipfile.ZipFile(apk) as archive:
    for item in archive.infolist():
        if not (item.filename.endswith('.so') and any(part in item.filename for part in ['/arm64-v8a/','/x86_64/'])):continue
        raw=archive.read(item);assert raw[:5]==b'\x7fELF\x02',item.filename
        endian='<' if raw[5]==1 else '>'
        offset=struct.unpack_from(endian+'Q',raw,32)[0];size,count=struct.unpack_from(endian+'HH',raw,54)
        for i in range(count):
            at=offset+i*size
            if struct.unpack_from(endian+'I',raw,at)[0]==1:
                align=struct.unpack_from(endian+'Q',raw,at+48)[0]
                if align<16384:raise SystemExit(item.filename+': LOAD segment below 16 KiB alignment')
        if item.compress_type==zipfile.ZIP_STORED:
            with apk.open('rb') as f:
                f.seek(item.header_offset+26);name,extra=struct.unpack('<HH',f.read(4))
            if (item.header_offset+30+name+extra)%16384:raise SystemExit(item.filename+': uncompressed ZIP entry is not 16 KiB aligned')
        checked+=1
assert checked,'No 64-bit native libraries found'
print(f'{checked} native 64-bit libraries meet 16 KiB ELF/ZIP alignment.')
