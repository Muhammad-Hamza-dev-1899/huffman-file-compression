#!/usr/bin/env bash
set -euo pipefail
trap 'echo "Failed at line $LINENO: $BASH_COMMAND" >&2' ERR

HUFF="${HUFF:-./huff}"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

check_size() {
    local file="$1"
    local expected="$2"
    local actual
    actual=$(wc -c < "$file")
    if [ "$actual" -ne "$expected" ]; then
        echo "FAIL: $file expected $expected bytes, got $actual bytes" >&2
        exit 1
    fi
}

check_roundtrip() {
    local name="$1"
    local input="$2"
    local expected_byte_size="${3:-}"
    local expected_word_size="${4:-}"
    local compressed_byte="$TMP_DIR/${name}_byte.huf"
    local restored_byte="$TMP_DIR/${name}_byte.out"
    local compressed_word="$TMP_DIR/${name}_word.huf"
    local restored_word="$TMP_DIR/${name}_word.out"

    "$HUFF" compress "$input" "$compressed_byte" > "$TMP_DIR/${name}_byte.log"
    if [ -n "$expected_byte_size" ]; then
        check_size "$compressed_byte" "$expected_byte_size"
    fi
    "$HUFF" decompress "$compressed_byte" "$restored_byte" > /dev/null
    if ! cmp -s "$input" "$restored_byte"; then
        echo "FAIL: byte round-trip output differs for $name" >&2
        cmp "$input" "$restored_byte" >&2 || true
        exit 1
    fi

    "$HUFF" compress --words "$input" "$compressed_word" > "$TMP_DIR/${name}_word.log"
    if [ -n "$expected_word_size" ]; then
        check_size "$compressed_word" "$expected_word_size"
    fi
    "$HUFF" decompress "$compressed_word" "$restored_word" > /dev/null
    if ! cmp -s "$input" "$restored_word"; then
        echo "FAIL: word round-trip output differs for $name" >&2
        cmp "$input" "$restored_word" >&2 || true
        exit 1
    fi
}

echo "=== Byte and Word Mode Expected Sizes and Round-Trips ==="

: > "$TMP_DIR/empty.bin"
check_roundtrip "empty" "$TMP_DIR/empty.bin" 17 17
grep -q "Ratio *: n/a" "$TMP_DIR/empty_byte.log"
grep -q "Ratio *: n/a" "$TMP_DIR/empty_word.log"
empty_crc_hex=$(od -An -tx1 -j 13 -N 4 -v "$TMP_DIR/empty_byte.huf" | tr -s ' \n' ' ' | sed 's/^ //;s/ $//')
if [ "$empty_crc_hex" != "00 00 00 00" ]; then
    echo "FAIL: empty CRC header mismatch: got $empty_crc_hex" >&2
    exit 1
fi

printf '123456789' > "$TMP_DIR/digits.bin"
"$HUFF" compress "$TMP_DIR/digits.bin" "$TMP_DIR/digits.huf" > /dev/null
digits_crc_hex=$(od -An -tx1 -j 13 -N 4 -v "$TMP_DIR/digits.huf" | tr -s ' \n' ' ' | sed 's/^ //;s/ $//')
if [ "$digits_crc_hex" != "26 39 f4 cb" ]; then
    echo "FAIL: 123456789 CRC header mismatch: expected 26 39 f4 cb, got $digits_crc_hex" >&2
    exit 1
fi

printf 'a' > "$TMP_DIR/one_a.bin"
check_roundtrip "one_a" "$TMP_DIR/one_a.bin" 18 18

python3 -c "import sys; sys.stdout.buffer.write(b'a' * 1000)" > "$TMP_DIR/a1000.bin"
check_roundtrip "a1000" "$TMP_DIR/a1000.bin" 144 511

python3 -c "import sys; sys.stdout.buffer.write(bytes(range(256)))" > "$TMP_DIR/all256.bin"
check_roundtrip "all256" "$TMP_DIR/all256.bin" 273 273

printf 'abracadabra' > "$TMP_DIR/abra.bin"
check_roundtrip "abra" "$TMP_DIR/abra.bin" 27 28
abra_hex=$(od -An -tx1 -v "$TMP_DIR/abra_byte.huf" | tr -s ' \n' ' ' | sed 's/^ //;s/ $//')
expected_abra_hex="48 55 46 43 01 0b 00 00 00 00 00 00 00 b7 f9 ea 17 58 4b 1d 91 62 b9 00 6e 8a dc"
if [ "$abra_hex" != "$expected_abra_hex" ]; then
    echo "FAIL: abracadabra hex mismatch" >&2
    echo "Expected: $expected_abra_hex" >&2
    echo "Actual  : $abra_hex" >&2
    exit 1
