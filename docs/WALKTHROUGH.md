# Code Walkthrough and Viva Guide

## 1. Hand Trace of `abracadabra`

Input: `"abracadabra"` (11 bytes, no trailing newline). CRC-32 of `"abracadabra"` is `0x17EAF9B7` (`b7 f9 ea 17` little-endian).

### Step A: Counting (Byte Mode)

Bytes are counted in a 256-entry array (`frequencies[unsigned char]`), then leaves are created in increasing byte value starting from `order = 0`:

| Byte | ASCII | Frequency | Order |
|---|---:|---:|---:|
| `'a'` | 97 | 5 | 0 |
| `'b'` | 98 | 2 | 1 |
| `'c'` | 99 | 1 | 2 |
| `'d'` | 100 | 1 | 3 |
| `'r'` | 114 | 2 | 4 |

### Step B: Heap Array States and Merges

`MinHeap` stores node pointers in a 0-based `vector` ordered by `(frequency, order)`. Every `insert` sifts up `(index - 1) / 2`, and every `extractMin` moves the back element into index `0` and sifts down:

```text
insert 'a'   ['a':5]
insert 'b'   ['b':2, 'a':5]
insert 'c'   ['c':1, 'a':5, 'b':2]
insert 'd'   ['c':1, 'd':1, 'b':2, 'a':5]
insert 'r'   ['c':1, 'd':1, 'b':2, 'a':5, 'r':2]
extract 'c'  ['d':1, 'r':2, 'b':2, 'a':5]
extract 'd'  ['b':2, 'r':2, 'a':5]
insert #5    ['b':2, 'r':2, 'a':5, #5:2]
extract 'b'  ['r':2, #5:2, 'a':5]
extract 'r'  [#5:2, 'a':5]
insert #6    [#5:2, 'a':5, #6:4]
extract #5   [#6:4, 'a':5]
extract #6   ['a':5]
insert #7    ['a':5, #7:6]
extract 'a'  [#7:6]
extract #7   []
insert #8    [#8:11]
extract #8   []
```

The four merges executed during those steps are:

- **Merge 1:** `'c'` (`freq=1, order=2`) + `'d'` (`freq=1, order=3`) -> `#5` (`freq=2, order=5`)
- **Merge 2:** `'b'` (`freq=2, order=1`) + `'r'` (`freq=2, order=4`) -> `#6` (`freq=4, order=6`)
- **Merge 3:** `#5` (`freq=2, order=5`) + `#6` (`freq=4, order=6`) -> `#7` (`freq=6, order=7`)
- **Merge 4:** `'a'` (`freq=5, order=0`) + `#7` (`freq=6, order=7`) -> `#8` (`freq=11, order=8`)

### Step C: Final Tree and Code Table

```text
            1-- 'r' : 2
        1-- [4]
            0-- 'b' : 2
    1-- [6]
            1-- 'd' : 1
        0-- [2]
            0-- 'c' : 1
[11]
    0-- 'a' : 5
```

One preorder traversal (`left = '0'`, `right = '1'`) produces:

- `'a'` = `0`
- `'b'` = `110`
- `'c'` = `100`
- `'d'` = `101`
- `'r'` = `111`

### Step D: Exact Bit Packing and Bytes (27 bytes total)

1. **Header (17 bytes):**
   - Signature `'H','U','F','C'`: `48 55 46 43`
   - Mode `1` (byte Huffman): `01`
   - Original size `11` (64-bit little-endian): `0b 00 00 00 00 00 00 00`
   - Checksum CRC-32 `0x17EAF9B7` (32-bit little-endian): `b7 f9 ea 17`
2. **Tree (49 bits, padded to 7 bytes):**
   Preorder sequence (`0` = internal, `1 + 8-bit byte` = leaf):
   `0` | `1 'a'(01100001)` | `0` | `0` | `1 'c'(01100011)` | `1 'd'(01100100)` | `0` | `1 'b'(01100010)` | `1 'r'(01110010)`
   Grouped MSB-first into bytes with 7 trailing zero-padding bits:
   - `01011000` -> `58`
   - `01001011` -> `4b`
   - `00011101` -> `1d`
   - `10010001` -> `91`
   - `01100010` -> `62`
   - `10111001` -> `b9`
   - `00000000` -> `00`
