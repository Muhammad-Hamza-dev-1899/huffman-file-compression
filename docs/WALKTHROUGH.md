# Code Walkthrough and Viva Guide

## 1. Hand Trace of `abracadabra`

Input: `"abracadabra"` (11 bytes, no trailing newline).

### Step A: Counting (Byte Mode)

Bytes are counted in a 256-entry array (`frequencies[unsigned char]`), then leaves are created in increasing byte value starting from `order = 0`:

| Byte | ASCII | Frequency | Order |
|---|---:|---:|---:|
| `'a'` | 97 | 5 | 0 |
| `'b'` | 98 | 2 | 1 |
| `'c'` | 99 | 1 | 2 |
| `'d'` | 100 | 1 | 3 |
| `'r'` | 114 | 2 | 4 |

### Step B: Heap States and Merges

Min-heap starts with the 5 leaves ordered by `(frequency, order)`:

- **Initial heap:** `[('c':1, #2), ('d':1, #3), ('b':2, #1), ('a':5, #0), ('r':2, #4)]` (root is `('c':1, #2)`).
- **Merge 1:**
  - Extract 1st min (`left`): `'c'` (`freq=1, order=2`)
  - Extract 2nd min (`right`): `'d'` (`freq=1, order=3`)
  - Create internal node `#5` (`freq=2, order=5`), insert back into heap.
  - Heap now holds: `('b':2, #1)`, `('r':2, #4)`, `(#5:2, #5)`, `('a':5, #0)`.
- **Merge 2:**
  - Extract 1st min (`left`): `'b'` (`freq=2, order=1`) — chosen over `'r'` and `#5` because `order 1 < 4 < 5`.
  - Extract 2nd min (`right`): `'r'` (`freq=2, order=4`) — chosen over `#5` because `order 4 < 5`.
  - Create internal node `#6` (`freq=4, order=6`), insert back into heap.
  - Heap now holds: `(#5:2, #5)`, `(#6:4, #6)`, `('a':5, #0)`.
- **Merge 3:**
  - Extract 1st min (`left`): `#5` (`freq=2, order=5`)
  - Extract 2nd min (`right`): `#6` (`freq=4, order=6`)
  - Create internal node `#7` (`freq=6, order=7`), insert back into heap.
  - Heap now holds: `('a':5, #0)`, `(#7:6, #7)`.
- **Merge 4:**
  - Extract 1st min (`left`): `'a'` (`freq=5, order=0`)
  - Extract 2nd min (`right`): `#7` (`freq=6, order=7`)
  - Create root `#8` (`freq=11, order=8`). Only 1 node remains, so construction finishes.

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

### Step D: Exact Bit Packing and Bytes (23 bytes total)

1. **Header (13 bytes):**
   - Signature `'H','U','F','C'`: `48 55 46 43`
   - Mode `1` (byte Huffman): `01`
   - Original size `11` (64-bit little-endian): `0b 00 00 00 00 00 00 00`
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

Full hex output:
`48 55 46 43 01 0b 00 00 00 00 00 00 00 58 4b 1d 91 62 b9 00 6e 8a dc`

### Step E: Decoding

1. Check signature `HUFC`, mode `1`, and `originalSize = 11`.
2. `HuffmanTree::readFromBits` reads the 49 tree bits to rebuild root `[11]`, then `reader.alignToByte()` jumps past the 7 padding bits in `00` to byte offset 7 of the payload (`6e`).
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
4. Decoder stops immediately at 11 bytes, ignoring the trailing zero padding bit in `dc`, and writes `"abracadabra"`.

---

## 2. Source File Breakdown

- **`src/HuffmanNode.cpp` (`include/HuffmanNode.h`)**
  - **What it does:** Defines the tree node holding `symbol`, `frequency`, `order`, `left`, and `right`.
  - **Key functions:** Constructors for leaf vs. internal nodes, and `isLeaf()`.
  - **What breaks without it:** None of `MinHeap`, `SortedList`, or `HuffmanTree` has nodes to store or merge.
- **`src/MinHeap.cpp` (`include/MinHeap.h`)**
  - **What it does:** Array-based binary min-heap of `HuffmanNode*` with comparison counting.
  - **Key functions:** `insert`, `extractMin`, `siftUp`, `siftDown`, `isSmaller`.
  - **What breaks without it:** Building the Huffman tree would fall back to `O(k^2)`, slowing down word mode severely.
