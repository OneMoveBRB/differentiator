"""Exercise the CLI using real files, stdin, stdout and failing streams."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()


def run(*args, data=b"", status=0, output=b""):
    proc = subprocess.run([exe, *args], cwd=work, input=data, capture_output=True, timeout=10)
    if (proc.returncode != status or proc.stdout != output or
            bool(proc.stderr) != bool(status)):
        raise AssertionError((args, proc))


with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    source = work / "input file"
    target = work / "output file"
    source.write_bytes(b"x^2\n")
    run(data=b"x^2\n", output=b"(2*x)\n")
    run("--var", "x", data=b"x*y", output=b"y\n")
    run("--expr", "-x", output=b"(-1)\n")
    run("--expr=x*y", "--var=x", output=b"y\n")
    run("-lvx", "-ex^2", output=b"2 \\cdot x\n")
    run("--expr=--x", output=b"1\n")
    run(f"--input={source}", f"--output={target}")
    assert target.read_bytes() == b"(2*x)\n"
    for flag in ("-h", "--help"):
        proc = subprocess.run([exe, flag], cwd=work, capture_output=True, timeout=10)
        assert proc.returncode == 0 and b"Usage:" in proc.stdout and not proc.stderr

    for args in [("--inp", source), ("--exp=x",), ("--latex=1",), ("--unknown",),
                 ("--expr=x", "-ex"), ("-ll",), ("--output=",), ("--input=",),
                 ("-lh",), ("-h", "-e", "x"), ("--", "extra"), ("-e", "x", "extra")]:
        run(*args, status=2)

    run("-i", source, "-o", target, "-l")
    assert target.read_bytes() == b"2 \\cdot x\n"
    run("-e", "x*y", "-v", "x", "-l", output=b"y\n")
    run("--input", source, output=b"(2*x)\n")
    run("--output", target, "--input", source)
    assert target.read_bytes() == b"(2*x)\n"
    run("--output", target, "--latex", data=b"sqrt(x)")
    assert target.read_bytes() == b"\\frac{1}{2 \\cdot \\sqrt{x}}\n"
    run("--expr", "x", "--output", target)
    assert target.read_bytes() == b"1\n"

    for args in [("--input", source, "--expr", "x"), ("-e", "x", "--input", source),
                 ("--input",), ("--output",), ("--expr",), ("--input", "--latex"),
                 ("--expr", "x", "-e", "x"), ("--input", source, "--input", source),
                 ("--output", target, "--output", source), (source,)]:
        run(*args, status=2)

    for args in [("-d",), ("--dump",), ("-d", "0", "--dump", "1"),
                 ("-i", source, "--expr", "x"), ("-o", "-v", "x"),
                 ("-l", "--latex"), ("--var", "x", "-v", "y"),
                 ("--expr", "--dump", "0")]:
        run(*args, status=2)
    for number in ("", "-1", "4", "2x", "1.5", "999999999999999999999999"):
        run("-e", "x", "-d", number, status=2)

    run("--expr", "x+", "--output", target, status=1)
    run("--input", "missing", "--output", target, status=1)
    run("--output", work, data=b"x", status=1)
    run("--output", "missing/file", data=b"x", status=1)
    run(data=b"", status=1)
    run(data=b"x\0y", status=1)
    run(data=b"x" + b" " * 65535, output=b"1\n")
    run(data=b"x" + b" " * 65536, status=1)
    assert target.read_bytes() == b"1\n"
    run("--input", source, "--output", source)
    assert source.read_bytes() == b"(2*x)\n"

    link = work / "link"
    link.symlink_to(target)
    run("--output", link, data=b"42")
    assert link.is_symlink() and target.read_bytes() == b"0\n"
    assert not list(work.glob(".diff-*"))

    if Path("/dev/full").is_char_device():
        run("--output", "/dev/full", data=b"x", status=1)

    reader, writer = os.pipe()
    os.close(reader)
    with os.fdopen(writer, "wb") as stream:
        proc = subprocess.run([exe, "--expr", "x"], stdout=stream, stderr=subprocess.PIPE)
    assert proc.returncode == 1 and proc.stderr
