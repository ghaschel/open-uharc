"""Validate native packages, smoke-test shipped bytes and publish immutable assets."""
import argparse
import hashlib
import json
import os
import re
import struct
import subprocess
import tarfile
import tempfile
import zipfile
from pathlib import Path

TARGETS = {'x86_64-pc-windows-msvc': ('windows-x86_64', 'uharc.exe', '.zip'),
           'aarch64-apple-darwin': ('macos-arm64', 'uharc', '.tar.gz')}
DOCS = {'README.md': 'README.md', 'FORMAT.md': 'docs/format.md',
        'THIRD-PARTY-NOTICES.md': 'THIRD-PARTY-NOTICES.md'}

def require(condition, message):
    if not condition:
        raise ValueError(message)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def run(args, cwd=None, capture=False):
    return subprocess.run([str(a) for a in args], cwd=cwd, check=True,
                          text=True, stdout=subprocess.PIPE if capture else None,
                          timeout=900).stdout

def workspace_version(root):
    text = (root / 'Cargo.toml').read_text().split('[workspace.package]', 1)[1].split('\n[', 1)[0]
    return re.search(r'^version = "([0-9]+\.[0-9]+\.[0-9]+)"$', text, re.M).group(1)

def asset_name(target, version):
    label, _, suffix = TARGETS[target]
    return 'uharc-v' + version + '-' + label + suffix

def pe_imports(data):
    require(len(data) >= 64 and data[:2] == b'MZ', 'not a PE executable')
    offset = struct.unpack_from('<I', data, 60)[0]
    require(data[offset:offset + 6] == b'PE\0\0\x64\x86', 'not Windows AMD64')
    require(len(data) >= offset + 24 + 128, 'truncated PE header')
    sections = struct.unpack_from('<H', data, offset + 6)[0]
    size = struct.unpack_from('<H', data, offset + 20)[0]
    optional = offset + 24
    require(struct.unpack_from('<H', data, optional)[0] == 0x20b, 'not PE32+')
    start = optional + size
    def position(rva):
        for i in range(sections):
            at = start + i * 40
            virtual_size, address, raw_size, raw_offset = struct.unpack_from('<IIII', data, at + 8)
            if address <= rva < address + max(virtual_size, raw_size):
                result = raw_offset + rva - address
                require(result < len(data), 'invalid PE RVA')
                return result
        raise ValueError('unmapped PE RVA')
    import_rva = struct.unpack_from('<I', data, optional + 120)[0]
    if not import_rva:
        return []
    at = position(import_rva)
    names = []
    for _ in range(1024):
        fields = struct.unpack_from('<IIIII', data, at)
        if not any(fields):
            return sorted(names)
        name = position(fields[3])
        end = data.index(b'\0', name)
        names.append(data[name:end].decode('ascii'))
        at += 20
    raise ValueError('unterminated PE imports')

def bundle_members(path):
    if path.suffix == '.zip':
        with zipfile.ZipFile(path) as archive:
            names = archive.namelist()
            require(len(set(names)) == len(names), 'duplicate ZIP member')
            require(all(not x.is_dir() for x in archive.infolist()), 'unexpected ZIP directory')
            return {n: archive.read(n) for n in names}
    with tarfile.open(path, 'r:gz') as archive:
        entries = archive.getmembers()
        require(all(m.isfile() for m in entries), 'nonregular tar member')
        require(len({m.name for m in entries}) == len(entries), 'duplicate tar member')
        require(all(m.mode == (0o755 if m.name == 'uharc' else 0o644) for m in entries), 'wrong tar permissions')
        return {m.name: archive.extractfile(m).read() for m in entries}