3. **Data (23 bits, padded to 3 bytes):**
   Codes for `a b r a c a d a b r a`:
   `0` `110` `111` `0` `100` `0` `101` `0` `110` `111` `0` + 1 padding zero:
   - `01101110` -> `6e`
   - `10001010` -> `8a`
   - `11011100` -> `dc`

Full hex output (27 bytes):
`48 55 46 43 01 0b 00 00 00 00 00 00 00 b7 f9 ea 17 58 4b 1d 91 62 b9 00 6e 8a dc`

### Step E: Decoding

1. `parseHeader` checks signature `HUFC`, mode `1`, `originalSize = 11`, and reads `expectedChecksum = 0x17EAF9B7`.
2. `HuffmanTree::readFromBits` reads the 49 tree bits to rebuild root `[11]` (without allocating a code table), then `reader.alignToByte("Huffman tree")` verifies all 7 padding bits in `00` are `0` and advances to byte offset 7 of the payload (`6e`).
3. Follow data bits from the root until `outputBytes.size() == 11`:
   - `0` -> leaf `'a'` (size 1)
   - `1,1,0` -> leaf `'b'` (size 2)
   - `1,1,1` -> leaf `'r'` (size 3)
   - `0` -> `'a'` (size 4)
   - `1,0,0` -> `'c'` (size 5)
   - `0` -> `'a'` (size 6)
   - `1,0,1` -> `'d'` (size 7)
   - `0` -> `'a'` (size 8)
   - `1,1,0` -> `'b'` (size 9)
   - `1,1,1` -> `'r'` (size 10)
   - `0` -> `'a'` (size 11)
4. `reader.alignToByte("compressed data")` verifies the 1 padding bit in `dc` is `0`, `reader.hasMoreBits()` confirms no trailing whole bytes remain, `computeCrc32(outputBytes)` confirms `0x17EAF9B7`, and only then does `writeBinaryFile` write `"abracadabra"`.

---

## 2. Source File Breakdown

- **`src/HuffmanNode.cpp` (`include/HuffmanNode.h`)**
  - **What it does:** Defines the tree node holding `symbol`, `frequency`, `order`, `left`, and `right`.
  - **Key functions:** Constructors for leaf vs. internal nodes, and `isLeaf()`.
  - **What breaks without it:** None of `MinHeap`, `SortedList`, or `HuffmanTree` has nodes to store or merge.
- **`src/MinHeap.cpp` (`include/MinHeap.h`)**
  - **What it does:** Array-based binary min-heap of `HuffmanNode*` with comparison counting and `getNodes()` inspection.
  - **Key functions:** `insert`, `extractMin`, `siftUp`, `siftDown`, `isSmaller`.
  - **What breaks without it:** Tree building would fall back to `O(k^2)` and `show --words` could not select top 10 words in `O(k log 10)`.
- **`src/SortedList.cpp` (`include/SortedList.h`)**
  - **What it does:** Singly linked priority queue kept sorted at insertion time, used for comparison and verification against `MinHeap`.
  - **Key functions:** `insert`, `extractMin`, `isSmaller`, `~SortedList`.
  - **What breaks without it:** Queue benchmarking (`compare_queues`) and extraction-equivalence verification cannot run.
- **`src/HashTable.cpp` (`include/HashTable.h`)**
  - **What it does:** Separate-chaining string frequency table with polynomial hashing, 0.75 load-factor rehashing, first-appearance order tracking, and chain statistics.
  - **Key functions:** `computeHash`, `increment`, `rehash`, `getOrder`, `getKeyAt`, `getCountAt`, `getBucketsInUse`, `getLongestChain`.
  - **What breaks without it:** Word-mode compression cannot count distinct tokens in `O(1)` expected time, and `show --words` cannot report hash table statistics.
- **`src/HuffmanTree.cpp` (`include/HuffmanTree.h`)**
  - **What it does:** Owns all `HuffmanNode` memory with exception-safe cleanup, builds trees via `MinHeap` (with optional merge and heap-step logs) or `SortedList`, generates prefix-free codes, draws the sideways tree, and serializes/deserializes trees with a depth cap of 92.
  - **Key functions:** `buildWithHeap`, `buildWithSortedList`, `generateCodeTable`, `buildCodeTable`, `writeToBits`, `readFromBits`, `destroySubtree`.
  - **What breaks without it:** Neither encoding tables nor decoding trees can be created, serialized, or freed safely.
