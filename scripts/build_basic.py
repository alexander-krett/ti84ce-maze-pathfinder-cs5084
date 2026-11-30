#!/usr/bin/env python3
"""Package the PATHBAS TI-BASIC source as one editable TI-84 Plus CE program."""

import argparse
from pathlib import Path
import re
import struct


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/basic/PATHBAS.tibasic"

# TI-83-family token values for the commands used by PATHBAS.
TOKENS = {
    "->": "04", "@": "EB", "{": "08", "}": "09", "(": "10", ")": "11",
    ",": "2B", "=": "6A", "<": "6B", ">": "6C", "<=": "6D",
    ">=": "6E", "!=": "6F", "+": "70", "-": "71", "*": "82",
    "/": "83", "^": "F0", "and": "40", "or": "3C",
    "Func": "76", "Float": "69", "AxesOff": "7E09", "GridOff": "7E0B",
    "Full": "75", "CoordOff": "7E05",
    "PlotsOff": "EA", "FnOff": "97", "BackgroundOff": "EF64",
    "Xmin": "630A", "Xmax": "630B", "Ymin": "630C", "Ymax": "630D",
    "dim(": "B5", "Fill(": "E2", "Lbl": "D6", "Goto": "D7",
    "Repeat": "D2", "getKey": "AD", "If": "CE", "Then": "CF",
    "Else": "D0", "End": "D4", "For(": "D3", "While": "D1",
    "ClrDraw": "85", "Line(": "9C", "Text(": "93", "TextColor(": "EF67",
    "seq(": "23", "sub(": "BB0C", "not(": "B8", "remainder(": "EF32",
    "startTmr": "EF0B", "checkTmr(": "EF02", "max(": "19", "min(": "1A",
    "abs(": "B2", "int(": "B1", "sqrt(": "BC", "DelVar": "BB54",
    "ClrHome": "E1", "Disp": "DE", "Stop": "D9", "sum(": "B6", "Pxl-On(": "A1", "Pxl-Off(": "A2",
}
LEXER = re.compile(
    r'"[A-Z0-9* ]*"|\s+|'
    + "|".join(re.escape(token) for token in sorted(TOKENS, key=len, reverse=True))
    + r"|[A-Z0-9]"
)


def tokenize(source):
    program = bytearray()
    for number, line in enumerate(source.splitlines(), start=1):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        offset = 0
        while offset < len(line):
            match = LEXER.match(line, offset)
            if match is None:
                raise ValueError(f"line {number}: unsupported token at {line[offset:]!r}")
            token = match[0]
            offset = match.end()
            if token.isspace():
                continue
            if token.startswith('"'):
                program.append(0x2A)
                program.extend(
                    {" ": 0x29, "*": 0x82}.get(char, ord(char)) for char in token[1:-1]
                )
                program.append(0x2A)
            elif token in TOKENS:
                program.extend(bytes.fromhex(TOKENS[token]))
            else:
                program.extend(token.encode("ascii"))
        program.append(0x3F)
    return bytes(program)


def program_file(program):
    payload = struct.pack("<H", len(program)) + program
    entry = struct.pack("<HHB8sBBH", 13, len(payload), 5, b"PATHBAS", 0, 0,
                        len(payload)) + payload
    header = b"**TI83F*\x1a\x0a\x00" + bytes(42) + struct.pack("<H", len(entry))
    return header + entry + struct.pack("<H", sum(entry) & 0xFFFF)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "dist/ti-basic/PATHBAS.8xp")
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(program_file(tokenize(SOURCE.read_text(encoding="ascii"))))
    print(args.output)


if __name__ == "__main__":
    main()