fi

python3 -c "import sys; sys.stdout.buffer.write(b'the cat ' * 500)" > "$TMP_DIR/thecat.bin"
check_roundtrip "thecat" "$TMP_DIR/thecat.bin" 1275 403

python3 -c "import sys; sys.stdout.buffer.write(b'x' * 600 + b' ')" > "$TMP_DIR/x600.bin"
check_roundtrip "x600" "$TMP_DIR/x600.bin" 96 368

python3 -c "import sys, random; r = random.Random(12345); sys.stdout.buffer.write(bytes(r.randrange(256) for _ in range(100000)))" > "$TMP_DIR/random100k.bin"
check_roundtrip "random100k" "$TMP_DIR/random100k.bin"

python3 -c 'import sys; text = ("یہ اردو زبان کا ایک ٹیسٹ جملہ ہے جس میں مختلف الفاظ اور حروف شامل ہیں۔\n" * 20).encode("utf-8"); sys.stdout.buffer.write(text)' > "$TMP_DIR/urdu.txt"
check_roundtrip "urdu" "$TMP_DIR/urdu.txt"

if [ -f /usr/share/common-licenses/GPL-3 ]; then
    check_roundtrip "gpl3" "/usr/share/common-licenses/GPL-3"
fi

echo "Byte + word round-trips: all passed"

echo "=== Damaged Input and Truncation Checks ==="

expect_fail() {
    local desc="$1"
    shift
    local exit_code=0
    set +e
    timeout 10 "$@" > /dev/null 2> "$TMP_DIR/err.log"
    exit_code=$?
    set -e
    if [ "$exit_code" -ne 1 ]; then
        echo "FAIL: expected exit code 1 for $desc, got $exit_code" >&2
        cat "$TMP_DIR/err.log" >&2 || true
        exit 1
    fi
    if ! grep -q "^Input error:" "$TMP_DIR/err.log"; then
        echo "FAIL: expected 'Input error:' message for $desc" >&2
        cat "$TMP_DIR/err.log" >&2 || true
        exit 1
    fi
}

expect_fail_msg() {
    local desc="$1"
    local expected_msg="$2"
    shift 2
    expect_fail "$desc" "$@"
    if ! grep -Fq "$expected_msg" "$TMP_DIR/err.log"; then
        echo "FAIL: expected error containing '$expected_msg' for $desc" >&2
        cat "$TMP_DIR/err.log" >&2 || true
        exit 1
    fi
}

# Wrong signature
printf 'BAD!\x01\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00' > "$TMP_DIR/bad_sig.huf"
expect_fail_msg "wrong signature" "Invalid file signature" "$HUFF" decompress "$TMP_DIR/bad_sig.huf" "$TMP_DIR/should_not_exist.out"
if [ -e "$TMP_DIR/should_not_exist.out" ]; then
    echo "FAIL: output file created on failed decompress" >&2
    exit 1
fi

# Unknown mode
printf 'HUFC\x09\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00' > "$TMP_DIR/bad_mode.huf"
expect_fail_msg "unknown mode" "Unknown compression mode" "$HUFF" decompress "$TMP_DIR/bad_mode.huf" "$TMP_DIR/should_not_exist2.out"
if [ -e "$TMP_DIR/should_not_exist2.out" ]; then
    echo "FAIL: output file created on unknown mode" >&2
    exit 1
fi

# Huge claimed original size (must fail cleanly without allocating claimed size)
printf 'HUFC\x01\xff\xff\xff\xff\xff\xff\xff\xff\x00\x00\x00\x00\x80' > "$TMP_DIR/huge_size.huf"
expect_fail "huge claimed size" "$HUFF" decompress "$TMP_DIR/huge_size.huf" "$TMP_DIR/should_not_exist3.out"

# Mode 0 with mismatched payload length
printf 'HUFC\x00\x05\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00abc' > "$TMP_DIR/bad_mode0.huf"
expect_fail_msg "mode 0 length mismatch" "Damaged stored file" "$HUFF" decompress "$TMP_DIR/bad_mode0.huf" "$TMP_DIR/should_not_exist4.out"

