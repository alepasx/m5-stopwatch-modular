#!/usr/bin/env python3
"""Install the pinned Android/Gradle toolchain into the user's cache."""
from pathlib import Path
import hashlib, os, shutil, subprocess, urllib.request, zipfile
CACHE = Path(os.environ.get('XDG_CACHE_HOME', Path.home()/'.cache'))/'m5-stopwatch-modular'
SDK = CACHE/'android-sdk'
GRADLE = CACHE/'gradle-8.11.1'

def fetch(url, target, digest, algorithm='sha256'):
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists():
        print('Downloading', target.name, flush=True)
        urllib.request.urlretrieve(url, target)
    if hashlib.new(algorithm, target.read_bytes()).hexdigest() != digest:
        raise SystemExit('Checksum mismatch: '+target.name)

if not (SDK/'cmdline-tools/latest/bin/sdkmanager').exists():
    archive=CACHE/'commandlinetools-linux-17093898_latest.zip'
    fetch('https://dl.google.com/android/repository/'+archive.name, archive,
          '004febf4fc1c08a429c3a8bb9811ce5b48c69652', 'sha1')
    staging=CACHE/'sdk-extract';staging.mkdir(exist_ok=True)
    with zipfile.ZipFile(archive) as z: z.extractall(staging)
    (SDK/'cmdline-tools').mkdir(parents=True,exist_ok=True)
    shutil.move(str(staging/'cmdline-tools'), SDK/'cmdline-tools/latest')
    for binary in (SDK/'cmdline-tools/latest/bin').iterdir(): binary.chmod(0o755)
if not GRADLE.exists():
    url='https://services.gradle.org/distributions/gradle-8.11.1-bin.zip'
    digest=urllib.request.urlopen(url+'.sha256').read().decode().strip()
    archive=CACHE/'gradle-8.11.1-bin.zip';fetch(url,archive,digest)
    with zipfile.ZipFile(archive) as z:z.extractall(CACHE)
    (GRADLE/'bin/gradle').chmod(0o755)
env=os.environ.copy();java21=Path('/usr/lib/jvm/java-21-openjdk')
env['JAVA_HOME']=env.get('JAVA_HOME') or str(java21 if java21.is_dir() else Path(shutil.which('java') or '/missing/java').resolve().parent.parent)
env['ANDROID_HOME']=str(SDK)
subprocess.run([str(SDK/'cmdline-tools/latest/bin/sdkmanager'),'--sdk_root='+str(SDK),'platform-tools','platforms;android-35','build-tools;35.0.0'],input='y\n'*100,text=True,env=env,check=True)
root=Path(__file__).resolve().parents[1]
(root/'android/local.properties').write_text('sdk.dir='+str(SDK)+'\n')
print('Toolchain ready:', SDK, GRADLE)
