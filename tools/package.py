#!/usr/bin/env python3
"""Package C152 firmware and a verified APK into ignored dist/."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--release', action='store_true', help='Require the privately signed release APK')
args = parser.parse_args()
version = re.search(r'version\[\]="([^"]+)"', (root/'firmware/include/firmware.h').read_text()).group(1)
variant = 'release' if args.release else 'debug'
build = root/'firmware/.pio/build/stopwatch'
apk_dir = root/f'android/app/build/outputs/apk/{variant}'
apk = apk_dir/f'app-{variant}.apk'
output = root/'dist'
output.mkdir(exist_ok=True)
for path in [build/'firmware.bin', build/'bootloader.bin', build/'partitions.bin', apk]:
    if not path.is_file():
        raise SystemExit('Build firmware and the requested Android variant first: '+str(path.relative_to(root)))
metadata = json.loads((apk_dir/'output-metadata.json').read_text())
if any(item['versionName'] != version for item in metadata['elements']):
    raise SystemExit('APK and firmware versions differ; rebuild both before packaging')
results = list((root/'android/app/build/test-results/testDebugUnitTest').glob('TEST-*.xml'))
if not results:
    raise SystemExit('Run Android tests before packaging')
for path in results:
    result = ET.parse(path).getroot()
    if any(int(result.attrib.get(key, 0)) for key in ['failures', 'errors', 'skipped']):
        raise SystemExit('Complete all Android tests without failures/skips first')
subprocess.run([sys.executable, root/'tools/check_privacy.py'], check=True)
subprocess.run([sys.executable, root/'tools/check_android_native.py', apk], check=True)

certificate = None
if args.release:
    sdk = os.environ.get('ANDROID_HOME') or os.environ.get('ANDROID_SDK_ROOT')
    signer = Path(sdk)/'build-tools/35.0.0/apksigner' if sdk else None
    if not signer or not signer.is_file():
        raise SystemExit('Set ANDROID_HOME to SDK 35 for release signature verification')
    certificate = subprocess.check_output([str(signer), 'verify', '--verbose', '--print-certs', str(apk)], text=True)
    badging = subprocess.check_output([str(signer.with_name('aapt2')), 'dump', 'badging', str(apk)], text=True)
    if 'application-debuggable' in badging:
        raise SystemExit('Refusing to publish a debuggable APK as a release')

suffix = '' if args.release else '-debug'
files = {
    f'm5-stopwatch-modular-{version}{suffix}.apk': apk,
    f'm5-stopwatch-modular-{version}-firmware.bin': build/'firmware.bin',
    'bootloader.bin': build/'bootloader.bin',
    'partitions.bin': build/'partitions.bin',
    'boot_app0.bin': root/'firmware/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin',
}
for name, path in files.items():
    raw = path.read_bytes()
    if str(Path.home()).encode() in raw:
        raise SystemExit('Local home path embedded in '+name)
    shutil.copyfile(path, output/name)
factory = output/f'm5-stopwatch-modular-{version}-factory.bin'
subprocess.run([sys.executable, '-m', 'esptool', '--chip', 'esp32s3', 'merge-bin', '--flash-mode', 'dio', '--flash-freq', '80m', '--flash-size', '16MB', '-o', str(factory), '0', str(build/'bootloader.bin'), '0x8000', str(build/'partitions.bin'), '0xe000', str(files['boot_app0.bin']), '0x10000', str(build/'firmware.bin')], check=True)
files[factory.name] = factory
if certificate:
    (output/'APK-CERTIFICATE.txt').write_text(certificate)
    files['APK-CERTIFICATE.txt'] = output/'APK-CERTIFICATE.txt'
info = {
    'version': version,
    'commit': subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root, text=True).strip(),
    'android_version_code': metadata['elements'][0]['versionCode'],
    'android_variant': variant,
    'firmware_environment': 'stopwatch',
    'firmware_config': (root/'firmware/platformio.ini').read_text(),
    'known_limits': ['Approximate voltage-based battery percentage; runtime unmeasured', 'Key/FIDO excluded from normal build; LAB only', 'See docs/STATUS.md for pending physical integration checks'],
}
(output/'BUILD-INFO.json').write_text(json.dumps(info, indent=2)+'\n')
files['BUILD-INFO.json'] = output/'BUILD-INFO.json'
notice_paths = [root/'LICENSE', root/'firmware/LICENSE', root/'docs/THIRD_PARTY.md', root/'firmware/docs/THIRD_PARTY.md', *sorted((root/'docs/licenses').glob('*.txt'))]
(output/'THIRD-PARTY-NOTICES.txt').write_text('\n\n'.join('=== '+str(path.relative_to(root))+' ===\n'+path.read_text() for path in notice_paths if path.is_file()))
files['THIRD-PARTY-NOTICES.txt'] = output/'THIRD-PARTY-NOTICES.txt'

(output/'INSTALL.txt').write_text(f'''M5 StopWatch Modular {version}

Target: M5Stack StopWatch C152, 16 MiB flash. Android 9+.
APK variant: {variant}. {'Signed with the private release key; see APK-CERTIFICATE.txt.' if args.release else 'Signed with the local Android debug key.'}

Switching from the old debug APK to the release APK requires backing up
app data, uninstalling the debug app and installing the release APK.
Future release APKs use the same release key for normal updates.

Install esptool in a Python virtual environment:
  python3 -m venv .venv
  mkdir -p backups
  .venv/bin/python -m pip install esptool==5.1.2

Back up the original device before a first installation. From the directory
containing the downloaded images (replace the port for your computer):
  .venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 read-flash 0 0x1000000 backups/original-flash.bin

First installation ONLY (changes partition layout and overwrites NVS areas):
  .venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x0 m5-stopwatch-modular-{version}-factory.bin

Ordinary update from this project's matching partition layout:
  .venv/bin/python -m esptool --chip esp32s3 --port /dev/ttyACM0 write-flash 0x10000 m5-stopwatch-modular-{version}-firmware.bin
This assumes app0 is active (normal USB-installed builds). If an OTA tool
switched the app slot, use the matching active slot instead.
Never use the factory image or erase-flash for a data-preserving update.

If USB reset fails with the app running, enter download mode first using
the reset/download procedure in docs/COMMANDS.md (1200-baud USB touch).
If upload succeeds but stays in download mode:
  .venv/bin/python -m esptool --port /dev/ttyACM0 --before no-reset --after watchdog-reset read-mac

Battery percentage is approximate; Key/FIDO is excluded from normal firmware.
Storage initializes on first boot and the Microclick sounds are bundled.
Full commands, recovery, signing and build instructions: docs/COMMANDS.md.
''')
files['INSTALL.txt'] = output/'INSTALL.txt'
(output/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256((output/name).read_bytes()).hexdigest()}  {name}\n' for name in sorted(files)))
print('Artifacts, installation commands and SHA256SUMS ready in dist/. No device was flashed.')
