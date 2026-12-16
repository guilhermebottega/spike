"""Check the upstream factory image and export only the SPIKE release files."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess

build = Path(os.environ.get('PLATFORMIO_BUILD_DIR', '.pio/build')) / 'spike-433'
factory, = build.glob('*.factory.bin')
image = factory.read_bytes()
app = factory.with_name(factory.name.replace('.factory.bin', '.bin')).read_bytes()
table = (build / 'partitions.bin').read_bytes()
boot = (build / 'bootloader.bin').read_bytes()
layout = {}
for magic, kind, sub, start, size, label, flags in struct.iter_unpack('<HBBII16sI', table):
    if magic != 0x50AA:
        break
    if start + size > 4 * 1024**2:
        raise ValueError('Partition exceeds 4 MiB')
    layout[label.rstrip(b'\0').decode()] = (start, size)

app_start, capacity = layout['app']
ota_start, ota_len = layout['otadata']
if len(app) > capacity or image[app_start:] != app or app[0] != 0xE9:
    raise ValueError('App size, magic or offset mismatch')
if image[0x8000:0x8000 + len(table)] != table or image[0x1000:0x1000 + len(boot)] != boot:
    raise ValueError('Unexpected ESP32 bootloader or partition table')
base = '54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb'
subprocess.run(['git', 'diff', '--exit-code', '--quiet', base, '--', 'protobufs', 'src/mesh/generated',
                'src/mesh/Router.cpp', 'src/mesh/CryptoEngine.cpp', 'src/mesh/StreamAPI.cpp'], check=True)
out = Path('../dist/spike-433')
out.mkdir(parents=True, exist_ok=True)
files = {'spike-433.bin': app, 'spike-433.factory.bin': image, 'bootloader.bin': boot,
         'partitions.bin': table, 'boot_app0.bin': image[ota_start:ota_start + ota_len]}
for name, data in files.items():
    (out / name).write_bytes(data)
    print(name, len(data))
docs = ['LICENSE', 'BUILD.md', 'FLASH.md', 'PINOUT.md', 'UPSTREAM.md', 'HARDWARE_TESTS.md',
        'TROUBLESHOOTING.md', 'CHANGELOG.md', 'partition-table.csv']
for name in docs:
    shutil.copyfile(name, out / name)
manifest = {'environment': 'spike-433', 'hardware': 'ESP32 PRIVATE_HW', 'flashBytes': 4194304,
            'base': base, 'tag': 'v2.7.26.54e0d8d', 'variantVersion': '0.1.8', 'partitions': layout,
            'factoryOffset': 0, 'separateImages': {'bootloader.bin': 4096, 'partitions.bin': 32768,
            'boot_app0.bin': ota_start, 'spike-433.bin': app_start}, 'buildArtifact': factory.name}
(out / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
with (out / 'SHA256SUMS').open('w', encoding='ascii', newline='\n') as sums:
    for name in sorted([*files, *docs, 'manifest.json']):
        sums.write(f'{hashlib.sha256((out / name).read_bytes()).hexdigest()}  {name}\n')
