"""Run from the project root after make. Uses only the Python standard library."""
from collections import Counter, deque
from math import log2
from pathlib import Path
import random
import re
import struct
import subprocess
import tempfile
import zlib


def packed(bits):
    bits += '0' * (-len(bits) % 8)
    return bytes(int(bits[i:i+8], 2) for i in range(0, len(bits), 8))


def reference(data, words):
    tokens = re.findall(rb'[a-zA-Z]{1,255}|.', data, re.S) if words else list(data)
    counts = Counter(tokens)
    keys = list(counts) if words else sorted(counts)
    # We sort the leaves once. Merged weights arrive in increasing or equal order.
    leaves = deque(sorted((counts[x], i, x) for i, x in enumerate(keys)))
    parents = deque()

    def take():
        if leaves and (not parents or leaves[0] < parents[0]):
            return leaves.popleft()
        return parents.popleft()

    for i in range(len(keys) - 1):
        a, b = take(), take()
        parents.append((a[0] + b[0], len(keys) + i, (a[2], b[2])))

    codes = {}

    def visit(node, path):
        if isinstance(node, tuple):
            return '0' + visit(node[0], path + '0') + visit(node[1], path + '1')
        codes[node] = path or '0'
        if words:
            return '1' + f'{len(node):08b}' + ''.join(f'{x:08b}' for x in node)
        return '1' + f'{node:08b}'

    tree = visit(take()[2], '') if keys else ''
    bits = ''.join(codes[x] for x in tokens)
    stats = 'n/a'
    if len(keys) >= 2:
        entropy = sum(f * log2(len(tokens) / f) for f in counts.values()) / len(tokens)
        average = len(bits) / len(tokens)
        if not entropy - 1e-10 <= average < entropy + 1:
            raise AssertionError((entropy, average))
        stats = f'{entropy:.5f}/{average:.5f}'
    payload = packed(tree) + packed(bits)
    mode = 2 if words else 1
    if len(payload) >= len(data):
        mode, payload = 0, data
    return struct.pack('<4sBQI', b'HUFC', mode, len(data), zlib.crc32(data)) + payload, stats, codes


def cases():
    yield 'empty', b''
    yield 'one', b'a'
    yield 'repeat', b'a' * 1000
    yield 'all256', bytes(range(256))
    yield 'abra', b'abracadabra'
    yield 'cat', b'the cat ' * 500
    yield 'long', b'x' * 600 + b' '
    yield 'Urdu', ('یہ اردو زبان ہے۔\n' * 100).encode()
    rng = random.Random(12345)
    yield 'random', bytes(rng.randrange(256) for _ in range(100000))
    for name in ('GPL-3', 'MPL-2.0', 'Apache-2.0'):
        path = Path('/usr/share/common-licenses') / name
        if path.exists():
            yield name, path.read_bytes()
        else:
            print('SKIP', path)


def verify(folder):
    source, archive, restored = (folder / x for x in ('in', 'archive', 'restored'))
    print('case input archive(mode) ratio H/L per symbol, byte then word')
    for name, data in cases():
        source.write_bytes(data)
        row = [name, str(len(data))]
        for words in (False, True):
            expected, stats, codes = reference(data, words)
            if data and not words:
                # Even when the file is stored raw, show still gives us the byte codes.
                report = subprocess.check_output(['./huff', 'show', source], text=True)
                table = report.split('=== Code Table ===\n')[1].splitlines()
                actual = [line.rsplit(' : ', 1)[1] for line in table]
                if actual != [codes[x] for x in sorted(codes)]:
                    raise AssertionError((name, 'byte code table'))
            cmd = ['./huff', 'compress'] + (['--words'] if words else [])
            result = subprocess.check_output(cmd + [source, archive], text=True)
            ratio = f'{len(expected)*100/len(data):.2f}%' if data else 'n/a'
            if archive.read_bytes() != expected or ratio not in result:
                raise AssertionError((name, words, 'encoding or ratio'))
            subprocess.check_call(['./huff', 'decompress', archive, restored],
                                  stdout=subprocess.DEVNULL)
            if restored.read_bytes() != data:
                raise AssertionError((name, words, 'decoding'))
            row.extend([f'{len(expected)}({expected[4]})', ratio, stats])
            archive.unlink()
            restored.unlink()
        print(*row)


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        verify(Path(tmp))
