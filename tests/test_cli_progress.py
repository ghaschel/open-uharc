#!/usr/bin/env python3
"""Check real live CLI output, quiet mode, and final archive statistics."""
import argparse
import errno
import os
from pathlib import Path
import pty
import random
import re
import select
import subprocess
import tempfile
import time


def run_terminal(command, cwd, env):
    master, slave = pty.openpty()
    process = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.DEVNULL,
                               stdout=slave, stderr=slave)
    os.close(slave)
    chunks = []
    live_updates = []
    deadline = time.monotonic() + 90
    try:
        while True:
            if time.monotonic() >= deadline:
                raise TimeoutError("CLI progress test timed out")
            ready, _, _ = select.select([master], [], [], 0.2)
            if not ready:
                continue
            try:
                data = os.read(master, 65536)
            except OSError as error:
                if error.errno == errno.EIO:
                    break
                raise
            if not data:
                break
            chunks.append(data)
            if process.poll() is None:
                live_updates.extend(re.findall(rb'Compressing ALZ[^\r\n]*?(\d+\.\d+)%', data))
        status = process.wait(timeout=5)
    finally:
        os.close(master)
        if process.poll() is None:
            process.kill()
            process.wait()
    return status, b''.join(chunks).decode(errors='replace'), live_updates


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    args = parser.parse_args()
    binary = str(args.binary.resolve())
    env = {k: v for k, v in os.environ.items()
           if k != 'UHARC_OPT' and not k.startswith('UHA_')}
    with tempfile.TemporaryDirectory(prefix='uha_progress_') as temp:
        work = Path(temp)
        data = random.Random(188).randbytes(4 * 1024 * 1024)
        (work / 'input.bin').write_bytes(data)
        status, text, updates = run_terminal(
            [binary, 'a', '-m3', '-d2', '-y', 'live.uha', 'input.bin'], work, env)
        assert status == 0, text
        assert any(0 < float(value) < 100 for value in updates), (
            'No intermediate ALZ percentage arrived while the process was running', text[-2000:])
        assert '0%99%' not in text, text
        assert 'MiB/s' in text and 'elapsed' in text, text
        assert f'{len(data)} bytes' in text, text
        assert f"{(work / 'live.uha').stat().st_size} bytes" in text, text
        assert re.search(r'Completed successfully \([1-9]\d*\.\d+ sec\)|'
                         r'Completed successfully \(0\.(?!0+ sec)[0-9]+ sec\)', text), text
        subprocess.run([binary, 't', '-d0', 'live.uha'], cwd=work, env=env, check=True)

        (work / 'tiny.txt').write_bytes(b'progress test\n' * 30)
        status, quiet, _ = run_terminal(
            [binary, 'a', '-m3', '-d0', '-y', 'quiet.uha', 'tiny.txt'], work, env)
        assert status == 0 and quiet == '', quiet
        result = subprocess.run([binary, 'a', '-m3', '-y', 'pipe.uha', 'tiny.txt'],
                                cwd=work, env=env, capture_output=True)
        assert result.returncode == 0, result.stdout + result.stderr
        assert b'\r' not in result.stdout and b'\x1b' not in result.stdout, result.stdout
        assert b'Completed successfully' in result.stdout, result.stdout
    print('CLI progress: live intermediate updates, measured statistics, quiet mode and clean piped output passed')


if __name__ == '__main__':
    main()
