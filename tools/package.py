#!/usr/bin/env python3
"""Collect synthetic-data development artifacts and checksums outside the Git tree."""
from pathlib import Path
import hashlib,re,shutil,subprocess,sys,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1];output=root/'dist';output.mkdir(exist_ok=True)
for stale in output.glob('m5-stopwatch-modular-*'): stale.unlink()
version=re.search(r'version\[\]="([^"]+)"', (root/'firmware/include/firmware.h').read_text()).group(1);build=root/'firmware/.pio/build/stopwatch';apk=root/'android/app/build/outputs/apk/debug/app-debug.apk'
for path in [build/'firmware.bin',build/'bootloader.bin',build/'partitions.bin',apk]:
    if not path.is_file():raise SystemExit('Build firmware and Android first: '+path.name)
for path in (root/'android/app/build/test-results/testDebugUnitTest').glob('TEST-*.xml'):
    result=ET.parse(path).getroot()
    if any(int(result.attrib.get(key,0)) for key in ['failures','errors','skipped']):raise SystemExit('Complete all Android tests without failures/skips first')
subprocess.run([sys.executable,root/'tools/check_privacy.py'],check=True)
subprocess.run([sys.executable,root/'tools/check_android_native.py',apk],check=True)
files={f'm5-stopwatch-modular-{version}-debug.apk':apk,f'm5-stopwatch-modular-{version}-firmware.bin':build/'firmware.bin','bootloader.bin':build/'bootloader.bin','partitions.bin':build/'partitions.bin'}
boot=root/'firmware/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin'
if not boot.is_file():raise SystemExit('Pinned boot_app0 image not found')
files['boot_app0.bin']=boot
for name,path in files.items():
    raw=path.read_bytes()
    if str(Path.home()).encode() in raw:raise SystemExit('Local home path embedded in '+name)
    shutil.copyfile(path,output/name)
factory=output/f'm5-stopwatch-modular-{version}-factory.bin'
subprocess.run([sys.executable,'-m','esptool','--chip','esp32s3','merge-bin','--flash-mode','dio','--flash-freq','80m','--flash-size','16MB','-o',str(factory),'0',str(build/'bootloader.bin'),'0x8000',str(build/'partitions.bin'),'0xe000',str(boot),'0x10000',str(build/'firmware.bin')],check=True)
files[factory.name]=factory
(output/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256((output/name).read_bytes()).hexdigest()}  {name}\n' for name in sorted(files)))
(output/'INSTALL.txt').write_text(f'''M5 StopWatch Modular {version} — development release artifacts

APK: locally signed development build, Android 9+.
Firmware target: M5Stack StopWatch C152, 16 MiB flash.

Back up your original flash before first installation. The factory image
changes the partition layout and includes blank configuration areas.
Do not use a factory image for an ordinary data-preserving update.
Use the firmware-only binary at the matching application slot for updates,
or PlatformIO upload with this project's partition table.

Beta release note: firmware builds and boots on C152 hardware; full
end-to-end radio, audio and Home Assistant integration validation is ongoing.
See the repository docs/SETUP.md and docs/STATUS.md for exact limitations.
''')
print('Development artifacts and SHA256SUMS ready in dist/. No device was flashed.')