# Zero-length symbol in word mode: tree starts with leaf bit 1 followed by length 0x00 -> 0x80 0x00
printf 'HUFC\x02\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x80\x00' > "$TMP_DIR/zero_word.huf"
expect_fail_msg "zero-length symbol in word tree" "zero-length symbol" "$HUFF" decompress "$TMP_DIR/zero_word.huf" "$TMP_DIR/should_not_exist5.out"

# Word symbol longer than claimed original size (claims 2 bytes, single-symbol leaf is "abcd")
python3 -c '
import struct, sys, zlib
# Header: HUFC mode=2 size=2 crc=crc32(b"ab")
hdr = b"HUFC\x02\x02\x00\x00\x00\x00\x00\x00\x00" + struct.pack("<I", zlib.crc32(b"ab") & 0xFFFFFFFF)
# Tree: 1 (leaf) + 8-bit len (4) + "abcd" -> pack bits MSB first
bits = "1" + format(4, "08b") + "".join(format(b, "08b") for b in b"abcd")
while len(bits) % 8 != 0:
    bits += "0"
tree = bytes(int(bits[i:i+8], 2) for i in range(0, len(bits), 8))
data = b"\x00"
sys.stdout.buffer.write(hdr + tree + data)
' > "$TMP_DIR/overshoot.huf"
expect_fail_msg "decoded output exceeds original size" "exceeds stated original size" "$HUFF" decompress "$TMP_DIR/overshoot.huf" "$TMP_DIR/should_not_exist6.out"

# Every single-bit flip across all 27 bytes of abracadabra compressed file (216 flips)
abra_len=$(wc -c < "$TMP_DIR/abra_byte.huf")
byte_pos=0
while [ "$byte_pos" -lt "$abra_len" ]; do
    bit_pos=0
    while [ "$bit_pos" -lt 8 ]; do
        python3 -c "
import sys
data = bytearray(open('$TMP_DIR/abra_byte.huf', 'rb').read())
data[$byte_pos] ^= (1 << $bit_pos)
open('$TMP_DIR/bitflip.huf', 'wb').write(data)
"
        rm -f "$TMP_DIR/bitflip.out"
        expect_fail "bit flip at byte $byte_pos bit $bit_pos" "$HUFF" decompress "$TMP_DIR/bitflip.huf" "$TMP_DIR/bitflip.out"
        if [ -e "$TMP_DIR/bitflip.out" ]; then
            echo "FAIL: output created on bit flip byte=$byte_pos bit=$bit_pos" >&2
            exit 1
        fi
        bit_pos=$((bit_pos + 1))
    done
    byte_pos=$((byte_pos + 1))
done

# Extra bytes appended after compressed data (CRC still matches "abracadabra")
cp "$TMP_DIR/abra_byte.huf" "$TMP_DIR/extra_bytes.huf"
printf '\x00\x01' >> "$TMP_DIR/extra_bytes.huf"
expect_fail_msg "extra trailing bytes" "extra trailing bytes" "$HUFF" decompress "$TMP_DIR/extra_bytes.huf" "$TMP_DIR/should_not_exist7.out"

# Non-zero padding bit after the Huffman tree (byte 23 in abra_byte.huf is 0x00, CRC unchanged)
python3 -c "
data = bytearray(open('$TMP_DIR/abra_byte.huf', 'rb').read())
data[23] |= 0x01
open('$TMP_DIR/bad_tree_pad.huf', 'wb').write(data)
"
expect_fail_msg "non-zero tree padding bit" "non-zero padding bit after Huffman tree" "$HUFF" decompress "$TMP_DIR/bad_tree_pad.huf" "$TMP_DIR/should_not_exist8.out"

# Non-zero padding bit after the compressed data (byte 26 in abra_byte.huf has 1 padding bit at bit 0, CRC unchanged)
python3 -c "
data = bytearray(open('$TMP_DIR/abra_byte.huf', 'rb').read())
data[26] |= 0x01
open('$TMP_DIR/bad_data_pad.huf', 'wb').write(data)
"
expect_fail_msg "non-zero data padding bit" "non-zero padding bit after compressed data" "$HUFF" decompress "$TMP_DIR/bad_data_pad.huf" "$TMP_DIR/should_not_exist9.out"

# Tree deeper than 92 (valid 17-byte header with CRC of "a", followed by 93 zero bits + leaf 'a')
python3 -c '
import struct, sys, zlib
hdr = b"HUFC\x01\x01\x00\x00\x00\x00\x00\x00\x00" + struct.pack("<I", zlib.crc32(b"a") & 0xFFFFFFFF)
bits = ("0" * 93) + "1" + format(ord("a"), "08b")
while len(bits) % 8 != 0:
    bits += "0"
