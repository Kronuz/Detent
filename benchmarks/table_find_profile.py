#!/usr/bin/env python3
"""Profiles single-stepped lookups (`table_find_bench trace`, x86-64 macOS) without hardware counters.

    table_find_profile.py TRACE...    each TRACE the OUT prefix a trace wrote (TRACE.bin, TRACE.json)

Per lookup, from the find's entry to its return: instructions, conditional branches (taken), calls,
loads and stores, and the distinct 64-byte lines they touch outside the stack. A branch site's
expected mispredictions are its executions times its minority direction's share over the traced
lookups (a bias predictor's floor; random keys leave a binary search's branches near half). Instructions
are attributed to the innermost source line (llvm-symbolizer) or the library symbol (dladdr). Prints one
JSON line per trace and a table of where its instructions go.
"""

from __future__ import annotations

import collections
import json
import re
import shutil
import statistics
import struct
import subprocess
import sys
from pathlib import Path

LLVM = Path("/usr/local/opt/llvm/bin")
REGS = ["rip", "rax", "rbx", "rcx", "rdx", "rdi", "rsi", "rbp", "rsp"] + [f"r{i}" for i in range(8, 16)]
STEP = struct.Struct("<17Q16s")
WIDE = {"e" + r[1:]: r for r in REGS[1:9]} | {f"r{i}d": f"r{i}" for i in range(8, 16)}
MEMORY = re.compile(r"(-?(?:0x[0-9a-f]+|\d+))?\((%\w+)?(?:,(%\w+)(?:,(\d))?)?\)")
SIZE = {"b": 1, "w": 2, "l": 4, "q": 8}


def tool(name: str) -> str:
    path = LLVM / name
    return str(path) if path.exists() else (shutil.which(name) or name)


def nop_length(code: bytes) -> int:
    """The length of a `0f 1f /0` nop (with 0x66 and 0x2e prefixes) from its ModRM, SIB and displacement."""
    prefixes = len(code) - len(code.lstrip(b"\x66\x2e"))
    modrm = code[prefixes + 2]
    mod, rm = modrm >> 6, modrm & 7
    sib = mod != 3 and rm == 4
    disp = 1 if mod == 1 else 4 if mod == 2 or (mod == 0 and rm == 5) else 0
    if sib and mod == 0 and code[prefixes + 3] & 7 == 5:
        disp = 4
    return prefixes + 3 + sib + disp


def decode(code: bytes) -> tuple[str, str, int]:
    """The first instruction of `code`: mnemonic, operands, length."""
    text = " ".join(f"0x{b:02x}" for b in code)
    out = subprocess.run(
        [tool("llvm-mc"), "--disassemble", "-triple=x86_64-apple-darwin", "-show-encoding"],
        input=text,
        capture_output=True,
        text=True,
        check=True,
    ).stdout
    for line in out.splitlines():
        if "encoding:" not in line:
            continue
        asm, encoding = line.split("# encoding:")
        parts = asm.strip().split(None, 1)
        # A relative branch re-encodes with a fixup (`A` bytes, maybe a shorter form): size it by opcode.
        length = len(encoding.strip().strip("[]").split(","))
        if 0x70 <= code[0] <= 0x7F or code[0] == 0xEB:
            length = 2
        elif code[0] == 0x0F and 0x80 <= code[1] <= 0x8F:
            length = 6
        elif code[0] in (0xE8, 0xE9):
            length = 5
        elif code.lstrip(b"\x66\x2e")[:2] == b"\x0f\x1f":  # a long nop re-encodes without its zero displacement
            length = nop_length(code)
        return parts[0], parts[1] if len(parts) > 1 else "", length
    raise ValueError(f"cannot decode {text}")


def register(name: str, regs: dict[str, int]) -> int:
    name = name.lstrip("%")
    return regs[WIDE.get(name, name)]


def accesses(mnemonic: str, operands: str, regs: dict[str, int], after: int) -> list[tuple[int, int]]:
    """(address, size) of each memory operand."""
    if mnemonic.startswith(("lea", "nop")):
        return []
    size = 32 if "ymm" in operands else 16 if "xmm" in operands else 0
    if not size:
        suffix = mnemonic[-1]
        size = SIZE.get(mnemonic[4], 8) if mnemonic.startswith(("movz", "movs")) else SIZE.get(suffix, 8)
    out = []
    for match in MEMORY.finditer(operands):
        disp, base, index, scale = match.groups()
        at = int(disp, 0) if disp else 0
        if base == "%rip":
            at += after
        elif base:
            at += register(base, regs)
        if index:
            at += register(index, regs) * int(scale or 1)
        out.append((at & (2**64 - 1), size))
    if mnemonic.startswith(("push", "call")):
        out.append((regs["rsp"] - 8, 8))
    if mnemonic.startswith(("pop", "ret")):
        out.append((regs["rsp"], 8))
    return out


