#!/usr/bin/env python3
"""Keep the C CLI's inherited SIGPIPE semantics through the Rust entry point."""
import os
from pathlib import Path
import signal
import subprocess
import sys


def main():
    binary = str(Path(sys.argv[1]).resolve(strict=True))
    env = {key: value for key, value in os.environ.items()
           if not key.startswith(('UHA_', 'UHARC_'))}
    for restore, expected in [(True, -signal.SIGPIPE), (False, 0)]:
        # Python ignores SIGPIPE. restore_signals=True resets it in the child;
        # False preserves that ignored disposition. Neither child has a reader.
        read_fd, write_fd = os.pipe()
        os.close(read_fd)
        try:
            result = subprocess.run([binary, '--help'], env=env,
                                    stdin=subprocess.DEVNULL, stdout=write_fd,
                                    stderr=subprocess.PIPE, restore_signals=restore,
                                    timeout=10)
        finally:
            os.close(write_fd)
        assert result.returncode == expected, (restore, expected, result.returncode, result.stderr)
    print('CLI process: default and ignored SIGPIPE dispositions preserved')


if __name__ == '__main__':
    main()
