"""Compare clean baseline and working-tree builds at the same absolute path."""

import filecmp
import os
import platform
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    baseline, make = sys.argv[1:]
    root = Path(subprocess.check_output(
        ["git", "rev-parse", "--show-toplevel"], text=True).strip())
    host = {"Darwin": "macos", "Linux": "linux"}.get(platform.system())
    if host is None:
        raise SystemExit("Binary comparison is supported on macOS and Linux.")
    variants = [("terminal", "mono")]
    if host == "macos":
        variants += [("native", view) for view in ("mono", "stereo", "anaglyph")]

    files = subprocess.check_output(
        ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
        cwd=root).split(b"\0")
    with tempfile.TemporaryDirectory(prefix="cbzn-binary-check-") as temp:
        temp = Path(temp)
        source = temp / "source"
        source.mkdir()
        archive = temp / "baseline.tar"
        subprocess.run(["git", "archive", "-o", archive, baseline],
                       cwd=root, check=True)
        subprocess.run(["tar", "-xf", archive, "-C", source], check=True)

        def build(backend, view):
            subprocess.run(
                [make, "-s", "build", f"PLATFORM={host}", f"BACKEND={backend}",
                 f"VIEW={view}"], cwd=source, check=True, close_fds=False)
            directory = source / "_build" / host / backend / view
            binary = directory / "cbzn"
            return binary if binary.is_file() else directory / "cbzone"

        for backend, view in variants:
            shutil.copyfile(build(backend, view), temp / f"{backend}-{view}")
        source.rename(temp / "baseline")
        source.mkdir()
        for entry in sorted(set(files) - {b""}):
            relative = Path(os.fsdecode(entry))
            original = root / relative
            if original.is_file() or original.is_symlink():
                destination = source / relative
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(original, destination, follow_symlinks=False)

        failures = []
        for backend, view in variants:
            candidate = build(backend, view)
            if filecmp.cmp(temp / f"{backend}-{view}", candidate, shallow=False):
                print(f"{backend}/{view}: byte-for-byte identical", flush=True)
            else:
                failures.append(f"{backend}/{view}")
        if failures:
            raise SystemExit("Binary comparison failed against "
                             f"{baseline}: {', '.join(failures)}")


if __name__ == "__main__":
    main()