def symbolize(image: str, addresses: list[int]) -> dict[int, str]:
    if not addresses:
        return {}
    out = subprocess.run(
        [tool("llvm-symbolizer"), f"--obj={image}", "--output-style=JSON", "--inlining"],
        input="\n".join(hex(a) for a in addresses),
        capture_output=True,
        text=True,
        check=False,
    ).stdout
    names = {}
    for line, address in zip(out.splitlines(), addresses):
        frames = json.loads(line).get("Symbol") or [{}]
        top = frames[0]
        where = f"{Path(top.get('FileName', '?')).name}:{top.get('Line', 0)}"
        names[address] = f"{where} {top.get('FunctionName', '?')[:60]}"
    return names


def profile(prefix: Path) -> None:
    meta = json.loads(Path(f"{prefix}.json").read_text())
    raw = Path(f"{prefix}.bin").read_bytes()
    steps = [STEP.unpack_from(raw, i) for i in range(0, len(raw), STEP.size)]
    decoded: dict[int, tuple[str, str, int]] = {}
    code: dict[int, bytes] = {}
    for step in steps:
        if step[0] not in decoded:
            decoded[step[0]] = decode(step[17])
            code[step[0]] = step[17]
    image, slide = meta["image"], meta["slide"]
    symbols = {int(k): v for k, v in meta["symbols"].items()}
    mine = sorted(rip for rip in decoded if symbols.get(rip, [""])[0] == image)
    lines = symbolize(image, [rip - slide for rip in mine])
    where = {rip: lines.get(rip - slide, "?") for rip in mine}
    for rip in decoded:
        if rip not in where:
            library, name, _ = symbols.get(rip, ["?", "?", 0])
            where[rip] = f"{Path(library).name} {name}"
    per = collections.defaultdict(list)
    sites = collections.defaultdict(lambda: [0, 0])  # rip: executions, taken
    by_line = collections.Counter()
    mis_sized = collections.Counter()  # (where, instruction, bytes, decoded length, step to the next rip)
    finds = 0
    for begin, end in meta["spans"]:
        span = steps[begin:end]
        start = next((i for i, s in enumerate(span) if s[0] == meta["find"]), None)
        if start is None:
            continue
        finds += 1
        counts = collections.Counter()
        touched, depth = set(), 0
        for i in range(start, len(span)):
            rip = span[i][0]
            regs = dict(zip(REGS, span[i][:17]))
            mnemonic, operands, length = decoded[rip]
            after = rip + length
            following = span[i + 1][0] if i + 1 < len(span) else None
            counts["instructions"] += 1
            control = mnemonic.startswith(("j", "call", "ret"))
            counts["length_errors"] += 0
            if not control and following is not None and following != after:
                counts["length_errors"] += 1
                mis_sized[where[rip], f"{mnemonic} {operands}", code[rip].hex(), length, following - rip] += 1
            by_line[where[rip]] += 1
            if mnemonic.startswith("j") and not mnemonic.startswith("jmp"):
                taken = following != after
                counts["branches"] += 1
                counts["taken"] += taken
                sites[rip][0] += 1
                sites[rip][1] += taken
            for at, size in accesses(mnemonic, operands, regs, after):
                counts["memory"] += 1
                if abs(at - regs["rsp"]) > 1 << 16:  # the stack's lines are always hot
                    touched.update(range(at >> 6, ((at + size - 1) >> 6) + 1))
            if mnemonic.startswith("call"):
                counts["calls"] += 1
                depth += 1
            elif mnemonic.startswith("ret"):
                if depth == 0:
                    break
                depth -= 1
        counts["lines"] = len(touched)
        for key, value in counts.items():
            per[key].append(value)
    rate = {rip: taken / runs for rip, (runs, taken) in sites.items()}
    mispredicts = sum(runs * min(rate[rip], 1 - rate[rip]) for rip, (runs, _) in sites.items()) / max(finds, 1)
    summary = {
        "case": f"{meta['kind']}/{meta['shape']}",
        "name": "absent" if meta["absent"] else "present",
        "finds": finds,
        **{k: round(statistics.mean(v), 1) for k, v in sorted(per.items())},
        "expected_mispredicts": round(mispredicts, 2),
    }
    print("profile " + json.dumps(summary))
    for line, count in by_line.most_common(14):
        print(f"  {count / max(finds, 1):7.1f}  {line}")
    for (line, instruction, raw_code, length, step), count in mis_sized.most_common(5):
        print(f"  length_error {count / max(finds, 1):.2f}/find {line}: {instruction} [{raw_code}] {length} -> {step}")


if __name__ == "__main__":
    for arg in sys.argv[1:]:
        profile(Path(arg))
