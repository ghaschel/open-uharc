"""Independent byte-level comparison of legacy UHARC 0.6 containers.

Password streams do not depend on archive creation time. Compare their stored
ciphertext without decrypting or excluding it. Decoders validate contents in the
integration harness; this module validates framing and the header checksum.
"""
from dataclasses import dataclass
import hashlib
import zlib


HEADER_FIELDS = {
    "creation_time": (4, 2), "creation_date": (6, 2), "flags": (8, 1),
    "family": (9, 1), "order": (10, 1), "directories": (11, 2),
    "unpacked_bytes": (13, 4), "packed_bytes": (17, 4), "members": (21, 3),
    "names_unpacked_bytes": (24, 3), "names_packed_bytes": (27, 3),
    "attributes_packed_bytes": (30, 3), "contents_checksum": (33, 2),
    "attributes_checksum": (35, 2), "header_checksum": (37, 2),
}
NORMALIZED_FIELDS = ("creation_time", "creation_date", "header_checksum")


def sha256(data):
    return hashlib.sha256(data).hexdigest()


@dataclass
class Archive:
    raw: bytes
    header: dict
    regions: dict
    offsets: dict

    @property
    def normalized(self):
        return b"".join(self.regions.values())


def parse_archive(raw):
    if len(raw) < 39 or raw[:4] != b"UHA\x06":
        raise ValueError("Expected a plain UHARC 0.6 archive (SFX/v0.4 are out of scope)")
    header = bytearray(raw[:39])
    for i in range(31):
        header[4 + i] ^= (raw[37] + i * i) & 255
    fields = {name: int.from_bytes(header[start:start + length], "little")
              for name, (start, length) in HEADER_FIELDS.items()}
    if zlib.crc32(header[4:35]) & 65535 != fields["header_checksum"]:
        raise ValueError("Invalid header checksum")
    if fields["flags"] & ~7:
        raise ValueError("Native metadata extension or unknown flags; use --metadata=off")
    if fields["members"] == 0:
        raise ValueError("Expected at least one file member")
    sizes = {"payload": fields["packed_bytes"], "crc_table": 4 * fields["members"],
             "names": fields["names_packed_bytes"],
             "attributes": fields["attributes_packed_bytes"]}
    if 39 + sum(sizes.values()) != len(raw):
        raise ValueError("Declared container regions do not exactly cover the archive")
    for name in NORMALIZED_FIELDS:
        start, length = HEADER_FIELDS[name]
        header[start:start + length] = bytes(length)
    regions, offsets = {"header": bytes(header)}, {"header": 0}
    cursor = 39
    for name, size in sizes.items():
        offsets[name] = cursor
        regions[name] = raw[cursor:cursor + size]
        cursor += size
    return Archive(raw, fields, regions, offsets)


def compare_bytes(left, right):
    first = next((i for i, (a, b) in enumerate(zip(left, right)) if a != b), None)
    if first is None and len(left) != len(right):
        first = min(len(left), len(right))
    result = {"equal": first is None, "left_bytes": len(left), "right_bytes": len(right),
              "left_sha256": sha256(left), "right_sha256": sha256(right),
              "first_difference": first}
    if first is not None:
        start = max(0, first - 8)
        result.update(context_start=start, left_hex=left[start:first + 9].hex(),
                      right_hex=right[start:first + 9].hex())
    return result


def compare_archives(left, right):
    regions = {}
    for name in left.regions:
        row = compare_bytes(left.regions[name], right.regions[name])
        row.update(left_offset=left.offsets[name], right_offset=right.offsets[name])
        if row["first_difference"] is not None:
            row["left_archive_offset"] = left.offsets[name] + row["first_difference"]
            row["right_archive_offset"] = right.offsets[name] + row["first_difference"]
        regions[name] = row
    return {
        "exact_archive_equal": left.raw == right.raw,
        "normalized_archive_equal": left.normalized == right.normalized,
        "left_normalized_sha256": sha256(left.normalized),
        "right_normalized_sha256": sha256(right.normalized),
        "payload_equal": regions["payload"]["equal"],
        "header_differences": {name: {"left": left.header[name], "right": right.header[name]}
                               for name in HEADER_FIELDS if name not in NORMALIZED_FIELDS
                               and left.header[name] != right.header[name]},
        "regions": regions,
    }
