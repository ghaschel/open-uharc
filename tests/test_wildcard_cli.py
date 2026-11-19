#!/usr/bin/env python3
"""Native collection keeps dots literal; * and directory inputs include all names."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile
from metadata_test_support import successful_metadata_result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    args = parser.parse_args()
    command = [str(args.binary.resolve())]
    env = {k: v for k, v in os.environ.items() if not k.startswith(('UHA_', 'UHARC_'))}
    files = {
        'Demo.app/Contents/MacOS/Demo': b'extensionless launcher\n',
        'Demo.app/Contents/_CodeSignature/CodeResources': b'signature resources\n',
        'Demo.app/Contents/PkgInfo': b'APPL????',
        'Demo.app/Contents/Resources/LICENSE': b'license\n',
        'Demo.app/Contents/Resources/readme.txt': b'read me\n',
        'Demo.app/Contents/Resources/cafe.txt': b'cafe\n',
        'Demo.app/Contents/Resources/日本語-🍡': b'UTF-8 filename\n',
        'Demo.app/Contents/Info.plist': b'plist\n',
    }
    dotted = {k: files[k] for k in (
        'Demo.app/Contents/Resources/readme.txt',
        'Demo.app/Contents/Resources/cafe.txt',
        'Demo.app/Contents/Info.plist')}
    cases = [
        ('directory', ['Demo.app'], files),
        ('literal-dot', ['Demo.app/*.*'], dotted),
        ('star', ['Demo.app/*'], files),
        ('extension', ['Demo.app/*.txt'], {k: files[k] for k in (
            'Demo.app/Contents/Resources/readme.txt', 'Demo.app/Contents/Resources/cafe.txt')}),
        ('exclude-extension', ['Demo.app/*.*', '!*.txt'],
         {'Demo.app/Contents/Info.plist': files['Demo.app/Contents/Info.plist']}),
    ]
    failures = []
    with tempfile.TemporaryDirectory(prefix='uha_wildcard_') as temp:
        root = Path(temp)
        for name, data in files.items():
            path = root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)

        def run(*arguments):
            result = subprocess.run(command + list(arguments), cwd=root, env=env,
                                    input=b'', capture_output=True, timeout=60)
            assert successful_metadata_result(result), (arguments, result.stdout, result.stderr)

        for label, inputs, expected in cases:
            try:
                archive = label + '.uha'
                run('a', '-m0', '-pr', '-r+', '-y', archive, *inputs)
                target = root / label
                target.mkdir()
                run('x', '-y', '-t' + label, archive)
                actual = {p.relative_to(target).as_posix(): p.read_bytes()
                          for p in target.rglob('*') if p.is_file()}
                assert actual == expected, ('missing', sorted(expected.keys() - actual.keys()),
                                            'extra', sorted(actual.keys() - expected.keys()))
                print('PASS', label)
            except AssertionError as error:
                failures.append(label)
                print('FAIL', label, error)
        try:
            target = root / 'selected'
            target.mkdir()
            run('x', '-y', '-tselected', 'directory.uha', '*.*')
            actual = {p.relative_to(target).as_posix(): p.read_bytes()
                      for p in target.rglob('*') if p.is_file()}
            assert actual == files, ('missing', sorted(files.keys() - actual.keys()))
            print('PASS extraction-mask')
        except AssertionError as error:
            failures.append('extraction-mask')
            print('FAIL extraction-mask', error)
    print(f'Wildcard CLI: {6 - len(failures)}/6 passed')
    return bool(failures)


if __name__ == '__main__':
    raise SystemExit(main())
