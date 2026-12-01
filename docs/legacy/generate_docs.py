#!/usr/bin/env python3
"""Build the transitional CBZN manpage and check the cabinet particle."""

import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CABINET_HELP = Path("docs/psym/parts/cabinet_help.md")


def manpage():
    lines = [
        '.TH CBZN 6 "November 2026" "CBZN" "Games Manual"',
        ".SH NAME", r"cbzn \- vector tank game", ".SH SYNOPSIS",
        ".B cbzn", "[options]", ".SH DESCRIPTION",
        "CBZN is a Battlezone-derived vector tank game.",
    ]
    lines.extend((
        ".SH OPTIONS", ".TP", r".B \-p, \-\-play", "Use free-drive practice mode.",
        ".TP", r".B \-\-original", "Restore Atari-style encounter progression.",
        ".TP", r".B \-q, \-\-quiet", "Disable game audio.",
        ".TP", r".B \-h, \-\-help", "Print a concise help summary.",
        ".SH SEE ALSO", ".BR more (1)", "",
    ))
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    if not (ROOT / CABINET_HELP).read_text().strip():
        raise SystemExit(f"empty documentation particle: {CABINET_HELP}")
    if f"]({CABINET_HELP})" not in (ROOT / "README.md").read_text():
        raise SystemExit(f"README.md is missing the link to {CABINET_HELP}")
    if args.check:
        return

    manual = ROOT / "docs/_build/man/cbzn.6"
    manual.parent.mkdir(parents=True, exist_ok=True)
    manual.write_text(manpage())


if __name__ == "__main__":
    main()
