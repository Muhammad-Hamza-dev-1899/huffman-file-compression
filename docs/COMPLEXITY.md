# Time and Space Complexity Analysis

Notation used throughout this document:

- `n`: input file size in bytes.
- `k`: number of distinct symbols (`k <= 256` in byte mode; `k <= n` in word mode).
- `h`: height of the Huffman tree (`h <= k - 1`, and `h <= 92` for any valid file with size `< 2^64`).
- `B`: bucket array size in `HashTable` (`k <= 0.75 * B` after initialization and rehashing).
- `C`: compressed file size in bytes.

---

## 1. `HuffmanNode`

| Operation | Time | Space | Reason |
|---|---|---|---|
| Constructors | `O(len(symbol))` | `O(len(symbol))` | Copies the symbol string (1 byte in byte mode, at most 255 bytes in word mode) and sets fields. |
| `isLeaf` | `O(1)` | `O(1)` | Checks whether both `left` and `right` pointers are null. |

---

## 2. `MinHeap`

The heap holds at most `k` node pointers in a contiguous `std::vector<HuffmanNode*>`.

| Operation | Time | Space | Reason |
|---|---|---|---|
| `insert` | `O(log k)` amortized | `O(1)` extra | Appends at the end and calls `siftUp`, walking at most `floor(log2 k)` parent levels. |
| `extractMin` | `O(log k)` | `O(1)` extra | Swaps the last element into index 0 and calls `siftDown`, walking at most `floor(log2 k)` child levels. |
| `siftUp` / `siftDown` | `O(log k)` | `O(1)` | Moves one pointer along a single root-to-leaf path in a complete binary tree of size `<= k`. |
| `isSmaller` | `O(1)` | `O(1)` | Compares two `uint64_t` frequencies and at most two `int` order numbers. |
| `size`, `isEmpty`, `getComparisons`, `getNodes` | `O(1)` | `O(1)` | Reads vector size, counter, or const reference directly. |
| Overall structure | — | `O(k)` | Stores `<= k` pointers in `nodes`. |

---

## 3. `SortedList`

The sorted list stores `<= k` pointers in a singly linked list ordered by `(frequency, order)`.

| Operation | Time | Space | Reason |
|---|---|---|---|
| `insert` | `O(k)` | `O(1)` extra | Scans linearly from `head` until finding the first larger node, then allocates one `ListNode`. |
| `extractMin` | `O(1)` | `O(1)` | Unlinks and deletes `head` directly because the smallest element is always first. |
| `size`, `isEmpty`, `getComparisons` | `O(1)` | `O(1)` | Reads stored integer counters directly. |
| `~SortedList` | `O(k)` | `O(1)` | Walks and deletes every remaining `ListNode` wrapper. |
| Overall structure | — | `O(k)` | One `ListNode` (`data` pointer + `next` pointer) per queued node. |

---

## 4. `HashTable`

Uses separate chaining with a polynomial hash and doubles `buckets` whenever `(size + 1) / B > 0.75`.

| Operation | Time | Space | Reason |
|---|---|---|---|
| `computeHash` | `O(L)` | `O(1)` | Loops once over the key's `L` bytes (`1 <= L <= 255`, so `O(1)` bounded per word token). |
| `increment` | `O(1)` expected, `O(k)` worst | `O(1)` amortized | Load factor `<= 0.75` keeps average chain length `< 1`; doubling `buckets` makes rehashing `O(1)` amortized. A single resize or a long collision chain can cost O(k). |
| `rehash` | `O(k + B)` = `O(k)` | `O(B)` = `O(k)` | Allocates `2 * B` bucket pointers and relinks all `k` existing entries without reallocating them. |
| `contains`, `getCount`, `getOrder` | `O(1)` expected, `O(k)` worst | `O(1)` | Computes bucket index in `O(L)` and walks that bucket's chain. |
| `getKeyAt`, `getCountAt` | `O(1)` | `O(1)` | Direct index lookup in `orderedEntries`. |
| `getBucketsInUse`, `getLongestChain` | `O(B + k)` = `O(k)` | `O(1)` | Walks each of the `B` buckets and all `k` chained entries once. |
| `size`, `getBucketCount`, `loadFactor` | `O(1)` | `O(1)` | Reads vector sizes directly. |
| `~HashTable` | `O(k)` | `O(1)` | Frees each of the `k` `HashEntry` nodes in `orderedEntries`. |
| Overall structure | — | `O(k * L_avg + B)` | Stores `k` keys and entries plus `B` bucket pointers (`B < 8/3 * k` after growth). |

---

## 5. `BitWriter`, `BitReader`, and `Checksum`

| Operation | Time | Space | Reason |
|---|---|---|---|
| `BitWriter::writeBit` | `O(1)` amortized | `O(1)` extra | Sets one bit in `currentByte` and appends to `buffer` every 8 bits. |
| `BitWriter::writeBits(s)` | `O(len(s))` | `O(len(s) / 8)` | Calls `writeBit` once per character in the code string. |
| `BitWriter::writeByte` | `O(1)` | `O(1)` | Emits exactly 8 bits via shifts. |
| `BitWriter::flush`, `getTotalBits` | `O(1)` | `O(1)` | Pushes the partial `currentByte` if `bitCount > 0`. |
| `BitReader::readBit` | `O(1)` | `O(1)` | Extracts one bit by shift and mask at `(byteIndex, bitIndex)`. |
| `BitReader::readByte` | `O(1)` | `O(1)` | Calls `readBit` 8 times. |
| `BitReader::alignToByte` | `O(1)` | `O(1)` | Reads at most 7 remaining padding bits in the current byte and checks each is `0`. |
| `computeCrc32` | `O(n)` | `O(1)` | Processes 8 bits per byte over `n` bytes without a lookup table. |
| Overall buffer space | — | `O(C)` | Holds the written or read byte vector in memory. |

