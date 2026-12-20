"""Run against the actual executable on both Windows and Linux."""
import os
from pathlib import Path
import stat
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()


def run(*args, fail=False):
    result = subprocess.run([exe, *args], capture_output=True, timeout=15)
    expected = 1 if fail else 0
    if result.returncode != expected:
        raise AssertionError((args, result.returncode, result.stderr))


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    source = root / "input café.bin"
    archive = root / "compressed 文件.huf"
    output = root / "restored bytes.bin"
    for data in (b"", bytes(range(256)), b"abracadabra", b"the cat " * 500,
                 bytes(range(256)) * 4100):
        source.write_bytes(data)
        for options in ([], ["--words"]):
            run("compress", *options, source, archive)
            if data == b"abracadabra" and not options:
                assert archive.read_bytes() == bytes.fromhex(
                    "48554643010b00000000000000b7f9ea17584b1d9162b9006e8adc")
            run("decompress", archive, output)
            assert output.read_bytes() == data

    source.write_bytes(b"hello world")
    run("show", source)
    run("compress", source, source, fail=True)
    assert source.read_bytes() == b"hello world"
    archive.write_bytes(b"broken")
    output.write_bytes(b"keep")
    run("decompress", archive, output, fail=True)
    if os.name == "nt" or os.geteuid() != 0:
        output.chmod(stat.S_IREAD)
        try:
            run("compress", source, output, fail=True)
        finally:
            output.chmod(stat.S_IREAD | stat.S_IWRITE)
    assert output.read_bytes() == b"keep"
    assert not list(root.glob(".huff-*"))
