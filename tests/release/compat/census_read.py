"""The census a built image carries (src/detent_cli/census.hh): the records start<Table> leaves in the
image's census section, `__TEXT,__detent_census` of a 64-bit Mach-O (thin, or each slice of a fat one)
and `.detent_census` of a 64-bit ELF. The standard library only, Python 3.11 (the RPM container's).

  census_read.py lines IMAGE      the union of the records' lines, sorted (`table PROGRAM` included)
  census_read.py sections IMAGE   each census section found: its name, size and records

A section holds records and NUL padding, nothing else, and each record parses whole: `DETENT-CENSUS 1`,
`KIND NAME` lines, `end`. Exit 1 on no section, no record or a malformed one (config_dump.py's FAIL).
"""

from __future__ import annotations

import struct
import sys

MARK = b"DETENT-CENSUS 1\n"
END = b"\nend\n"
KINDS = ("flag", "removed-flag", "command", "positional", "env", "removed-env")
MACHO_NAME = ("__TEXT", "__detent_census")
ELF_NAME = ".detent_census"


class CensusError(Exception):
    pass


def macho(data: bytes, base: int) -> list[tuple[str, bytes]]:
    if struct.unpack_from("<I", data, base)[0] != 0xFEEDFACF:
        raise CensusError("not a 64-bit Mach-O or ELF image")
    ncmds = struct.unpack_from("<I", data, base + 16)[0]
    found = []
    offset = base + 32
    for _ in range(ncmds):
        cmd, size = struct.unpack_from("<II", data, offset)
        if cmd == 0x19:  # LC_SEGMENT_64
            nsects = struct.unpack_from("<I", data, offset + 64)[0]
            for section in range(offset + 72, offset + 72 + nsects * 80, 80):
                name = data[section : section + 16].rstrip(b"\0").decode("latin-1")
                segment = data[section + 16 : section + 32].rstrip(b"\0").decode("latin-1")
                _address, length, file_offset = struct.unpack_from("<QQI", data, section + 32)
                if (segment, name) == MACHO_NAME:
                    found.append((f"{segment},{name}", data[base + file_offset : base + file_offset + length]))
        offset += size
    return found


def elf_sections(data: bytes) -> list[tuple[str, int, int, int]]:
    """Each section of a 64-bit ELF: (name, type, file offset, size)."""
    if data[4] != 2:
        raise CensusError("not a 64-bit ELF")
    order = "<" if data[5] == 1 else ">"
    shoff = struct.unpack_from(order + "Q", data, 0x28)[0]
    shentsize, shnum, shstrndx = struct.unpack_from(order + "HHH", data, 0x3A)

    def header(index: int) -> tuple[int, ...]:
        return struct.unpack_from(order + "IIQQQQIIQQ", data, shoff + index * shentsize)

    if shoff == 0 or shnum == 0:
        return []
    strings = header(shstrndx)[4]
    found = []
    for index in range(shnum):
        name_offset, kind, _flags, _address, offset, size = header(index)[:6]
        name = data[strings + name_offset : data.index(b"\0", strings + name_offset)].decode("latin-1")
        found.append((name, kind, offset, size))
    return found


def elf(data: bytes) -> list[tuple[str, bytes]]:
    return [(name, b"" if kind == 8 else data[offset : offset + size])  # SHT_NOBITS holds no byte
            for name, kind, offset, size in elf_sections(data) if name == ELF_NAME]


def holding(path: str) -> list[str]:
    """The names of the ELF sections that hold a record's text (a diagnosis; none for another format)."""
    with open(path, "rb") as file:
        data = file.read()
    if data[:4] != b"\x7fELF":
        return []
    try:
        return [name for name, kind, offset, size in elf_sections(data)
                if kind != 8 and MARK in data[offset : offset + size]]
    except (struct.error, ValueError, IndexError, CensusError):
        return []


def sections(path: str) -> list[tuple[str, bytes]]:
    """Each census section of the image at PATH."""
    with open(path, "rb") as file:
        data = file.read()
    try:
        if data[:4] == b"\x7fELF":
            return elf(data)
        if data[:4] == b"\xca\xfe\xba\xbe":  # fat: every slice's
            count = struct.unpack_from(">I", data, 4)[0]
            return [found for index in range(count)
                    for found in macho(data, struct.unpack_from(">IIIII", data, 8 + index * 20)[2])]
        return macho(data, 0)
    except (struct.error, ValueError, IndexError) as error:
        raise CensusError(f"a truncated image: {error}") from error


def records(blob: bytes) -> list[list[tuple[str, str]]]:
    """Each record of a section's bytes, strictly: its (KIND, NAME) lines, `table` first."""
    parsed = []
    at = 0
    while at < len(blob):
        if blob[at] == 0:
            at += 1
            continue
        if not blob.startswith(MARK, at):
            raise CensusError(f"byte {at}: {blob[at:at + 24]!r} starts no record")
        end = blob.find(END, at)
        if end < 0:
            raise CensusError(f"byte {at}: a record with no end")
        lines = []
        for raw in blob[at + len(MARK) : end].split(b"\n"):
            kind, _, name = raw.decode("latin-1").partition(" ")
            if kind not in (KINDS if lines else ("table",)) or not name or not all("!" <= c <= "~" for c in name):
                raise CensusError(f"byte {at}: a malformed line {raw!r}")
            lines.append((kind, name))
        if not lines:
            raise CensusError(f"byte {at}: a record with no table")
        parsed.append(lines)
        at = end + len(END)
    return parsed


def census(path: str) -> tuple[set[str], set[tuple[str, str]]]:
    """The image's census: its records' programs and the union of their (KIND, NAME) lines."""
    found = sections(path)
    if not found:
        raise CensusError("no census section")
    programs: set[str] = set()
    lines: set[tuple[str, str]] = set()
    for _name, blob in found:
        for record in records(blob):
            programs.add(record[0][1])
            lines.update(record[1:])
    if not programs:
        raise CensusError("no census record")
    return programs, lines


def main(argv: list[str]) -> int:
    if len(argv) != 3 or argv[1] not in ("lines", "sections"):
        print(__doc__, file=sys.stderr)
        return 2
    try:
        if argv[1] == "sections":
            for name, blob in sections(argv[2]):
                print(f"{name}: {len(blob)} bytes, {len(records(blob))} records")
            return 0
        programs, lines = census(argv[2])
    except (CensusError, OSError) as error:
        print(f"FAIL census: {argv[2]}: {error}")
        return 1
    for line in sorted({("table", program) for program in programs} | lines):
        print(" ".join(line))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