- **`src/BitWriter.cpp` and `src/BitReader.cpp` (`include/BitWriter.h`, `include/BitReader.h`)**
  - **What it does:** Pack variable-length bit codes MSB-first into bytes (`BitWriter`) and unpack them bit by bit (`BitReader`), throwing on EOF or non-zero padding bits.
  - **Key functions:** `writeBit`, `writeBits`, `writeByte`, `flush`, `readBit`, `readByte`, `alignToByte`.
  - **What breaks without it:** Variable-length Huffman codes cannot be packed into whole bytes, aligned, or checked for padding corruption.
- **`src/Checksum.cpp` (`include/Checksum.h`)**
  - **What it does:** Computes bit-by-bit CRC-32 using reflected polynomial `0xEDB88320`.
  - **Key functions:** `computeCrc32`.
  - **What breaks without it:** Single-bit flips inside packed Huffman code streams could decode silently to wrong bytes.
- **`src/Compressor.cpp` (`include/Compressor.h`)**
  - **What it does:** Splits compression, decompression, and `show` into single-purpose helpers for counting, encoding, header parsing, payload decoding, CRC validation, and reporting (`show`, `show --steps`, `show --words`).
  - **Key functions:** `compressFile`, `decompressFile`, `showFile`, `showWordsReport`, `countByteFrequencies`, `countWordFrequencies`, `parseHeader`, `decodeHuffmanPayload`, `selectTopTenWords`.
  - **What breaks without it:** There is no end-to-end compression, decompression, or inspection pipeline.
- **`src/main.cpp`**
  - **What it does:** Parses CLI flags (`compress [--words]`, `decompress`, `show [--steps | --words]`) and catches exceptions to print `Input error: ...` with exit code `1`.
  - **Key functions:** `main`.
  - **What breaks without it:** The command-line executable has no entry point or unified error reporting.

---

## 3. Twenty Likely Viva Questions and Answers

1. **Why is `symbol` a `std::string` in `HuffmanNode` instead of a single `char` or `uint8_t`?**
   So one `HuffmanNode` and one `HuffmanTree` handle both 1-byte symbols (mode 1) and multi-byte ASCII word tokens (mode 2) uniformly (`include/HuffmanNode.h`, `HuffmanTree::buildCodeTable`).
2. **What happens if a byte value is `0x00` inside a `std::string`?**
   `std::string` tracks explicit length (`.size()`), not null terminators, so `symbol.assign(1, '\0')` preserves `0x00` safely, and `HashTable::computeHash` adds `1` per byte so `"\0"` and `"\0\0"` have distinct hashes.
3. **Why do we cast bytes to `unsigned char` before indexing the 256-entry frequency array?**
   On x86_64 Linux, `char` is signed (`-128..127`). Bytes `128..255` would index negative offsets without `unsigned char` (`countByteFrequencies` in `src/Compressor.cpp`, `HuffmanTree::getCodeByByte`).
4. **How do you guarantee deterministic trees when two nodes share the same frequency?**
   `MinHeap::isSmaller` and `SortedList::isSmaller` compare `first->order < second->order` on frequency ties. Leaves receive `0..k-1` in deterministic order (byte value or first appearance), and merges get `k, k+1, ...` (`HuffmanTree::buildWithHeap`).
5. **Why does `buildWithHeap` take the two smallest nodes and put the first one on the left?**
   The two least frequent nodes belong at the deepest unused level so rare symbols get the longest codes, and placing the first extracted node at left (`0`) and the second at right (`1`) keeps equal-frequency trees deterministic (`HuffmanTree::buildWithHeap`).
6. **What happens if an exception is thrown partway through `buildWithHeap` or `readNodeFromBits`?**
   Inner `try/catch` blocks free any leaf not yet inserted, any extracted `leftChild` / `rightChild` not yet merged, or any `parentNode` before rethrowing, and outer `catch` blocks drain the queue and clear the tree with no double-frees (`src/HuffmanTree.cpp`).
7. **Why do `HuffmanTree`, `SortedList`, and `HashTable` disable copy construction and copy assignment?**
   Each owns raw `new`-allocated node pointers freed in its destructor. Deleting `= delete` copy operations prevents shallow pointer aliasing and double-free bugs (`include/HuffmanTree.h`, `include/SortedList.h`, `include/HashTable.h`).
