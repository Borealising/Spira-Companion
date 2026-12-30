#!/usr/bin/env python3
"""Build the Android module, run the local checks and create a deterministic .dsmod.zip."""
import argparse
import hashlib
import io
import json
import os
import re
import subprocess
import tempfile
import zipfile
from pathlib import Path

from tools import fetch_fonts, lettering
from tests.manifest import check_archive, check_manifest
from tools.manifest import TITLE, PATH, manifest

ROOT = Path(__file__).resolve().parent
FLAGS = ['-std=c++17', '-O2', '-fno-exceptions', '-fno-rtti', '-fvisibility=hidden',
         '-Wall', '-Wextra', '-Werror']
UI = sorted(p.relative_to(ROOT) for d in ('icons', 'ui', 'tracker', 'atlas', 'loadout')
            for p in (ROOT/'src'/d).glob('*.cpp'))
VERSION = '1.3.0-test.1'

def run(cmd):
    subprocess.run([str(x) for x in cmd], check=True)

def pack(output, filename, data, groups, version, package):
    meta, body = manifest(version, hashlib.sha256(data).hexdigest(), groups)
    meta['name'] = package
    body['name'] = package
    assert sum(k.count('.')==3 and k.split('.')[1] in ('1','2') for k in body['persist_flags']) == sum(sum(row) for row in groups)
    contents = {
        'package.json': (json.dumps(meta, indent=1)+'\n').encode(),
        'dualscreen/manifest.json': (json.dumps(body, indent=1)+'\n').encode(),
        'dualscreen/'+PATH: data,
        'dualscreen/licenses/Tabler-MIT.txt': (ROOT/'src/ui/Tabler-MIT.md').read_bytes(),
        'dualscreen/licenses/GPL-3.0.txt': (ROOT/'LICENSE').read_bytes(),
        'dualscreen/licenses/Barlow-OFL.txt': (ROOT/'fonts/barlowsemicondensed/OFL.txt').read_bytes(),
        'dualscreen/licenses/Spectral-OFL.txt': (ROOT/'fonts/spectral/OFL.txt').read_bytes(),
    }
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, raw in sorted(contents.items()):
            info = zipfile.ZipInfo(name, (1980,1,1,0,0,0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, raw)
    with zipfile.ZipFile(buf) as z:
        assert not z.testzip() and sorted(z.namelist()) == sorted(contents)
        assert all(z.read(n)==b for n,b in contents.items())
    output.mkdir(parents=True,exist_ok=True)
    result=output/filename
    result.write_bytes(buf.getvalue())
    check_archive(result)
    print(f"Built {result.name}  {result.stat().st_size:,} bytes")
    print('SHA-256',hashlib.sha256(buf.getvalue()).hexdigest())

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    if not __debug__:parser.error("Run Python without optimization to keep build checks enabled")
    parser.add_argument('--peanuts',type=Path,default=ROOT.parent/'peanuts-native')
    parser.add_argument('--ndk',type=Path,default=os.getenv('ANDROID_NDK_HOME'))
    parser.add_argument('--out',type=Path,default=ROOT/'dist')
    parser.add_argument('--version',default=VERSION)
    parser.add_argument('--host-only',action='store_true')
    parser.add_argument('--preview',type=Path)
    opts=parser.parse_args()
    if not re.fullmatch(r'\d+\.\d+\.\d+(?:-test\.[1-9]\d*)?',opts.version):
        parser.error('Use a three-part version, optionally followed by -test.N')
    if not (opts.host_only or opts.ndk):parser.error('Set ANDROID_NDK_HOME or use --ndk')
    with tempfile.TemporaryDirectory(prefix='spira-') as td:
        tmp=Path(td)
        sdk=opts.peanuts.resolve()/'engine/peanuts/rt/mods'
        assert (sdk/'dsmod_module_abi.h').is_file(), "Peanuts SDK headers not found"
        includes=['-I'+str(tmp),'-I'+str(sdk),'-Isrc']
        cxx=os.environ.get('CXX','c++')
        host=[cxx,*FLAGS,*includes]
        fetch_fonts.prepare(ROOT/'fonts')
        lettering.bake(tmp)
        code=[tmp/'glyphs.cpp',*UI]
        module=['src/module.cpp',*sorted(Path('src/x').glob('*.cpp')),*sorted(Path('src/x2').glob('*.cpp'))]
        run([*host,'tools/groups.cpp','src/tracker/tracker.cpp','-o',tmp/'groups'])
        groups=[list(map(int,s.split())) for s in subprocess.check_output([tmp/'groups'],text=True).splitlines()]
        assert len(groups)==2 and all(len(row)==8 for row in groups)
        run([*host,'tests/tracker/test_tracker.cpp','src/tracker/tracker.cpp','-o',tmp/'lists'])
        run([tmp/'lists'])
        check_manifest(*manifest(opts.version, '0'*64, groups),groups)
        for directory in ('x', 'x2', 'icons', 'atlas', 'loadout'):
            sources=sorted(Path('src',directory).glob('*.cpp'))
            if directory=='atlas':
                sources.append(Path('src/icons/archive.cpp'))
            if directory=='loadout':
                sources.extend(sorted(Path('src/icons').glob('*.cpp')))
            for test in sorted(Path('tests',directory).glob('*.cpp')):
                output=tmp/(directory+'-'+test.stem)
                run([*host,test,*sources,'-lz','-o',output])
                run([output])
        for test in sorted(Path('tests/ui').glob('*_test.cpp')):
            # The numeral tests replace the archive reader with a tiny recording stub.
            units=['src/ui/digits.cpp'] if test.stem=='digits_test' else code
            run([*host,test,*units,'-lz','-o',tmp/test.stem])
            run([tmp/test.stem])
        run([*host,'tests/ui/runtime.cpp',*module,*code,'-lz','-o',tmp/'runtime'])
        run([tmp/'runtime'])
        print('Host checks passed for both games, the icon decoder, the journal and the runtime')
        if opts.preview:
            opts.preview.mkdir(parents=True,exist_ok=True)
            run([*host,'tests/ui/gallery.cpp',*code,'-lz','-o',tmp/'gallery'])
            run([tmp/'gallery',tmp])
            from PIL import Image
            for raw in tmp.glob('*.rgba'):
                frame=Image.frombytes('RGBA',(1240,1080),raw.read_bytes())
                frame.save(opts.preview/(raw.stem+'.png'))
        if opts.host_only:
            run([*host,'-fsyntax-only',*module,*code])
            return
        clang=next((opts.ndk.resolve()/'toolchains/llvm/prebuilt').glob('*/bin/aarch64-linux-android24-clang++'),None)
        if not clang:parser.error('Android arm64 clang++ not found under --ndk')
        strip=clang.parent/'llvm-strip'
        binary=tmp/(TITLE+'.so')
        run([clang,*FLAGS,*includes,'-fPIC','-shared','-static-libstdc++',
             '-Wl,-z,defs,-z,max-page-size=16384,--exclude-libs,ALL',
             *module,*code,'-lz','-lmediandk','-o',binary])
        run([strip,'--strip-unneeded',binary])
        symbols=subprocess.check_output([clang.parent/'llvm-nm','-D','--defined-only',binary],text=True)
        exports={s.split()[-1] for s in symbols.splitlines() if s.strip()}
        assert exports == {'eden_dsmod_get_module','eden_dsmod_get_extensions'},exports
        pack(opts.out,f'{TITLE}-Spira-{opts.version}.dsmod.zip',binary.read_bytes(),groups,opts.version,'Spira')

if __name__=='__main__':
    os.chdir(ROOT)
    main()
