"""Check the RC8 intro-only delta against the verified public RC7 file hashes.

Run from the project root with the candidate ZIP and the RC7 payload JSON.
Validate the detached signatures with the installer key separately.
"""
import hashlib
import json
from pathlib import Path as P
import re
import struct
import sys
import zipfile

if not __debug__:
    raise RuntimeError('Run with assertions enabled')


def digest(file):
    with file.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def check_index(data):
    """Decode the flat Works directory in the CL 588266 IoStore directory index."""
    start = data.index(b'../../../') - 4
    cursor = start

    def number():
        nonlocal cursor
        value = struct.unpack_from('<I', data, cursor)[0]
        cursor += 4
        return value

    def string():
        nonlocal cursor
        size = number()
        value = data[cursor:cursor + size - 1].decode()
        cursor += size
        return value

    assert string() == '../../../FactoryGame/Mods/Highwater/Content/Works/'
    assert number() == 1
    cursor += 16  # Root directory entry
    files = [(number(), number(), number()) for _ in range(number())]
    names = [string() for _ in range(number())]
    assert cursor - start == struct.unpack_from('<I', data, 48)[0]
    paths = {'Works/' + names[n] for n, _, _ in files}
    chunks = struct.unpack_from('<I', data, 24)[0]
    assert len(paths) == len(files) == len({i for _, _, i in files}) == chunks - 1
    expected = {f.relative_to('Content').as_posix() for f in P('Content').rglob('*.uasset')}
    assert len(expected) == 4179
    assert expected == {p for p in paths if p.endswith('.uasset')}
    for path in paths:
        assert path.endswith(('.uasset', '.ubulk', '.uptnl'))
        assert P(path).with_suffix('.uasset').as_posix() in expected
    print('IoStore', len(paths), 'entries,', len(expected), 'authored assets and all bulk references')


def check_package(candidate, baseline):
    prior = json.loads(baseline.read_text())
    assert len(prior) == 112
    changes = {'Windows/CHANGELOG-826.md'}
    additions = {'Windows/Resources/Transfer/' + n for n in ('Airlock.bin', 'Finishes.bin')}
    with zipfile.ZipFile(candidate) as z:
        entries = z.namelist()
        assert set(entries) == set(prior) | additions and len(entries) == 114
        assert len(set(k.lower() for k in entries)) == len(entries)
        assert sum(i.file_size for i in z.infolist()) < 5 << 30
        for k in entries:
            assert k.startswith('Windows/') and z.getinfo(k).file_size < 3 << 30
            assert all(x and not x.endswith(('.', ' ')) and not re.search(r'[\\:<>|"?*]', x)
                       for x in k.split('/')), k
        desc = json.loads(z.read('Windows/Highwater.uplugin'))
        assert desc['FriendlyName'] == 'Overtime'
        assert desc['VersionName'] == desc['SemVersion'] == '8.2.6'
        assert desc['GameVersion'] == '>=588266 <588267'
        assert [m['Name'] for m in desc['Modules']] == ['Highwater']
        assert not any(p['Name'].startswith(('CryoPod', 'Factory')) for p in desc['Plugins'])
        for store in ('Steam', 'EGS'):
            prefix = 'FactoryGame' + store
            folder = 'Windows/Binaries/Win64/'
            dll = prefix + '-Highwater-Win64-Shipping.dll'
            modules = json.loads(z.read(folder + prefix + '-Win64-Shipping.modules'))
            assert modules == dict(BuildId='SML', Modules=dict(Highwater=dll))
            changes.add(folder + dll)
            data = z.read(folder + dll)
            assert data[:2] == b'MZ' and (prefix + '-FactoryGame-Win64-Shipping.dll').encode() in data
            for token in ('Classic RC8 CryoPod 0.3.0', 'Airlock.bin', 'Finishes.bin',
                          'OT_Pod03_Display.mp4', 'ADA.pcm', 'DisplayFX.pcm',
                          'Good morning, Pioneer.', 'Play_MercerSphere_VO', 'Artefact10',
                          'ADA playback %s gain=%.2f'):
                assert token.encode('utf-16le') in data, token
        check_index(z.read('Windows/Content/Paks/Windows/HighwaterFactoryGame-Windows.utoc'))
        payload = {}
        for k in entries:
            with z.open(k) as f:
                payload[k] = hashlib.file_digest(f, 'sha256').hexdigest()
            if k.startswith(('Windows/Resources/', 'Windows/Content/Movies/')) or k.endswith('.md') and k in changes:
                assert payload[k] == digest(P(k[8:])), k
        assert {k for k, v in prior.items() if payload[k] != v} == changes
        receipts = P('docs/classic-8.2.6-receipts.json').read_text()
        for k in payload:
            if k.endswith(('.utoc', '.ucas', '.pak')):
                assert payload[k] in receipts
        print('Verified 109 identical RC7 files, two changed DLLs, one changelog and two new transfer files')
        print(candidate.stat().st_size, digest(candidate))


if __name__ == '__main__':
    check_package(P(sys.argv[1]), P(sys.argv[2]))
