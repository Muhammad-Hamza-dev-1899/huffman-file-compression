# Huffman File Compressor

A C++17 command-line file compressor and decompressor using Huffman coding, built around hand-written data structures (`MinHeap`, `SortedList`, `HashTable`, `HuffmanTree`, `BitWriter`, `BitReader`, and `computeCrc32`) with no standard associative containers, heap helpers, or external libraries.

## Group members

| Name | CMS ID | Proposed responsibility |
|---|---|---|
| Ali Abbas | 557923 | Bit packing, file format, CRC-32 and CLI tests |
| Shunzab Asad | 546167 | Huffman tree, prefix codes and entropy analysis |
| Aayan Aamir | 543902 | Hash table, tokenization and word mode |
| Muhammad Hamza | 546261 | Min-heap, sorted list and benchmark comparison |

## Features

- **Byte-level Huffman compression (`compress`)**: Counts raw bytes (`0..255`), builds a deterministic Huffman tree, writes a 17-byte header (signature, mode, original size, and CRC-32) + preorder tree + MSB-first packed bitstream, and restores the exact original bytes.
- **Word-level Huffman compression (`compress --words`)**: Tokenizes runs of ASCII letters (up to 255 bytes) and single non-letter bytes into a hand-written separate-chaining `HashTable`, shrinking larger English prose further.
- **Stored-mode fallback (mode `0`)**: Automatically stores raw bytes unchanged after the 17-byte header if Huffman coding does not shrink the file, limiting growth to at most 17 bytes.
- **Tree and structure inspection (`show`)**: Displays byte frequencies, heap merges, a sideways ASCII tree diagram, and prefix-free codes. Optional `--steps` logs every heap array state (for up to 16 distinct symbols), and `--words` prints `HashTable` load/chain metrics and the top 10 words via a bounded `MinHeap`.
- **Strict verification and error handling**: Rejects missing files, directory inputs, identical input/output paths, unwritable outputs, invalid signatures, unknown modes, trees deeper than 92, non-zero padding bits, trailing bytes, oversized decoded output, and CRC-32 mismatches before touching the output file.

## Download and run

