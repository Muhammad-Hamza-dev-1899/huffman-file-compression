# Huffman File Compressor

A C++17 command-line file compressor and decompressor using Huffman coding, built around hand-written data structures (`MinHeap`, `SortedList`, `HashTable`, `HuffmanTree`, `BitWriter`, `BitReader`, and `computeCrc32`) with no standard associative containers, heap helpers, or external libraries.

## Group members



## Features

- **Byte-level Huffman compression (`compress`)**: Counts raw bytes (`0..255`), builds a deterministic Huffman tree, writes a 17-byte header (signature, mode, original size, and CRC-32) + preorder tree + MSB-first packed bitstream, and restores the exact original bytes.
- **Word-level Huffman compression (`compress --words`)**: Tokenizes runs of ASCII letters (up to 255 bytes) and single non-letter bytes into a hand-written separate-chaining `HashTable`, shrinking larger English prose further.
- **Stored-mode fallback (mode `0`)**: Automatically stores raw bytes unchanged after the 17-byte header if Huffman coding does not shrink the file, limiting growth to at most 17 bytes.
- **Tree and structure inspection (`show`)**: Displays byte frequencies, heap merges, a sideways ASCII tree diagram, and prefix-free codes. Optional `--steps` logs every heap array state (for up to 16 distinct symbols), and `--words` prints `HashTable` load/chain metrics and the top 10 words via a bounded `MinHeap`.
- **Strict verification and error handling**: Rejects missing files, directory inputs, identical input/output paths, unwritable outputs, invalid signatures, unknown modes, trees deeper than 92, non-zero padding bits, trailing bytes, oversized decoded output, and CRC-32 mismatches before touching the output file.

## Build and Run

Requires `g++` (C++17) and `make` on Linux.

```bash
make            # Build ./huff with -std=c++17 -Wall -Wextra -O2
make test       # Run all unit tests and round-trip/error checks
make sanitize   # Build and run all tests with ASan + UBSan in build-sanitize/
make bench      # Build and run MinHeap vs. SortedList queue benchmark
make clean      # Remove build/, build-sanitize/, test binaries, and ./huff
```

### Commands

```bash
./huff compress <input> <output>
./huff compress --words <input> <output>
./huff decompress <input> <output>
./huff show <input>
./huff show --steps <input>
./huff show --words <input>
```

## Example Session

```text
$ printf 'abracadabra' > abra.txt
$ ./huff show abra.txt
=== Frequency Table ===
'a'             : 5
'b'             : 2
'c'             : 1
'd'             : 1
'r'             : 2

=== Heap Merges ===
Merge 1         : 'c' (1, order 2) + 'd' (1, order 3) -> #5 (2)
Merge 2         : 'b' (2, order 1) + 'r' (2, order 4) -> #6 (4)
Merge 3         : #5 (2, order 5) + #6 (4, order 6) -> #7 (6)
Merge 4         : 'a' (5, order 0) + #7 (6, order 7) -> #8 (11)

=== Huffman Tree ===
            1-- 'r' : 2
        1-- [4]
            0-- 'b' : 2
    1-- [6]
            1-- 'd' : 1
        0-- [2]
            0-- 'c' : 1
[11]
    0-- 'a' : 5

=== Code Table ===
'a'             : 0
'b'             : 110
'c'             : 100
'd'             : 101
'r'             : 111

$ ./huff compress abra.txt abra.huf
Original size    : 11 bytes
Compressed size  : 27 bytes
Ratio            : 245.45%
Mode             : byte Huffman (1)

$ ./huff decompress abra.huf abra_restored.txt
Compressed size  : 27 bytes
Original size    : 11 bytes
Mode             : byte Huffman (1)

$ cmp abra.txt abra_restored.txt
```

## Folder Layout

```text
include/   HuffmanNode.h  MinHeap.h  SortedList.h  HashTable.h
           HuffmanTree.h  BitWriter.h  BitReader.h  Checksum.h  Compressor.h
src/       matching .cpp files, plus main.cpp
tests/     test_heap.cpp  test_list.cpp  test_hash.cpp  test_tree.cpp
           test_bits.cpp  roundtrip.sh
bench/     compare_queues.cpp
docs/      DECISIONS.md  COMPLEXITY.md  WALKTHROUGH.md  RESULTS.md
Makefile   README.md   .gitignore
```

## Documentation

- [Design Decisions](docs/DECISIONS.md)
- [Complexity Analysis](docs/COMPLEXITY.md)
- [Benchmark and Compression Results](docs/RESULTS.md)
- [Code Walkthrough and Viva Guide](docs/WALKTHROUGH.md)
