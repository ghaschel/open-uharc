"""Version-1 deterministic, portable inputs for original-encoder comparisons."""
import hashlib
from pathlib import Path
import struct


def generate(spec):
    kind = spec["kind"]
    size = spec.get("size", 0)
    if type(size) is not int or not 0 <= size <= 64 * 1024 * 1024:
        raise ValueError("Input size must be between zero and 64 MiB")
    if kind == "cycle":
        return (bytes(range(256)) * ((size + 255) // 256))[:size]
    if kind == "repeat":
        block = bytes.fromhex(spec["hex"])
        if not block:
            raise ValueError("Repeat block must not be empty")
        return (block * ((size + len(block) - 1) // len(block)))[:size]
    if kind == "noise":
        seed = spec.get("seed", 1)
        if type(seed) is not int or not 0 <= seed < 2**64:
            raise ValueError("Seed must be an unsigned 64-bit integer")
        return b"".join(hashlib.sha256(struct.pack("<QQ", seed, i)).digest()
                        for i in range((size + 31) // 32))[:size]
    if kind == "mixed":
        # Compressible records alternate with independently seeded 4 KiB noise.
        result = bytearray()
        for i in range((size + 65535) // 65536):
            phrase = (f"row={i:08d};value=boundary parity;\n".encode() * 4096)[:61440]
            result.extend(phrase)
            result.extend(generate({"kind": "noise", "size": 4096, "seed": i}))
        return bytes(result[:size])
    if kind == "wave":
        channels, bits, frames = spec["channels"], spec["bits"], spec["frames"]
        if channels not in (1, 2) or bits not in (8, 16) or not 0 <= frames <= 1048576:
            raise ValueError("Unsupported PCM dimensions")
        data = bytearray()
        for i in range(frames):
            for ch in range(channels):
                sample = ((i * (13 + ch * 4)) % 32768) - 16384
                data.extend(struct.pack("<h", sample) if bits == 16 else bytes([(sample >> 8) + 128]))
        stride = channels * (bits // 8)
        result = (b"RIFF" + struct.pack("<I", len(data) + 36) + b"WAVEfmt " +
                  struct.pack("<IHHIIHH", 16, 1, channels, 44100, 44100 * stride, stride, bits) +
                  b"data" + struct.pack("<I", len(data)) + data)
    elif kind == "bmp":
        width, height = spec["width"], spec["height"]
        if not 1 <= width <= 2048 or not 1 <= height <= 2048:
            raise ValueError("Unsupported bitmap dimensions")
        data = bytearray()
        for y in range(height):
            for x in range(width):
                data.extend(bytes((x & 255, y & 255, (x + y) & 255)))
            data.extend(bytes((-width * 3) % 4))
        result = (b"BM" + struct.pack("<IHHI", 54 + len(data), 0, 0, 54) +
                  struct.pack("<IiiHHIIiiII", 40, width, height, 1, 24, 0, len(data), 2835, 2835, 0, 0) + data)
    elif kind == "x86":
        if size < 1024:
            raise ValueError("Executable fixture must reach the filter threshold")
        data = bytearray(b"MZ" + bytes(62))
        while len(data) < size:
            offset = len(data)
            data.extend(b"\x90\xe8" + struct.pack("<i", 512 - offset - 6) + b"\x90\x90")
        result = bytes(data[:size])
    else:
        raise ValueError(f"Unknown input generator: {kind}")
    return b"?" + result[1:] if spec.get("near_miss", False) else bytes(result)


def write_pinned(path, contents):
    """Allow repeat generation, but never replace a changed reference silently."""
    path = Path(path)
    if path.exists():
        if path.read_bytes() != contents:
            raise ValueError(f"Existing generated fixture differs: {path}")
    else:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(contents)


def pin_source_hashes(input_sets, root):
    """Keep serialized source pins stable across Python hash randomization."""
    sources = sorted({source for members in input_sets.values() for source in members.values()})
    return {source: hashlib.sha256((root / source).read_bytes()).hexdigest() for source in sources}
