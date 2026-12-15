#!/usr/bin/env python3
"""Generate and validate the firmware QR fixture without a complete ESP32 build."""
from pathlib import Path
import argparse,os,shutil,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
M5GFX_COMMIT='a8ebd7bdaae2e9bdc2f3c69c25b83a84d819af72'

def run(args):subprocess.run(list(map(str,args)),check=True)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--download',action='store_true');p.add_argument('--output',type=Path,default=ROOT/'android/app/build/firmware-qr.pgm');args=p.parse_args()
    with tempfile.TemporaryDirectory(prefix='m5-qr-fixture-') as name:
        temporary=Path(name)
        candidates=list((ROOT/'firmware/.pio/libdeps/stopwatch').glob('M5GFX@*/src'))
        if candidates and not args.download:gfx=candidates[0]
        else:
            repo=temporary/'M5GFX'
            run(['git','clone','--quiet','--depth','1','--branch','0.2.34','https://github.com/m5stack/M5GFX.git',repo])
            revision=subprocess.check_output(['git','-C',repo,'rev-parse','HEAD'],text=True).strip()
            if revision!=M5GFX_COMMIT:raise SystemExit('M5GFX tag changed; refusing a different QR implementation')
            gfx=repo/'src'
        obj=temporary/'qr.o';binary=temporary/'qr'
        run([shutil.which('clang') or 'cc','-std=c17','-c',gfx/'lgfx/utility/lgfx_qrcode.c','-o',obj])
        run([os.environ.get('CXX') or shutil.which('clang++') or 'c++','-std=c++17','-I'+str(ROOT/'firmware/include'),'-I'+str(gfx),ROOT/'firmware/tests/portfolio_qr_test.cpp',obj,'-o',binary])
        args.output.parent.mkdir(parents=True,exist_ok=True);run([binary,args.output])
if __name__=='__main__':main()
