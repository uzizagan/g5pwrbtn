#!/usr/bin/env python3
"""Verify control flow through the host-only wrapper mock, not SDK ABI."""
import os
import subprocess
import sys

checks = 0

def run(args, expected_rc, reads, methods, extra=None):
    global checks
    env = {k:v for k,v in os.environ.items() if not k.startswith("MOCK_")}
    env.update(extra or {})
    p = subprocess.run([sys.argv[1]] + args, env=env, text=True,
                       capture_output=True, timeout=5)
    assert p.returncode == expected_rc, p.stdout + p.stderr
    lines = p.stdout.splitlines()
    assert sum(line.endswith("MOCK_READ") for line in lines) == reads, p.stdout
    assert [line for line in lines if line.startswith("MOCK_METHOD=")] == [
        "MOCK_METHOD=" + method for method in methods], p.stdout
    if reads and methods:
        assert p.stdout.index("POWER_BUTTON_COMPLETE") < p.stdout.index("MOCK_METHOD"), p.stdout
    checks += 1

run([], 0, 0, [])
run(["--unknown"], 5, 0, [])
run(["--selftest"], 0, 0, [])
run(["--button-test"], 0, 4, [])
run(["--display-test"], 0, 0, ["0x407","0x408"])
run(["--wake-display"], 0, 0, ["0x408"])
run(["--button-display-test"], 0, 4, ["0x407","0x408"])
run(["--button-display"], 0, 4, ["0x407"])
run(["--button-display"], 10, 0, [], {"MOCK_WRONG_MODEL":"1"})
run(["--button-display"], 10, 1, [], {"MOCK_READ_FAIL":"1"})
run(["--button-display"], 5, 50, [], {"MOCK_IDLE":"1"})
run(["--button-display"], 5, 0, [], {"MOCK_CANCEL":"1"})
run(["--display-test"], 10, 0, [], {"MOCK_NO_INTUITION":"1"})
run(["--display-test"], 10, 0, [], {"MOCK_NO_SCREEN":"1"})
run(["--display-test"], 10, 0, [], {"MOCK_NO_MONITOR":"1"})
run(["--display-test"], 5, 0, [], {"MOCK_CANCEL":"1"})
run(["--wake-display"], 0, 0, ["0x408"], {"MOCK_WRONG_MODEL":"1"})
print(f"OK: {checks} wrapper scenarios, mocked SMU + Intuition only")