- **`src/SortedList.cpp` (`include/SortedList.h`)**
  - **What it does:** Singly linked priority queue kept sorted at insertion time, used for comparison and verification against `MinHeap`.
  - **Key functions:** `insert`, `extractMin`, `isSmaller`, `~SortedList`.
  - **What breaks without it:** Queue benchmarking (`compare_queues`) and extraction-equivalence verification cannot run.
- **`src/HashTable.cpp` (`include/HashTable.h`)**
  - **What it does:** Separate-chaining string frequency table with polynomial hashing, 0.75 load-factor rehashing, and first-appearance order tracking.
  - **Key functions:** `computeHash`, `increment`, `rehash`, `getOrder`, `getKeyAt`, `getCountAt`.
  - **What breaks without it:** Word-mode compression cannot count distinct tokens in `O(1)` expected time or validate duplicate word symbols when decoding trees.
- **`src/HuffmanTree.cpp` (`include/HuffmanTree.h`)**
  - **What it does:** Owns all `HuffmanNode` memory, builds trees via `MinHeap` or `SortedList`, generates prefix-free codes, draws the sideways tree, and serializes/deserializes trees as bit streams.
  - **Key functions:** `buildWithHeap`, `buildWithSortedList`, `buildCodeTable`, `writeToBits`, `readFromBits`, `destroySubtree`.
  - **What breaks without it:** Neither encoding tables nor decoding trees can be created, serialized, or freed safely.
- **`src/BitWriter.cpp` and `src/BitReader.cpp` (`include/BitWriter.h`, `include/BitReader.h`)**
  - **What it does:** Pack variable-length bit codes MSB-first into bytes (`BitWriter`) and unpack them bit by bit (`BitReader`), throwing on reads past the end.
  - **Key functions:** `writeBit`, `writeBits`, `writeByte`, `flush`, `readBit`, `readByte`, `alignToByte`.
  - **What breaks without it:** Variable-length Huffman codes cannot be packed into whole bytes or decoded back without reading past EOF.
- **`src/Compressor.cpp` (`include/Compressor.h`)**
  - **What it does:** Orchestrates file I/O validation, byte and word tokenization, stored-mode fallback, header construction, in-memory decoding, and `show` reporting.
  - **Key functions:** `compressFile`, `decompressFile`, `showFile`, `nextWordToken`, `rejectSameFile`.
  - **What breaks without it:** There is no end-to-end compression, decompression, or inspection pipeline.
- **`src/main.cpp`**
  - **What it does:** Parses CLI arguments (`compress`, `compress --words`, `decompress`, `show`) and catches exceptions to print `Input error: ...` cleanly.
  - **Key functions:** `main`.
  - **What breaks without it:** The command-line executable has no entry point or unified error reporting.

---

## 3. Twenty Likely Viva Questions and Answers

1. **Why is `symbol` a `std::string` in `HuffmanNode` instead of a single `char` or `uint8_t`?**
   So one `HuffmanNode` and one `HuffmanTree` handle both 1-byte symbols (mode 1) and multi-byte ASCII word tokens (mode 2) uniformly (`include/HuffmanNode.h`, `HuffmanTree::buildCodeTable`).
2. **What happens if a byte value is `0x00` inside a `std::string`?**
   `std::string` tracks explicit length (`.size()`), not null terminators, so `symbol.assign(1, '\0')` preserves `0x00` safely, and `HashTable::computeHash` adds `1` per byte so `"\0"` and `"\0\0"` have distinct hashes.
3. **Why do we cast bytes to `unsigned char` before indexing the 256-entry frequency array?**
   On x86_64 Linux, `char` is signed (`-128..127`). Bytes `128..255` would index negative offsets without `unsigned char` (`Compressor::compressFile`, `Compressor::showFile`, `HuffmanTree::getCodeByByte`).
4. **How do you guarantee deterministic trees when two nodes share the same frequency?**
   `MinHeap::isSmaller` and `SortedList::isSmaller` compare `first->order < second->order` on frequency ties. Leaves receive `0..k-1` in deterministic order (byte value or first appearance), and merges get `k, k+1, ...` (`HuffmanTree::buildWithHeap`).
5. **What are the parent and child index formulas in `MinHeap`?**
   For 0-based indexing at `index`, parent is `(index - 1) / 2`, left child is `2 * index + 1`, and right child is `2 * index + 2` (`MinHeap::siftUp`, `MinHeap::siftDown`).