8. **How is a single-symbol file handled, and why not give it an empty code?**
   When `root->isLeaf()` is true, `HuffmanTree::buildCodeTable` assigns `"0"` instead of `""`. Otherwise `1000` copies of `'a'` would encode to 0 bits, hiding truncation (`decodeHuffmanPayload` in `src/Compressor.cpp`).
9. **Why does reaching a leaf during decoding end a code immediately?**
   Only leaves store symbols (`HuffmanTree::buildCodeTable`), so Huffman codes are prefix-free: no valid codeword is a prefix of another, and arriving at a leaf uniquely ends one codeword (`decodeHuffmanPayload`).
10. **Why is `MAX_TREE_DEPTH` set to 92, and why does `readFromBits` skip building the code table?**
    A valid Huffman tree for any 64-bit input size cannot exceed Fibonacci depth 91 (`F(94) > 2^64 - 1`). Capping depth at 92 and skipping `generateCodeTable()` during decoding stops crafted damaged trees from consuming hundreds of megabytes (`src/HuffmanTree.cpp`).
11. **How does `BitWriter` pack bits and how does `BitReader` verify padding?**
    `BitWriter::writeBit` packs bits MSB-first with `1u << (7 - bitCount)` and zero-pads on `flush()`. `BitReader::alignToByte` reads every remaining padding bit up to the byte boundary and throws if any bit is `1` (`src/BitReader.cpp`).
12. **Why does the decoder check `reader.hasMoreBits()` after producing `originalSize` bytes?**
    If extra bytes were appended after the compressed payload, stopping silently at `originalSize` would accept a damaged file (`decodeHuffmanPayload` in `src/Compressor.cpp`).
13. **Why does the 17-byte header store both `originalSize` and `CRC-32`?**
    `originalSize` tells the decoder where to stop before trailing zero padding bits, and `computeCrc32` detects bit flips inside packed codes that happen to decode into another valid sequence of the same length (`src/Checksum.cpp`, `Compressor::decompressFile`).
14. **Why must `decodeHuffmanPayload` never call `outputBytes.reserve(header.originalSize)`?**
    A damaged header could claim `2^64 - 1` bytes and cause an immediate `std::bad_alloc` or OOM kill before decoding starts (`src/Compressor.cpp`).
15. **When is Mode 0 (stored unchanged) selected?**
    When the input is empty or when `17 + treeBytes.size() + dataBytes.size() >= 17 + originalSize`, capping expansion at the 17-byte header (`Compressor::compressFile`).
16. **Why does `HashTable::increment` check load factor and resize before inserting?**
    Resizing before inserting when `(size + 1) * 4 > buckets * 3` guarantees the load factor stays at or below `0.75` and links the new key directly into its final doubled bucket once (`src/HashTable.cpp`).
17. **How does `HashTable` preserve first-appearance order across rehashes?**
    `orderedEntries` stores pointers to heap-allocated `HashEntry` nodes in order `0..k-1`. `HashTable::rehash` only updates `buckets` and `next` pointers without moving or reallocating entries (`src/HashTable.cpp`).
18. **How does `show --words` find the top 10 words in `O(k log 10)` and preserve ties?**
    `selectTopTenWords` pushes each word into a `MinHeap` capped at 10 entries (`O(log 10)` per word) with `order = -appearanceIndex`. Because `MinHeap` evicts lower `order` first on ties, later appearances (`-10 < -2`) are evicted before earlier ones (`src/Compressor.cpp`).
19. **Why does `compare_queues` show `SortedList` using fewer comparisons at `k = 16`?**
    At `k = 16`, `SortedList::extractMin` does 0 comparisons and `SortedList::insert` stops early (`137` comparisons), while `MinHeap::siftDown` checks both children (`156` comparisons). Above `k = 64`, `O(k log k)` dominates `O(k^2)` (`bench/compare_queues.cpp`).
20. **How does `make sanitize` avoid overwriting normal binaries?**
    `Makefile` compiles sanitizer object files and binaries (`-g -O1 -fsanitize=address,undefined`) into `build-sanitize/`, leaving `./huff`, `./test_*`, and `./build/` untouched.
