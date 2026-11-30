"""Read CBZN project metadata and target declarations for Make until cfig provides this query."""

import argparse
import re
from pathlib import Path

try:
    import tomllib
except ModuleNotFoundError:
    raise SystemExit("cfig requires Python 3.11 or later; set CFIG_PYTHON in Make")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--version", action="store_true",
                        help="print the project release version")
    args = parser.parse_args()

    try:
        with args.manifest.open("rb") as source:
            manifest = tomllib.load(source)
        if args.version:
            version = manifest["project"]["version"]
            if not isinstance(version, str) or not re.fullmatch(
                r"(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)\.(?:0|[1-9][0-9]*)", version
            ):
                raise ValueError("expected [project].version in MAJOR.MINOR.PATCH form")
            print(version)
            return

        targets = manifest["targets"]
        if not isinstance(targets, dict) or not targets:
            raise ValueError("expected a nonempty [targets] table")

        configurations = {}
        for name, target in targets.items():
            if not re.fullmatch(r"[a-z0-9][a-z0-9-]*", name):
                raise ValueError(f"{name}: invalid target name")
            fields = [target.get(key) for key in ("platform", "port", "view")]
            if any(not isinstance(value, str) or
                   not re.fullmatch(r"[a-z0-9][a-z0-9-]*", value)
                   for value in fields):
                raise ValueError(f"{name}: expected platform, port and view identifiers")
            configuration = "/".join(fields)
            if configuration in configurations.values():
                raise ValueError(f"{name}: duplicate target configuration {configuration}")
            configurations[name] = configuration
    except (OSError, ValueError, KeyError, AttributeError) as error:
        parser.exit(1, f"cfig: {args.manifest}: {error}\n")

    print(" ".join(f"{name}={value}" for name, value in configurations.items()))


if __name__ == "__main__":
    main()
