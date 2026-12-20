# SPDX-License-Identifier: GPL-3.0-only
"""Build two pinned SRAM runtimes and pack only their code and initialized data."""

from pathlib import Path
import lzma
import os
import re
import shutil
import subprocess
import sys
import zlib

HERE = Path(__file__).resolve().parent
REV = 'db71f370aa3b327e298b818855ba952dd3b9948f'
URL = 'https://github.com/maxravedj/fm1-audio-router.git'
FILTERS = [dict(id=lzma.FILTER_LZMA1, preset=9 | lzma.PRESET_EXTREME,
                lc=1, lp=1, pb=1, dict_size=1 << 20)]
SRAM = 0x01C00000
SCRATCH = 0x01C70000


def run(cwd, *args, **kwargs):
    subprocess.run(args, cwd=cwd, check=True, **kwargs)


def checkout_sources(root):
    root.mkdir()
    run(root, 'git', 'init', '-q')
    run(root, 'git', 'fetch', '-q', '--depth=1', '--no-tags', URL, REV)
    run(root, 'git', 'checkout', '-q', '--detach', REV)
    run(root, 'git', 'apply', HERE.parent / 'patches/advanced.patch')


def setup_tools(root, cache):
    for name in ('downloads', 'tools'):
        path = cache / name
        path.mkdir(exist_ok=True, parents=True)
        (root / name).symlink_to(path)
    run(root, sys.executable, 'src/scripts/setup_build.py')


def runtime(directory, compiler, name):
    elf = directory / (name + '.elf')
    output = subprocess.check_output([compiler / 'common/bin/objdump', '-t', elf], text=True)
    syms = {line.split()[-1]: int(line[:8], 16) for line in output.splitlines()
            if re.match(r'^[0-9a-f]{8} ', line)}
    text = (directory / 'ramtext.bin').read_bytes()
    data = (directory / 'data.bin').read_bytes()
    entry = syms['fm1_cstart']
    if not (syms['_rt_start'] == SRAM and
            syms['_rt_end'] == SRAM + len(text) == syms['_data_start'] and
            syms['_data_end'] == SRAM + len(text) + len(data) <= SCRATCH and
            SRAM <= entry < syms['_rt_end'] and entry % 2 == 0 and
            syms['mdma_request'] == 0x01C7F000):
        raise SystemExit(f'{name}: unsafe runtime layout')
    return text + data, entry


def array(name, raw, entry=0):
    packed = lzma.compress(raw, format=lzma.FORMAT_RAW, filters=FILTERS)
    if lzma.decompress(packed, format=lzma.FORMAT_RAW, filters=FILTERS) != raw:
        raise SystemExit(f'{name}: compression mismatch')
    print(f'{name}: {len(raw)} bytes, {len(packed)} packed, entry {entry:#x}')
    rows = [','.join(map(str, packed[i:i+32])) for i in range(0, len(packed), 32)]
    return (f'#define {name}_SIZE {len(raw)}u\n#define {name}_ENTRY {entry:#x}u\n'
            f'#define {name}_CRC {zlib.crc32(raw):#x}u\nstatic const uint8_t {name}[]={{\n'
            + ',\n'.join(rows) + '\n};\n')


def pack(root, dinghy):
    fw = dinghy / 'firmware'
    src = fw / 'src'
    shutil.copy(root / 'src/device/boot_lzma.h', src)
    shutil.copy(root / 'src/bsp/chip/fm1_cpu1_stop.h', fw / 'hal')
    shutil.copy(HERE / 'launch.h', src)
    shutil.copy(HERE / "fm1_mode.h", fw / "hal")
    compiler = root / 'tools/jieli-open'
    header = ''
    for mode, path, stem in [('router_image', 'fm1-audio-gateway', 'fm1audio'),
                             ('wifi_image', 'mdma-wifi', 'mdmawifi')]:
        header += array(mode, *runtime(root / 'src/apps' / path / 'build', compiler, stem))
    # All thirteen MelodyPattern lanes are bytes. Keep the generated C source
    # for host tests. The device expands the same rows once, before audio.
    melody = (src / 'mdma_melody_patterns.h').read_text().split('=', 1)[1]
    values = [int(n) for n in re.findall(r'-?\d+', melody)]
    if len(values) != 19 * 4 * 8 * 13 * 16 or any(n < -128 or n > 255 for n in values):
        raise ValueError('Unexpected melody table format')
    header += array('melody_image', bytes(n & 255 for n in values))
    (src / 'mdma_images.h').write_text(header)
    run(dinghy, 'git', 'apply', HERE.parent / 'patches/launch.patch')


def check_storage(root):
    # Exercise the same sector guards in the router's paged writer and
    # the Wi-Fi runtime's full-record writer before linking either mode.
    for bounce in (0, 1):
        test = root / 'check-advanced-storage'
        run(root, 'cc', '-std=c11', '-O1', f'-DAPP_STORE_BOUNCE={bounce}',
            '-Isrc/device', HERE.parent / 'tests/test-mode-storage.c', '-o', test)
        run(root, test)


def build(root, dinghy, cache):
    checkout_sources(root)
    check_storage(root)
    setup_tools(root, cache)
    apps = root / 'src/apps'
    shutil.copy(HERE.parent / 'src/mdma_modes.h', apps / 'fm1-audio-gateway')
    shutil.copytree(HERE / 'wifi', apps / 'mdma-wifi')
    env = dict(os.environ, JIELI_TOOLCHAIN=str(root / 'tools/jieli-open'),
               AC79_SDK=str(root / 'tools/AC79_SDK'), FM1B_OPT_IR='1')
    for app in ('fm1-audio-gateway', 'mdma-wifi'):
        shutil.copy(HERE / 'exit.h', apps / app / 'mdma_exit.h')
        run(root, sys.executable, 'src/tools/build.py', 'src/apps/' + app,
            '--version-label', 'MDMA', env=env)
    pack(root, dinghy)

if __name__ == '__main__':
    from tempfile import TemporaryDirectory
    if sys.argv[1:] != ['--check-storage']:
        raise SystemExit('Usage: python3 firmware/advanced/prepare.py --check-storage')
    with TemporaryDirectory() as folder:
        root = Path(folder) / 'router'
        checkout_sources(root)
        check_storage(root)