tree = bytes(int(bits[i:i+8], 2) for i in range(0, len(bits), 8))
sys.stdout.buffer.write(hdr + tree + b"\x00")
' > "$TMP_DIR/deep_tree.huf"
expect_fail_msg "tree deeper than 92" "depth exceeds limit (92)" "$HUFF" decompress "$TMP_DIR/deep_tree.huf" "$TMP_DIR/should_not_exist10.out"

# Cut at every length from 0 to full size minus 1 across modes 0, 1, and 2
for target in "$TMP_DIR/empty_byte.huf" "$TMP_DIR/abra_byte.huf" "$TMP_DIR/a1000_byte.huf" "$TMP_DIR/all256_byte.huf" "$TMP_DIR/thecat_word.huf"; do
    full_size=$(wc -c < "$target")
    len=0
    while [ "$len" -lt "$full_size" ]; do
        head -c "$len" "$target" > "$TMP_DIR/cut.huf"
        rm -f "$TMP_DIR/cut.out"
        expect_fail "truncated $target at $len bytes" "$HUFF" decompress "$TMP_DIR/cut.huf" "$TMP_DIR/cut.out"
        if [ -e "$TMP_DIR/cut.out" ]; then
            echo "FAIL: half-written output left after truncated $target ($len bytes)" >&2
            exit 1
        fi
        len=$((len + 1))
    done
done

echo "=== CLI Argument and File Validation Checks ==="
expect_fail "missing input" "$HUFF" compress "$TMP_DIR/no_such_file.txt" "$TMP_DIR/out.huf"
expect_fail "wrong args" "$HUFF" compress "$TMP_DIR/abra.bin"
expect_fail "wrong words args" "$HUFF" compress --words "$TMP_DIR/abra.bin"
expect_fail "unknown option" "$HUFF" compress --badflag "$TMP_DIR/abra.bin" "$TMP_DIR/out.huf"
expect_fail "unwritable dir" "$HUFF" compress "$TMP_DIR/abra.bin" "$TMP_DIR/missing_dir/out.huf"
if [ "$(id -u)" -eq 0 ]; then
    echo "Skipped read-only output test (running as root)."
else
    touch "$TMP_DIR/readonly.huf"
    chmod 444 "$TMP_DIR/readonly.huf"
    expect_fail "read-only output" "$HUFF" compress "$TMP_DIR/abra.bin" "$TMP_DIR/readonly.huf"
    chmod 644 "$TMP_DIR/readonly.huf"
fi
expect_fail "same file" "$HUFF" compress "$TMP_DIR/abra.bin" "$TMP_DIR/abra.bin"
expect_fail "same canonical file" "$HUFF" compress "$TMP_DIR/abra.bin" "$TMP_DIR/./abra.bin"
expect_fail "directory input" "$HUFF" show "$TMP_DIR"
grep -q "Ratio *: 245.45%" "$TMP_DIR/abra_byte.log"

echo "=== Show --steps and Show --words Checks ==="
"$HUFF" show "$TMP_DIR/abra.bin" > "$TMP_DIR/show_plain.log"
if grep -q "=== Heap Steps ===" "$TMP_DIR/show_plain.log"; then
    echo "FAIL: plain show should not print heap steps" >&2
    exit 1
fi

"$HUFF" show --steps "$TMP_DIR/abra.bin" > "$TMP_DIR/show_steps.log"
grep -q "=== Heap Steps ===" "$TMP_DIR/show_steps.log"
grep -q "insert 'a' *\['a':5\]" "$TMP_DIR/show_steps.log"
grep -q "insert 'd' *\['c':1, 'd':1, 'b':2, 'a':5\]" "$TMP_DIR/show_steps.log"
grep -q "extract 'c' *\['d':1, 'r':2, 'b':2, 'a':5\]" "$TMP_DIR/show_steps.log"
grep -q "extract #8 *\[\]" "$TMP_DIR/show_steps.log"

"$HUFF" show --steps "$TMP_DIR/all256.bin" > "$TMP_DIR/show_steps_256.log"
grep -q "Skipped (input has 256 distinct symbols" "$TMP_DIR/show_steps_256.log"

