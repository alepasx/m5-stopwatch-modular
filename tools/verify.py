#!/usr/bin/env python3
"""Run portable upstream regressions plus new protocol/security checks."""
from pathlib import Path
import argparse, os, shutil, subprocess, tempfile
ROOT=Path(__file__).resolve().parents[1]

def run(args,cwd=ROOT):
    print('+',' '.join(map(str,args)),flush=True)
    subprocess.run(list(map(str,args)),cwd=cwd,check=True)

def main():
    p=argparse.ArgumentParser();p.add_argument('--firmware',action='store_true');p.add_argument('--android',action='store_true');p.add_argument('--release',action='store_true',help='Also build and lint the signed Android release');args=p.parse_args()
    firmware=ROOT/'firmware'
    if args.firmware: run(['pio','run','-e','stopwatch'],firmware)
    dependency=firmware/'.pio/libdeps/stopwatch/ArduinoJson/src'
    if not dependency.exists(): raise SystemExit('Run with --firmware to fetch pinned firmware dependencies.')
    compiler=os.environ.get('CXX') or shutil.which('clang++') or shutil.which('g++')
    if not compiler: raise SystemExit('Install clang++ or g++')
    with tempfile.TemporaryDirectory(prefix='m5-checks-') as tmp:
        for name in ['badge_publication','alarm','core','clock','relay','http_transfer','gradient','light','productivity','usb_input','security_key','regional','music','gpio','power_menu','bench','imu_level','clock_profile']:
            binary=Path(tmp)/name
            run([compiler,'-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(firmware/'include'),'-I'+str(dependency),firmware/f'tests/{name}_test.cpp','-o',binary])
            run([binary])
    with tempfile.TemporaryDirectory(prefix='m5-catalog-') as tmp:
        for variant,flags in [('normal',[]),('lab',['-DSTOPWATCH_FIDO_LAB']),('minimal',['-DSTOPWATCH_WITH_GPIO=0','-DSTOPWATCH_WITH_IMU=0','-DSTOPWATCH_WITH_SPECTRUM=0','-DSTOPWATCH_WITH_WHEEL=0'])]:
            binary=Path(tmp)/variant
            run([compiler,'-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=address,undefined',*flags,'-I'+str(firmware/'include'),firmware/'tests/module_catalog_test.cpp','-o',binary])
            run([binary])
    gfx=next(iter((firmware/'.pio/libdeps/stopwatch').glob('M5GFX@*/src')),firmware/'.pio/libdeps/stopwatch/M5GFX/src')
    with tempfile.TemporaryDirectory(prefix='m5-qr-') as tmp:
        obj=Path(tmp)/'qr.o';binary=Path(tmp)/'qr'
        run([shutil.which('clang') or 'cc','-std=c17','-c',gfx/'lgfx/utility/lgfx_qrcode.c','-o',obj])
        run([compiler,'-std=c++17','-I'+str(firmware/'include'),'-I'+str(gfx),firmware/'tests/portfolio_qr_test.cpp',obj,'-o',binary])
        fixture=ROOT/'android/app/build/firmware-qr.pgm';fixture.parent.mkdir(parents=True,exist_ok=True)
        run([binary,fixture])
    run(['python3',firmware/'tools/generate_localizations.py','--check'])
    run(['python3',ROOT/'tools/check_privacy.py'])
    run(['python3',firmware/'tests/gpio_tone_test.py'])
    run(['python3',firmware/'tests/power_actions_test.py'])
    run(['python3',firmware/'tests/bench_resources_test.py'])
    run(['python3',firmware/'tests/resource_policy_test.py'])
    if args.android or args.release:
        run([ROOT/'android/gradlew','testDebugUnitTest','lintDebug','assembleDebug',*(['lintRelease','assembleRelease'] if args.release else [])],ROOT/'android')
        run(['python3',ROOT/'tools/check_badge_interop.py'])
        run(['python3',ROOT/'tools/check_android_native.py'])
        if args.release: run(['python3',ROOT/'tools/check_android_native.py',ROOT/'android/app/build/outputs/apk/release/app-release.apk'])
    print('Requested checks passed. Radio, audio quality and Home Assistant require physical/integration checks.')
if __name__=='__main__':main()