Look under **Assets** on the [GitHub Releases page](https://github.com/Muhammad-Hamza-dev-1899/huffman-file-compression/releases) for your platform. If no release is available yet, follow [Build from source](#build-from-source). GitHub's automatic **Source code** downloads contain the project files only.

### Windows x64

Download **huff-windows-x64.zip**, extract it, and open PowerShell in the extracted folder. The native executable runs without WSL, MSYS2, Visual Studio, or Python. It's a command-line program, so run it in the terminal.

```powershell
Set-Content -Path input.txt -Value "hello hello hello" -Encoding ascii
.\huff.exe show input.txt
.\huff.exe compress input.txt input.huf
.\huff.exe decompress input.huf restored.txt
fc.exe /b input.txt restored.txt
```

The last command should report no differences. Use `fc.exe` explicitly because PowerShell can interpret `fc` as an alias. Quote paths with spaces, for example `.\huff.exe compress --words "My Notes.txt" notes.huf`. If PowerShell cannot find the program, check that you extracted the ZIP and that `dir .\huff.exe` lists the file.

### Linux x64

Download **huff-linux-x64.tar.gz** and run these commands in the download folder.

```bash
mkdir -p huff-release
tar -xzf huff-linux-x64.tar.gz -C huff-release
cd huff-release
printf 'hello hello hello' > input.txt
./huff compress input.txt input.huf
./huff decompress input.huf restored.txt
cmp input.txt restored.txt && echo "Files match"
```

The GitHub Linux build targets Ubuntu 22.04 x64. If your system reports a missing GLIBC or GLIBCXX version, build from source locally.

### Output files

Both platforms use the same archive format. Compression and decompression write a temporary file beside the destination, check the write and close, then replace the destination. Existing output files are overwritten on success. Use a writable directory and a different path from the input. Symlinks and read-only outputs are rejected. On Windows, close programs that lock the destination.

Replacement creates a new file, so existing hard links and permissions may change. Linux normally creates it with mode `0600`. Windows uses the directory's default security settings. This protects against reported write failures without guaranteeing durability after power loss.

## Build from source

Download and extract the source ZIP or clone the repository. Run the build commands from the folder containing `CMakeLists.txt`.

```sh
git clone https://github.com/Muhammad-Hamza-dev-1899/huffman-file-compression.git
cd huffman-file-compression
```

### Windows with Visual Studio 2022

Install [Visual Studio 2022 or its Build Tools](https://visualstudio.microsoft.com/downloads/) with **Desktop development with C++**, including MSVC, the Windows SDK, and C++ CMake tools for Windows. Open **Developer PowerShell for VS 2022** in the project folder. Install Python 3 before configuring if you want the CLI integration test.

```powershell
cmake -S . -B out/windows -G "Visual Studio 17 2022" -A x64
cmake --build out/windows --config Release --parallel
ctest --test-dir out/windows -C Release --output-on-failure
.\out\windows\Release\huff.exe show README.md
```

You can copy `out\windows\Release\huff.exe` to another folder and run it there. The C++ runtime is linked statically.

### Linux with CMake

On Ubuntu or Debian, install the build tools and run the following commands.

```bash
sudo apt update
sudo apt install build-essential cmake python3
cmake -S . -B out/linux -DCMAKE_BUILD_TYPE=Release
cmake --build out/linux --parallel
ctest --test-dir out/linux --output-on-failure
./out/linux/huff show README.md
```

CMake builds five C++ unit tests on both platforms. When it finds Python 3, CTest also runs the CLI test for byte and word modes, Unicode paths, binary data, and error handling.

### Linux with Make

Requires `g++` (C++17) and `make`. Tests use 64-bit GCC, GNU ld, Bash, GNU coreutils and Python 3.

```bash
make            # Build ./huff with -std=c++17 -Wall -Wextra -O2
make test       # Run all unit tests and round-trip/error checks
make sanitize   # Build and run all tests with ASan + UBSan in build-sanitize/
python3 tests/verify_results.py  # Compare against the independent encoder
make bench      # Build and run MinHeap vs. SortedList queue benchmark
make clean      # Remove build/, build-sanitize/, test binaries, and ./huff
```

## Commands

The examples use Linux syntax. In PowerShell, replace `./huff` with `.\huff.exe`. Substitute actual filenames for `<input>` and `<output>`.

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

## Publishing a GitHub release

Keep compiled binaries in **GitHub Releases** and source code in Git. The [build workflow](.github/workflows/build.yml) tests Windows and Linux on pushes and pull requests. A tag starting with `v` also creates a **draft** release after both builds pass.

1. Commit and push the source, tests, README, CMake file, and workflow. Check the **Actions** tab for successful builds on both platforms.
2. From the commit you want to release, create and push a new version tag. For example, for the first stable release use the following commands.

   ```bash
   git tag -a v1.0.0 -m "Native Windows and Linux support"
   git push origin v1.0.0
   ```

3. After the tagged workflow finishes, open **Releases**, edit the draft, and check the notes and assets. Download and try both packages. Compare their hashes with `SHA256SUMS` using `Get-FileHash .\huff-windows-x64.zip` in PowerShell or `sha256sum huff-linux-x64.tar.gz` on Linux.
4. Select **Publish release** and share the [latest release](https://github.com/Muhammad-Hamza-dev-1899/huffman-file-compression/releases/latest). A private repository requires readers to have access. Use a new tag such as `v1.0.1` for a subsequent fix.

## Folder Layout

```text
include/   HuffmanNode.h  MinHeap.h  SortedList.h  HashTable.h
           HuffmanTree.h  BitWriter.h  BitReader.h  Checksum.h  Compressor.h
src/       matching .cpp files, plus main.cpp
tests/     test_heap.cpp  test_list.cpp  test_hash.cpp  test_tree.cpp
           test_bits.cpp  test_failures.cpp  test_cli.py  roundtrip.sh  verify_results.py
bench/     compare_queues.cpp
docs/      DECISIONS.md  COMPLEXITY.md  WALKTHROUGH.md  RESULTS.md  REVIEW.md
.github/workflows/build.yml
CMakeLists.txt   Makefile   README.md   .gitignore
```

## Documentation

- [Design Decisions](docs/DECISIONS.md)
- [Complexity Analysis](docs/COMPLEXITY.md)
- [Benchmark and Compression Results](docs/RESULTS.md)
- [Code Walkthrough and Viva Guide](docs/WALKTHROUGH.md)
- [Independent checks and review findings](docs/REVIEW.md)