"$HUFF" show --words "$TMP_DIR/thecat.bin" > "$TMP_DIR/show_words_cat.log"
grep -q "Distinct words   : 3" "$TMP_DIR/show_words_cat.log"
grep -q "Buckets          : 16" "$TMP_DIR/show_words_cat.log"
grep -q "Load factor      : 0.1875" "$TMP_DIR/show_words_cat.log"
grep -q "Buckets in use   : 3" "$TMP_DIR/show_words_cat.log"
grep -q "Longest chain    : 1" "$TMP_DIR/show_words_cat.log"
grep -q '2\. "the"' "$TMP_DIR/show_words_cat.log"
grep -q '3\. "cat"' "$TMP_DIR/show_words_cat.log"

# Verify tie-breaking by first appearance when more than 10 distinct words tie
printf 'alpha alpha beta gamma delta epsilon zeta eta theta iota kappa lambda mu' > "$TMP_DIR/ties.txt"
"$HUFF" show --words "$TMP_DIR/ties.txt" > "$TMP_DIR/show_words_ties.log"
grep -q "1\. ' '" "$TMP_DIR/show_words_ties.log"
grep -q '2\. "alpha"' "$TMP_DIR/show_words_ties.log"
grep -q '10\. "iota"' "$TMP_DIR/show_words_ties.log"
if grep -q '"lambda"' "$TMP_DIR/show_words_ties.log"; then
    echo "FAIL: tie-breaking evicted earlier word instead of later word" >&2
    exit 1
fi

# System GPL-3 revisions differ across distributions. Use fixed data for
# exact hash statistics: 1,202 distinct three-letter words plus the space.
python3 - <<'PYWORDS' > "$TMP_DIR/many_words.txt"
from itertools import islice, product
from string import ascii_lowercase

words = islice(product(ascii_lowercase, repeat=3), 1202)
print(" ".join("".join(word) for word in words), end="")
PYWORDS
report="$TMP_DIR/show_many_words.log"
"$HUFF" show --words "$TMP_DIR/many_words.txt" > "$report"
grep -Fxq "Distinct words   : 1203" "$report"
grep -Fxq "Buckets          : 2048" "$report"
grep -Fxq "Load factor      : 0.5874" "$report"
grep -Fxq "Buckets in use   : 862" "$report"
grep -Fxq "Longest chain    : 3" "$report"
grep -q '^10\. ' "$report"

expect_fail_msg "steps and words together" "Cannot combine --steps and --words" "$HUFF" show --steps --words "$TMP_DIR/abra.bin"
expect_fail_msg "words and steps together" "Cannot combine --steps and --words" "$HUFF" show --words --steps "$TMP_DIR/abra.bin"
expect_fail "show steps missing input" "$HUFF" show --steps
expect_fail "show words missing input" "$HUFF" show --words
expect_fail "show unknown flag" "$HUFF" show --unknown "$TMP_DIR/abra.bin"

echo "Status          : all roundtrip and error tests passed"

echo "=== Preserving existing output on failed writes ==="
python3 - "$HUFF" "$TMP_DIR" <<'PY'
import os
from pathlib import Path
import resource
import signal
import subprocess
import sys

huff, folder = sys.argv[1], Path(sys.argv[2])
dest = folder / 'existing'
dest.write_bytes(b'keep these bytes')

def limit_output():
    # Allow the first 5 bytes through so the next write fails partway through the file.
    signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
    resource.setrlimit(resource.RLIMIT_FSIZE, (5, 5))

for command, source in [('compress', 'abra.bin'), ('decompress', 'abra_byte.huf')]:
    args = [huff, command, folder / source, dest]
    result = subprocess.run(args, capture_output=True, preexec_fn=limit_output)
    assert result.returncode == 1 and b'Cannot write' in result.stderr, result
    assert dest.read_bytes() == b'keep these bytes'
    assert not list(folder.glob('.huff-*'))

link = folder / 'link'
link.symlink_to(dest)
assert subprocess.run([huff, 'compress', folder / 'abra.bin', link], capture_output=True).returncode == 1
assert link.is_symlink() and dest.read_bytes() == b'keep these bytes'
os.link(dest, folder / 'old')
subprocess.run([huff, 'decompress', folder / 'abra_byte.huf', dest], check=True, capture_output=True)
assert dest.read_bytes() == b'abracadabra'
assert (folder / 'old').read_bytes() == b'keep these bytes'
assert not list(folder.glob('.huff-*'))
PY
echo "Output preservation checks passed"