6. **Why does `MinHeap::extractMin` copy `nodes.back()` to `nodes[0]` before calling `siftDown(0)`?**
   Removing from index `0` directly would require shifting all elements (`O(k)`). Replacing root with the last leaf keeps the complete tree shape intact and restores heap order in `O(log k)` (`MinHeap::extractMin`).
7. **Why does `HuffmanTree` disable copy construction and copy assignment?**
   `HuffmanTree` owns raw `HuffmanNode*` pointers and frees them in `~HuffmanTree()`. Shallow copying would cause double-free crashes (`include/HuffmanTree.h`). Same rule applies to `SortedList` (`ListNode*`) and `HashTable` (`HashEntry*`).
8. **What happens if `buildWithHeap` or `readFromBits` throws partway through?**
   `buildWithHeap` catches exceptions, extracts and destroys every remaining node in the heap, and calls `clear()`. `readNodeFromBits` catches exceptions after building `leftChild` and calls `destroySubtree(leftChild)` before rethrowing (`src/HuffmanTree.cpp`).
9. **How is a single-symbol file handled, and why not give it an empty code?**
   When `root->isLeaf()` is true, `HuffmanTree::buildCodeTable` detects `currentCode.empty()` and assigns `"0"`. Otherwise `1000` copies of `'a'` would encode to 0 bits, hiding truncation (`Compressor::decompressFile`).
10. **Why is no symbol code ever a prefix of another symbol code?**
    Only leaves hold symbols (`HuffmanTree::buildCodeTable`), and internal nodes never hold symbols, so no symbol path can end at an ancestor of another symbol's leaf.
11. **How does `BitWriter` pack bits and pad the last byte?**
    Bits are placed MSB first using `1u << (7 - bitCount)` (`BitWriter::writeBit`). `BitWriter::flush()` pushes `currentByte`, whose unwritten lower bits are already `0`.
12. **Why is `reader.alignToByte()` called between reading the tree and reading the data?**
    The serialized tree is padded to a whole byte before the data block starts (`Compressor::compressFile`), so `BitReader::alignToByte()` skips any remaining tree padding bits in that byte (`Compressor::decompressFile`).
13. **Why does the file format store `originalSize` in the 13-byte header?**
    The final data byte may contain up to 7 trailing zero padding bits. Knowing `originalSize` tells `Compressor::decompressFile` exactly when to stop decoding.
14. **Why must `decompressFile` never call `outputBytes.reserve(originalSize)`?**
    A damaged or crafted file could state `originalSize = 2^64 - 1`, causing an immediate `std::bad_alloc` or OOM kill (`Compressor::decompressFile`).
15. **How does `decompressFile` avoid leaving half-written files on damaged input?**
    It decodes the entire output into a `std::vector<uint8_t>` in memory first, and calls `writeBinaryFile` only after all bytes are verified (`Compressor::decompressFile`).
16. **When is Mode 0 (stored unchanged) selected?**
    When the input is empty or when `13 + treeBytes.size() + dataBytes.size() >= 13 + originalSize`, capping expansion at 13 bytes (`Compressor::compressFile`).
17. **Why does `HashTable` use an `orderedEntries` vector alongside `buckets`?**
    Separate chaining scatters entries across buckets, so `orderedEntries` preserves exact first-appearance order `0..k-1` in `O(1)` lookup and keeps pointers intact during `HashTable::rehash()`.
18. **How does `HashTable` keep `O(1)` expected lookup time as `k` grows?**
    Before inserting a new key that would make `(size + 1) / bucketCount > 0.75`, `HashTable::increment` calls `HashTable::rehash()` to double `buckets` and redistribute all existing entries.
19. **Why does `compare_queues` show `SortedList` winning at `k = 16`?**
    At `k = 16`, `SortedList::extractMin` does 0 comparisons and `SortedList::insert` stops early (`137` total comparisons), whereas `MinHeap::siftDown` checks both children (`156` comparisons). Above `k = 64`, `O(k log k)` dominates `O(k^2)` (`bench/compare_queues.cpp`).
20. **How does word tokenization handle long letter runs and non-ASCII bytes?**
    `nextWordToken` in `src/Compressor.cpp` groups contiguous ASCII letters (`A-Z`, `a-z`) up to 255 bytes (so the length fits in an 8-bit field) and emits every other byte (spaces, punctuation, digits, UTF-8 bytes) as a 1-byte token.
