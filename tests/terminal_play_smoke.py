#!/usr/bin/env python3
"""Start and play the terminal build in a UTF-8 pseudo-terminal."""

import errno
import fcntl
import os
import pty
import re
import select
import struct
import subprocess
import sys
import termios
import time


def expect(fd, pattern, description):
    deadline = time.monotonic() + 5
    output = bytearray()
    while deadline > time.monotonic():
        if not select.select([fd], [], [], max(0, deadline - time.monotonic()))[0]:
            break
        try:
            data = os.read(fd, 65536)
        except OSError as error:
            if error.errno != errno.EIO:
                raise
            break
        if not data:
            break
        output.extend(data)
        if re.search(pattern, output):
            return
    raise RuntimeError(f"terminal did not {description}: {bytes(output[-800:])!r}")


def main(binary):
    master, slave = pty.openpty()
    try:
        fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack("HHHH", 42, 120, 0, 0))
        original = termios.tcgetattr(slave)
        env = dict(os.environ, TERM="xterm", LC_ALL="C.UTF-8")
        with subprocess.Popen(
            [binary, "--play", "--quiet"],
            stdin=slave, stdout=slave, stderr=slave, env=env,
        ) as game:
            try:
                braille = rb"\xe2[\xa0-\xa3][\x80-\xbf]"
                expect(master, rb"\x1b\[\?1049h[\s\S]*" + braille, "draw a game frame")
                os.write(master, b"ro ")
                expect(master, braille, "draw another frame after movement and firing")
                os.write(master, b"q")
                expect(master, rb"\x1b\[\?1049l", "restore the main screen on quit")
                if game.wait(timeout=5):
                    raise RuntimeError("terminal game did not exit successfully")
                if termios.tcgetattr(slave) != original:
                    raise RuntimeError("terminal game did not restore the tty settings")
            finally:
                if game.poll() is None:
                    game.kill()
    finally:
        os.close(slave)
        os.close(master)
    print("terminal play smoke test passed")


if __name__ == "__main__":
    main(sys.argv[1])
