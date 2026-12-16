"""Host-only mock of the standalone monitor program; no real display or SMU."""
import os
import subprocess
import sys

checks = 0

def run(args, expected_rc, methods, extra=None):
    global checks
    env = {k:v for k,v in os.environ.items() if not k.startswith("MOCK_")}
    env.update(extra or {})
    p = subprocess.run([sys.argv[1]] + args, env=env, text=True,
                       capture_output=True, timeout=5)
    assert p.returncode == expected_rc, p.stdout + p.stderr
    assert "MOCK_READ" not in p.stdout, p.stdout
    assert [line for line in p.stdout.splitlines()
            if line.startswith("MOCK_METHOD=")] == [
        "MOCK_METHOD=" + method for method in methods], p.stdout
    checks += 1

run([], 0, [])
run(["--unknown"], 5, [])
run(["--test"], 0, ["0x407", "0x408"])
run(["--off"], 0, ["0x407"])
run(["--wake"], 0, ["0x408"])
run(["--test"], 10, [], {"MOCK_NO_INTUITION":"1"})
run(["--test"], 10, [], {"MOCK_NO_SCREEN":"1"})
run(["--test"], 10, [], {"MOCK_NO_MONITOR":"1"})
run(["--off"], 5, [], {"MOCK_CANCEL":"1"})
run(["--wake"], 0, ["0x408"], {"MOCK_CANCEL":"1"})
print(f"OK: {checks} standalone monitor scenarios, mock Intuition only")
