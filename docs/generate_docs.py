#!/usr/bin/env python3
"""Extract cabinet documentation symbols from src/app/main.c."""

import argparse
import ast
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src/app/main.c"
BEGIN = "<!-- BEGIN GENERATED CABINET INSTRUCTIONS -->"
END = "<!-- END GENERATED CABINET INSTRUCTIONS -->"

ITEMS = (
    ("tank_movement", "Tank movement (dual flight sticks)"),
    ("firing", "Firing"),
    ("radar", "Radar and status warnings"),
    ("cover", "Cover and obstacles"),
    ("scoring", "Scoring and bonus tanks"),
)


def extract(name, source):
    pattern = re.compile(
        rf"const char cbzone_doc_{name}\[\]\s*=\s*((?:\s*\"(?:\\.|[^\"\\])*\"\s*)+);"
    )
    match = pattern.search(source)
    if not match:
        raise SystemExit(f"missing cbzone_doc_{name} in {SOURCE}")
    literals = re.findall(r'\"(?:\\.|[^\"\\])*\"', match.group(1))
    return "".join(ast.literal_eval(literal) for literal in literals)


def generated(values, markdown):
    notice = "Run `make docs` after editing the cbzone_doc_* symbols in src/app/main.c."
    if markdown:
        lines = [BEGIN, f"<!-- {notice} -->", "## Original cabinet player instructions", "",
                 "The original upright printed these instructions on its periscope housing and",
                 "bezel. They are retained as cabinet reference material rather than displayed",
                 "over the game.", ""]
        lines.extend(f"- **{label}.** {values[name]}" for name, label in ITEMS)
    else:
        lines = [BEGIN, "Original cabinet player instructions",
                 "------------------------------------",
                 "The original upright printed these instructions on its periscope housing and",
                 "bezel. They are retained as cabinet reference material rather than displayed",
                 "over the game.", ""]
        for name, label in ITEMS:
            lines.extend((label, f"  {values[name]}"))
    lines.append(END)
    return "\n".join(lines)


def replace_section(path, section):
    old = path.read_text()
    pattern = re.compile(re.escape(BEGIN) + r".*?" + re.escape(END), re.S)
    if not pattern.search(old):
        raise SystemExit(f"generated-doc markers missing from {path}")
    return pattern.sub(section, old)


def roff_escape(text):
    return text.replace("\\", r"\\").replace("-", r"\-")


def manpage(values):
    lines = [
        '.TH CBZONE 6 "November 2026" "CBZone" "Games Manual"',
        ".SH NAME", "cbzone \\- vector tank game", ".SH SYNOPSIS",
        ".B cbzone", "[options]", ".SH DESCRIPTION",
        "CBZone is a Battlezone-derived vector tank game.",
        ".SH ORIGINAL CABINET PLAYER INSTRUCTIONS",
        "The original upright printed these instructions on its periscope housing and bezel.",
    ]
    for name, label in ITEMS:
        lines.extend((".TP", f".B {roff_escape(label)}", roff_escape(values[name])))
    lines.extend((
        ".SH OPTIONS", ".TP", ".B \\-p, \\--play", "Use free-drive practice mode.",
        ".TP", ".B \\-original", "Restore Atari-style encounter progression.",
        ".TP", ".B \\-quiet", "Disable game audio.",
        ".TP", ".B \\-nofullscreen", "Run in a window.",
        ".TP", ".B \\--help", "Print a concise help summary.",
        ".SH SEE ALSO", ".BR more (1)", "",
    ))
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    source = SOURCE.read_text()
    values = {name: extract(name, source) for name, _ in ITEMS}
    outputs = {
        ROOT / "README.md": replace_section(ROOT / "README.md", generated(values, True)),
        ROOT / "docs/legacy/cbzone.help": replace_section(
            ROOT / "docs/legacy/cbzone.help", generated(values, False)
        ),
    }
    stale = [path for path, content in outputs.items()
             if not path.exists() or path.read_text() != content]
    if args.check:
        if stale:
            raise SystemExit("generated documentation is stale: " +
                             ", ".join(str(path.relative_to(ROOT)) for path in stale))
        return
    for path, content in outputs.items():
        path.write_text(content)
    manual = ROOT / "docs/_build/man/cbzone.6"
    manual.parent.mkdir(parents=True, exist_ok=True)
    manual.write_text(manpage(values))


if __name__ == "__main__":
    main()
