"""Only accept the explicitly documented Linux birthtime partial result."""
import sys


def successful_metadata_result(result):
    if result.returncode == 0:
        return True
    output = result.stdout.decode(errors='replace') if isinstance(result.stdout, bytes) else result.stdout
    errors = result.stderr.decode(errors='replace') if isinstance(result.stderr, bytes) else result.stderr
    warnings = [line for line in output.splitlines() if line.startswith('Metadata warning:')]
    # Fixtures are small: suppression must not hide an unrelated failure.
    return (sys.platform.startswith('linux') and result.returncode == 2 and warnings and
            not errors and 'Further metadata warnings suppressed' not in output and
            all(': birthtime: creation time cannot be restored' in line for line in warnings) and
            '0 failed, 0 different' in output)