def verify_bundle(path, target, root, version):
    path, root = Path(path), Path(root)
    require(target in TARGETS, 'unsupported release target')
    require(path.name == asset_name(target, version), 'wrong release asset name/version')
    executable = TARGETS[target][1]
    members = bundle_members(path)
    require(set(members) == {executable, *DOCS}, 'unexpected or missing package members')
    for name, source in DOCS.items():
        require(members[name] == (root / source).read_bytes(), 'stale packaged document: ' + name)
    data = members[executable]
    imports = []
    if target.startswith('x86_64'):
        imports = pe_imports(data)
        require(not any(n.lower().startswith(('vcruntime', 'msvcp', 'ucrtbase', 'api-ms-win-crt-')) for n in imports), 'Windows package requires a redistributable CRT')
    else:
        require(data[:8] == b'\xcf\xfa\xed\xfe\x0c\x00\x00\x01', 'not macOS ARM64')
    return dict(binary_sha256=sha(data), archive_sha256=sha(path.read_bytes()), members=sorted(members), imports=imports)

def validate(root):
    version = workspace_version(root)
    tag = os.environ.get('GITHUB_REF', '')
    if tag.startswith('refs/tags/'):
        require(tag == 'refs/tags/v' + version, 'tag and Cargo version disagree')
    commit = run(['git', 'rev-parse', 'HEAD'], root, True).strip()
    require(commit == os.environ.get('GITHUB_SHA', commit), 'checkout differs from workflow SHA')
    run(['git', 'fetch', '--no-tags', 'origin', 'main'], root)
    run(['git', 'merge-base', '--is-ancestor', commit, 'FETCH_HEAD'], root)
    require((root / 'docs/release-notes' / ('v' + version + '.md')).is_file(), 'missing release notes')
    if 'GITHUB_OUTPUT' in os.environ:
        with open(os.environ['GITHUB_OUTPUT'], 'a') as out:
            out.write('version=' + version + '\n')
    print('Validated release source', version, commit)