---

## 6. `HuffmanTree`

A tree with `k` leaves has `2k - 1` total nodes (`k` leaves and `k - 1` internal nodes).

| Operation | Time | Space | Reason |
|---|---|---|---|
| `buildWithHeap` | `O(k log k)` | `O(k)` | Inserts `k` leaves and runs `k - 1` merges (`2` extractions + `1` insertion each) using `MinHeap`, then fills the code table. |
| `buildWithSortedList` | `O(k^2)` | `O(k)` | Performs `2k - 1` sorted-list insertions costing up to `O(k)` each. |
| `generateCodeTable` / `buildCodeTable` | `O(k * h)` (`O(k log k)` typical) | `O(h)` stack + `O(k * h)` codes | Visits all `2k - 1` nodes in one preorder traversal and copies the current code prefix along tree edges. |
| `getCodeByByte`, `getCodeByOrder` | `O(1)` | `O(1)` | Direct array lookup in `byteCodes[256]` or `codesByOrder[k]`. |
| `writeToBits` | `O(k + sum len(symbol_i))` | `O(h)` stack | Visits `2k - 1` nodes and writes `10k - 1` bits in byte mode, or `2k - 1 + sum(8 + 8 * len(symbol_i))` bits in word mode. |
| `readFromBits` | `O(k + sum len(symbol_i))` expected | `O(k + h)` | Reconstructs `2k - 1` nodes in preorder up to depth 92, checks duplicate symbols in `O(1)`, and skips building the code table. |
| `printSideways` | `O(k)` | `O(h)` stack | Visits every tree node once in reverse inorder. |
| `clear` / `~HuffmanTree` | `O(k)` | `O(h)` stack | Postorder traversal deletes all `2k - 1` owned `HuffmanNode` objects. |

---

## 7. Top-10 Word Selection in `show --words`

`selectTopTenWords` scans all `k` distinct words from `HashTable` once, inserting each into a `MinHeap` and immediately calling `extractMin` (and deleting the evicted node) whenever `topHeap.size() > 10`.

- **Why it costs `O(k log 10)` and not `O(k log k)`:** The heap never holds more than `11` elements (`10` retained candidates plus `1` newly inserted candidate before eviction). Every `insert` and `extractMin` therefore walks at most `floor(log2 11) = 3` levels (`O(log 10)` = `O(1)` per word), so across `k` words the total time is `O(k log 10)` and auxiliary heap space is `O(10) = O(1)` instead of inserting all `k` entries into a heap of size `k` (`O(k log k)`).

---

## 8. Full `compress` and `decompress`

### Byte Mode (`compress`)

- **Counting and CRC-32 passes:** `O(n)` time to count `n` bytes and compute the CRC-32 checksum.
- **Tree build & serialization:** `O(k log k)` time (`k <= 256`, which is constant-bounded).
- **Code table build:** `O(k * h)` time.
- **Bit encoding pass:** For k >= 2, each byte maps to a code of length `<= h <= k - 1`, and by Shannon's bound the total encoded bits across all `n` bytes is strictly less than `n * (log2 k + 1) <= 9n` (or falls back to mode `0`).
- **Total time:** `O(n + k log k) = O(n)` since `k <= 256`.
- **Total space:** `O(n)` for the input and output buffers plus `O(k)` for the frequency array, tree, and code table.

For k = 1 the root is a leaf of depth zero. The encoder explicitly writes one zero per occurrence. Empty input bypasses tree construction.

### Word Mode (`compress --words`)

- **Tokenization, counting, and CRC-32:** `O(n)` expected time (`n` bytes tokenized into `m <= n` tokens, each hashed in `O(|token|)` time so total hash work is `O(n)`, plus `O(n)` CRC-32).
- **Tree build & serialization:** `O(k log k + sum len(symbol_i))` time (`k <= n` distinct tokens, and `sum len(symbol_i) <= n`).
- **Encoding pass:** Re-tokenizes `n` bytes in `O(n)` time, looks up each token order in `O(1)` expected time via `HashTable`, and writes one bit per token for k = 1 and `< m * (log2 k + 1) = O(n log k)` code bits (total output is kept `<= n + 17` bytes via mode `0` fallback).
- **Total time:** `O(n + k log k + n log k)` expected (`O(nk + n log k)` worst case with long hash chains).
- **Total space:** `O(n)` (input buffer + `HashTable` storing distinct tokens whose lengths sum to `<= n` + `O(k)` tree + `<= n + 17` output bytes).

### `decompress` (Modes 0, 1, and 2)

- **Mode 0:** Validates the 17-byte header, copies `n` bytes, and verifies CRC-32 in `O(n)` time and `O(n)` space.
- **Modes 1 and 2:** Reads compressed buffer of size `C` bytes, rebuilds the tree up to depth 92 without allocating a code table (`O(k + sum len(symbol_i))` time), walks one tree edge per bit in `data` until `n` output bytes are emitted, verifies zero-padding and no trailing bytes, and verifies CRC-32.
- **Bit walk bound:** Every tree walk step consumes 1 bit from the compressed payload (`<= 8 * C` bits total), and because valid compressed files satisfy `C < 17 + n`, decoding takes expected `O(C + n) = O(n)` time in memory before opening the output file. Word-mode duplicate checks can add O(k²) time if keys collide.
- **Total space:** `O(C + n + k)` = `O(n)` (without ever pre-allocating from an untrusted header size).
