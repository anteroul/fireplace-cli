#!/usr/bin/env python3
"""Smoke test: run fireplace in a pseudo-terminal, let it animate, press q.

Passes if the app is still running after a few seconds, has drawn its header,
keeps producing output, and exits with status 0 after receiving 'q'.
"""
import fcntl
import os
import pty
import re
import select
import signal
import struct
import sys
import termios
import time

RUN_SECONDS = 3
QUIT_TIMEOUT = 5
ROWS, COLS = 30, 120


def read_available(fd, until):
    chunks = []
    while time.time() < until:
        r, _, _ = select.select([fd], [], [], 0.1)
        if r:
            try:
                data = os.read(fd, 65536)
            except OSError:  # child closed the pty
                break
            if not data:
                break
            chunks.append(data)
    return b"".join(chunks)


def main():
    exe = sys.argv[1] if len(sys.argv) > 1 else "./fireplace"
    pid, fd = pty.fork()
    if pid == 0:
        os.environ["TERM"] = "xterm-256color"
        os.execv(exe, [exe])

    fcntl.ioctl(fd, termios.TIOCSWINSZ, struct.pack("HHHH", ROWS, COLS, 0, 0))
    os.kill(pid, signal.SIGWINCH)

    out = read_available(fd, time.time() + RUN_SECONDS)

    done, status = os.waitpid(pid, os.WNOHANG)
    if done:
        print(out.decode(errors="replace"))
        sys.exit(f"FAIL: exited early with status {status}")

    os.write(fd, b"q")
    deadline = time.time() + QUIT_TIMEOUT
    while time.time() < deadline:
        out += read_available(fd, time.time() + 0.2)
        done, status = os.waitpid(pid, os.WNOHANG)
        if done:
            break
    else:
        os.kill(pid, signal.SIGKILL)
        sys.exit("FAIL: did not quit within %ds after 'q'" % QUIT_TIMEOUT)

    text = out.decode(errors="replace")
    plain = re.sub(r"\x1b\[[0-9;?]*[ -/]*[@-~]|\x1b[()][0-9A-Za-z]|\x1b.", "", text)
    header = re.search(r"Terminal: [^\r\n]*?\| Shell: \S+", plain)

    print(f"output: {len(out)} bytes")
    print("header:", header.group(0) if header else "(not found)")

    if not header:
        sys.exit("FAIL: header line not drawn")
    if len(out) < 4000:
        sys.exit("FAIL: too little output; animation does not seem to run")
    if not any(c in plain for c in "^/A"):
        sys.exit("FAIL: no flame characters drawn")
    if not os.WIFEXITED(status) or os.WEXITSTATUS(status) != 0:
        sys.exit(f"FAIL: bad exit status {status}")
    print("PASS")


if __name__ == "__main__":
    main()