def smoke(root, directory, target):
    version = workspace_version(root)
    path = directory / asset_name(target, version)
    identity = verify_bundle(path, target, root, version)
    expected = directory.joinpath('sha256sums.txt').read_text().strip()
    require(expected == identity['archive_sha256'] + '  ' + path.name, 'package checksum file mismatch')
    members = bundle_members(path)
    results = []
    with tempfile.TemporaryDirectory(prefix='uharc-release-') as temporary:
        work = Path(temporary)
        binary = work / TARGETS[target][1]
        binary.write_bytes(members[binary.name])
        binary.chmod(0o755)
        source = work / 'source'
        (source / 'nested').mkdir(parents=True)
        payloads = {'source/hello world.txt': b'Native release round trip\0\n' * 128,
                    'source/nested/caf\u00e9.bin': bytes(range(256)) * 8}
        for name, data in payloads.items():
            (work / name).write_bytes(data)
        def reset_times():
            for name in [*payloads, 'source/nested', 'source']:
                os.utime(work / name, (1700000000, 1700000000))
        def cli(*args):
            result = subprocess.run([str(binary), *args], cwd=work, stdin=subprocess.DEVNULL,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=90)
            require(result.returncode == 0, 'packaged executable failed: ' + repr(args) + '\n' + result.stdout.decode(errors='replace'))
            results.append(dict(args=list(args), exit_code=result.returncode))
            return result.stdout
        cli('--help')
        for method in ['m0', 'mr', 'mw', 'mz', 'mx', 'm1', 'm2', 'm3']:
            for metadata in ['off', 'on']:
                name = method + '-' + metadata + '.uha'
                reset_times()
                cli('a', '-y', '-d0', '-r', '-pr', '-' + method, '--metadata=' + metadata, name, 'source')
                cli('t', '-d0', name)
                cli('l', '-d0', name)
                destination = work / (method + '-' + metadata)
                for repeat in range(2):
                    cli('x', '-y', '-d0', name, '-t' + str(destination))
                    actual = {p.relative_to(destination).as_posix(): p.read_bytes() for p in destination.rglob('*') if p.is_file()}
                    require(actual == payloads, 'extracted contents/paths differ')
                    for p in destination.rglob('*'):
                        if p.is_file():
                            p.chmod(0o644)
                results.append(dict(method=method, metadata=metadata, tree_verified=True))
        if tuple(map(int, version.split('.'))) >= (0, 2, 0):
            require(cli('--version').decode().strip() == 'Open UHARC ' + version, 'binary version mismatch')
            for verb in ['create', 'extract', 'list', 'verify']:
                require(b'Usage:' in cli(verb, '--help'), 'missing contextual help')
            cli('help', 'legacy')
            cli('self-test')
            def normalized(data):
                data = bytearray(data)
                key = data[37]
                for i in range(31):
                    data[4 + i] ^= (key + i * i) & 255
                data[4:8] = bytes(4)
                data[37:39] = bytes(2)
                return data
            for method, level, legacy in [('store', None, 'm0'), ('rle', None, 'mr'),
                    ('lz78', None, 'mw'), ('lzp', None, 'mz'), ('ppm', None, 'mx'),
                    ('alz', 'fast', 'm1'), ('alz', 'normal', 'm2'), ('alz', 'best', 'm3')]:
                for metadata in ['off', 'on']:
                    name = 'modern-' + legacy + '-' + metadata + '.uha'
                    levels = ['--level', level] if level else []
                    reset_times()
                    cli('create', name, 'source', '--recursive', '--method', method,
                        '--metadata=' + metadata, '--quiet', *levels)
                    # Extended metadata records capture live filesystem access times.
                    # Compare wire bytes with metadata off; exercise both modes below.
                    if metadata == 'off':
                        require(normalized((work / name).read_bytes()) == normalized((work / (legacy + '-' + metadata + '.uha')).read_bytes()),
                                'modern/legacy archive bytes differ: ' + legacy)
                    cli('verify', name, '--quiet')
                    cli('list', name, '--names-only')
                    destination = work / ('modern-' + legacy + '-' + metadata)
                    for repeat in range(2):
                        cli('extract', name, '--directory', str(destination), '--overwrite=always', '--quiet')
                        actual = {p.relative_to(destination).as_posix(): p.read_bytes() for p in destination.rglob('*') if p.is_file()}
                        require(actual == payloads, 'modern extracted contents/paths differ')
                        for p in destination.rglob('*'):
                            if p.is_file(): p.chmod(0o644)
            (work / 'inputs.lst').write_text('"source/hello world.txt"\n"source/nested/café.bin"\n', encoding='utf-8')
            cli('create', 'filtered.uha', '--files-from=inputs.lst', '--exclude=*.bin', '--method=store', '--metadata=off')
            cli('extract', 'filtered.uha', '--directory=filtered', '--flatten', '--overwrite=never')
            require({p.name: p.read_bytes() for p in (work / 'filtered').rglob('*') if p.is_file()} ==
                    {'hello world.txt': payloads['source/hello world.txt']}, 'filter/flatten differs')
            (work / '-café.txt').write_bytes(b'explicit removal')
            cli('create', 'move.uha', '--method=store', '--metadata=off', '--remove-sources', '--', '-café.txt')
            require(not (work / '-café.txt').exists() and (source / 'hello world.txt').exists(), 'source removal differs')
            cli('verify', 'move.uha')
            cli('extract', 'move.uha', '--directory=moved')
            require((work / 'moved/-café.txt').read_bytes() == b'explicit removal', 'moved file differs')
    report = dict(status='pass', version=version, target=target,
                  source_commit=run(['git', 'rev-parse', 'HEAD'], root, True).strip(),
                  source_dirty=run(['git', 'status', '--porcelain'], root, True).strip(),
                  runner_os=os.environ.get('RUNNER_OS', os.name),
                  **identity, commands=results)
    (directory / 'smoke.json').write_text(json.dumps(report, indent=2) + '\n')
    print('Packaged executable passed native release checks:', target)

