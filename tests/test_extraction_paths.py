#!/usr/bin/env python3
"""Absolute archive paths stay under the target; parent traversal is rejected."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from test_directory_metadata import writer_library, wrap


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    args = parser.parse_args()
    env = {k: v for k, v in os.environ.items()
           if k != 'UHARC_OPT' and not k.startswith('UHA_')}
    with tempfile.TemporaryDirectory(prefix='uha_extract_paths_') as temp:
        work = Path(temp)
        library = writer_library(work, None)
        cases = [
            (b'/absolute/safe.txt', 'absolute/safe.txt'),
            (b'C:\\absolute\\safe.txt', 'absolute/safe.txt'),
            (b'normal/sub/safe.txt', 'normal/sub/safe.txt'),
            (b'../../escaped.txt', None),
            (b'/../escaped.txt', None),
            (b'C:\\..\\escaped.txt', None),
            (b'sub/../../escaped.txt', None),
        ]
        outside = work / 'original'
        outside.mkdir()
        sentinel = outside / 'unchanged.txt'
        sentinel.write_bytes(b'Keep the source untouched')
        cases.append((str(sentinel).encode(), str(sentinel).lstrip('/')))
        for index, (stored, expected) in enumerate(cases):
            archive = work / f'case-{index}.uha'
            archive.write_bytes(wrap(library, [stored], 1))
            target = work / f'output-{index}'
            result = subprocess.run([str(args.binary.resolve()), 'x', '-y', '-d0',
                                     f'-t{target}', str(archive)], cwd=work, env=env,
                                    capture_output=True, text=True)
            actual = {p.relative_to(target).as_posix() for p in target.rglob('*') if p.is_file()}
            if expected is None:
                assert result.returncode != 0 and not actual, (stored, result, actual)
            else:
                assert result.returncode == 0 and actual == {expected}, (stored, result, actual)
            assert not (work / 'escaped.txt').exists()
            assert sentinel.read_bytes() == b'Keep the source untouched'
    print('Extraction paths: absolute rebasing, source preservation and traversal rejection passed')


if __name__ == '__main__':
    main()