def publish_visibility(tag, is_draft):
    # Retrying an already-public older tag must not move the Latest pointer.
    if is_draft:
        run(['gh', 'release', 'edit', tag, '--draft=false', '--latest'])

def publish(root, artifacts):
    version = workspace_version(root)
    require(os.environ.get('GITHUB_REF') == 'refs/tags/v' + version, 'publication requires matching tag event')
    commit = run(['git', 'rev-parse', 'HEAD'], root, True).strip()
    tag = 'v' + version
    require(run(['git', 'rev-parse', tag + '^{commit}'], root, True).strip() == commit, 'tag commit mismatch')
    assets = []
    for target, (label, _, _) in TARGETS.items():
        folder = artifacts / ('release-' + label)
        path = folder / asset_name(target, version)
        identity = verify_bundle(path, target, root, version)
        proof = json.loads((folder / 'smoke.json').read_text())
        require(proof['status'] == 'pass' and proof['source_dirty'] == '' and proof['source_commit'] == commit and proof['target'] == target and proof['version'] == version, 'native smoke provenance mismatch')
        require(all(proof[k] == identity[k] for k in identity), 'native smoke asset identity mismatch')
        assets.append(path)
    sums = artifacts / 'sha256sums.txt'
    sums.write_text(''.join(sha(p.read_bytes()) + '  ' + p.name + '\n' for p in sorted(assets)))
    assets.append(sums)
    found = subprocess.run(['gh', 'release', 'view', tag, '--json', 'tagName'], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if found.returncode:
        run(['gh', 'release', 'create', tag, '--draft', '--verify-tag', '--title', 'Open UHARC ' + version,
             '--notes-file', root / 'docs/release-notes' / (tag + '.md')])
    existing = json.loads(run(['gh', 'release', 'view', tag, '--json', 'assets,isDraft'], capture=True))
    names = {a['name'] for a in existing['assets']}
    for path in assets:
        if path.name not in names:
            run(['gh', 'release', 'upload', tag, path])
    with tempfile.TemporaryDirectory(prefix='uharc-download-') as temporary:
        for path in assets:
            run(['gh', 'release', 'download', tag, '--pattern', path.name, '--dir', temporary])
            require((Path(temporary) / path.name).read_bytes() == path.read_bytes(), 'existing/downloaded asset differs: ' + path.name)
    publish_visibility(tag, existing['isDraft'])
    print('Published and download-verified', tag)

def tap(root, artifacts, checkout):
    version = workspace_version(root)
    path = artifacts / asset_name('aarch64-apple-darwin', version)
    identity = verify_bundle(path, 'aarch64-apple-darwin', root, version)
    formula = checkout / 'Formula/open-uharc.rb'
    if formula.exists():
        previous = re.search(r'/download/v([0-9]+\.[0-9]+\.[0-9]+)/', formula.read_text())
        require(previous is not None, 'unknown existing formula version')
        require(tuple(map(int, previous.group(1).split('.'))) <= tuple(map(int, version.split('.'))), 'refusing tap downgrade')
    text = (root / 'templates/open-uharc.rb.tmpl').read_text().replace('{{VERSION}}', version).replace('{{SHA256}}', identity['archive_sha256'])
    formula.write_text(text)

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('operation', choices=['validate', 'smoke', 'publish', 'tap'])
    parser.add_argument('--root', type=Path, default=Path.cwd())
    parser.add_argument('--directory', type=Path, default=Path('dist'))
    parser.add_argument('--target', choices=TARGETS)
    parser.add_argument('--tap', type=Path)
    args = parser.parse_args()
    if args.operation == 'validate': validate(args.root.resolve())
    elif args.operation == 'smoke': smoke(args.root.resolve(), args.directory.resolve(), args.target)
    elif args.operation == 'publish': publish(args.root.resolve(), args.directory.resolve())
    else: tap(args.root.resolve(), args.directory.resolve(), args.tap.resolve())
