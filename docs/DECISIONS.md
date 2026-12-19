# Design Decisions

## 1. Array-Based Min-Heap vs. Linked Binary Heap

- **Decision:** Store the min-heap in a contiguous `std::vector<HuffmanNode*>` and compute child and parent positions with index arithmetic (`(index - 1) / 2`, `2 * index + 1`, `2 * index + 2`).
- **Other options:** A pointer-based binary heap with explicit parent, left, and right pointers per queue node, or a pairing/Fibonacci heap.
- **Why this one was chosen:** An array-based binary heap has no per-node pointer overhead for the queue structure itself, keeps sibling nodes adjacent in memory for cache locality, and makes `siftUp` and `siftDown` short and transparent.
- **Cost:** Occasional `vector` reallocation as elements are inserted, though in this project the initial symbol count is small and shrinking during merges does not reallocate.
- **Why it matters to this project:** A clean array heap is easy to inspect and directly demonstrates `O(log k)` priority queue operations without hidden library behavior.

## 2. Tie-Breaking by Insertion and Merge Order

- **Decision:** Every `HuffmanNode` stores an integer `order` assigned sequentially (starting at 0 for leaves and continuing for each merged internal node), and `isSmaller` compares `order` whenever frequencies are equal.
- **Other options:** Breaking ties arbitrarily (depending on heap positions) or breaking ties by symbol string comparison.
- **Why this one was chosen:** Standard heap `siftUp` and `siftDown` movements scramble equal-key elements over time unless an explicit secondary key exists. Assigning `order` keeps every build 100% deterministic across both `MinHeap` and `SortedList`.
- **Cost:** One `int` (4 bytes) per `HuffmanNode` and one extra integer comparison on frequency ties.
- **Why it matters to this project:** `MinHeap` and `SortedList` must produce the exact same extraction sequence and identical compressed bytes for the same input file.

## 3. Raw Bytes vs. Text Characters

- **Decision:** Treat input files as raw bytes indexed by `unsigned char` (0..255) in byte mode, rather than decoding UTF-8 code points or using signed `char`.
- **Other options:** Decoding UTF-8 Unicode characters or indexing a 256-entry array directly with signed `char`.
- **Why this one was chosen:** Signed `char` values from 128 to 255 are negative on x86_64 Linux, which would index out of bounds. Treating the file as raw `unsigned char` bytes works identically on binary files, ASCII text, and multi-byte UTF-8 files like Urdu text.
- **Cost:** Multi-byte UTF-8 sequences are counted as individual bytes in byte mode rather than whole characters.
- **Why it matters to this project:** A file compressor must reproduce arbitrary binary and UTF-8 files byte for byte without encoding assumptions.

## 4. Single-Symbol Case

- **Decision:** When the input has only one distinct symbol, keep the root as a leaf node and assign it the single-bit code `"0"`.
- **Other options:** Adding a dummy sibling node with frequency 0, or writing an empty code string (0 bits per symbol).
- **Why this one was chosen:** An empty code string would encode 1,000 copies of `'a'` in 0 bits, hiding truncation errors and making decoding ambiguous. A dummy leaf wastes tree bits and complicates serialization. Assigning `"0"` to the single leaf keeps the tree valid with one node.
- **Cost:** One bit per symbol occurrence instead of zero bits, plus a special-case check during code generation and decoding.
- **Why it matters to this project:** Single-byte and repeated-byte files (such as 1,000 copies of `'a'`) compress deterministically and reject truncated inputs.

## 5. Recursive Traversal and Tree Depth

- **Decision:** Generate the code table and destroy the tree using recursive preorder and postorder traversals.
- **Other options:** An explicit manual stack (`std::vector`) for iterative DFS.
- **Why this one was chosen:** Recursive traversals mirror the tree definition directly and take only a few lines of readable code. In a valid Huffman tree, reaching depth `d` requires at least `F(d + 2)` total frequency (Fibonacci growth), so for any 64-bit file size (`< 2^64`) the true tree depth never exceeds 92, well within the default call stack.
- **Cost:** Each level uses one stack frame, so the decoder must enforce a maximum depth limit on untrusted input to prevent stack overflow from a corrupted stream of consecutive `0` bits.
- **Why it matters to this project:** Code generation visits `O(k)` nodes cleanly while staying safe against stack overflow on damaged files.

## 6. Single Owner for Tree Nodes and Disabled Copying

- **Decision:** `HuffmanTree` owns every `HuffmanNode` in its tree, deletes all nodes recursively in `~HuffmanTree()`, and deletes its copy constructor and copy assignment operator (`= delete`).
- **Other options:** Implementing deep-copy constructors or using `std::shared_ptr` / `std::unique_ptr`.
- **Why this one was chosen:** Smart pointers are disallowed by project rules, and raw pointer copying would create shallow aliases that cause double-free errors on destruction. Disabling copying makes ownership unambiguous at compile time.
- **Cost:** A `HuffmanTree` object cannot be copied by value and must be built in place or passed by reference.
- **Why it matters to this project:** Guarantees zero memory leaks and zero double-free crashes under AddressSanitizer.

## 7. MSB-First Bit Packing and Byte-Aligning the Tree

- **Decision:** Pack bits most significant bit first inside `BitWriter` and `BitReader`, and pad the serialized Huffman tree to a whole byte before the encoded data begins.
- **Other options:** Least significant bit first packing, or concatenating data bits immediately after the last tree bit without byte alignment.
- **Why this one was chosen:** MSB-first order matches left-to-right binary code notation (`01011000` is literally `0x58`), making hex dumps readable by hand. Padding the tree separately keeps tree encoding independent from payload encoding and simplifies byte-level sizing checks.
- **Cost:** At most 7 padding bits between the tree and the compressed data (less than 1 byte per file).
- **Why it matters to this project:** The serialized tree for `abracadabra` matches the exact 7-byte hex sequence in the specification (`58 4b 1d 91 62 b9 00`).

## 8. Storing the Huffman Tree vs. Storing Frequencies

- **Decision:** Write the Huffman tree shape and leaf symbols in preorder (`0` for internal, `1` + symbol for leaf) instead of storing the frequency table.
- **Other options:** Storing the full 256-entry frequency table (2,048 bytes) or storing `(symbol, frequency)` pairs.
- **Why this one was chosen:** Storing the tree takes `10k - 1` bits (at most 320 bytes for 256 byte symbols), which is far smaller than storing 64-bit frequencies, and lets the decoder rebuild the exact decoding tree directly without running the min-heap again.
- **Cost:** The decoder depends on the serialized tree bits being well-formed and cannot reconstruct symbol frequencies from the header.
- **Why it matters to this project:** Keeps header overhead small enough that even tiny texts like `abracadabra` (11 bytes) and short repeated texts compress cleanly.

## 9. Storing the Original Size in the Header

- **Decision:** Store the original uncompressed file size as an 8-byte unsigned little-endian integer in the header.
- **Other options:** Adding a pseudo-EOF symbol (`256`) to the alphabet, or writing a bit-padding count byte.
- **Why this one was chosen:** A pseudo-EOF symbol adds a 257th code to byte mode, breaking 8-bit leaf encoding (`1 + 8 = 9` bits) and enlarging all leaf codes. Storing the original size works identically in byte mode, word mode, and stored mode, and lets the decoder stop cleanly before the zero-padding bits in the final byte.
- **Cost:** 8 bytes in the fixed 13-byte header.
- **Why it matters to this project:** Ensures exact byte-for-byte restoration for both byte-level and word-level Huffman files without corrupting the last few padding bits.

## 10. Stored Mode Fallback (Mode 0)

- **Decision:** Fall back to storing the original bytes unchanged (mode `0`) whenever the input is empty or `13 + treeBytes + dataBytes >= 13 + originalSize`.
- **Other options:** Always writing Huffman-coded output even when the file grows larger than the raw data plus header.
- **Why this one was chosen:** Tiny files, uniform random files, and already-compressed files have little or no redundancy, so the tree header would cause unbounded expansion. Mode `0` caps worst-case growth at exactly 13 bytes.
- **Cost:** One mode check and storing the raw payload when Huffman does not shrink the file.
- **Why it matters to this project:** Ensures predictable worst-case file sizes (13 bytes for empty, 14 for single byte, 269 for all 256 byte values).

## 11. Refusing to Trust the Header Size and In-Memory Decoding

- **Decision:** Never call `reserve(originalSize)` from the header's size field, and finish decoding completely in memory before opening the output file.
- **Other options:** Pre-allocating an `originalSize` byte buffer upfront, or streaming decoded bytes directly to the output file as bits are read.
- **Why this one was chosen:** A corrupted or malicious header could claim `2^64 - 1` bytes and crash the program with `std::bad_alloc` or an out-of-memory kill. Streaming directly to disk would leave a truncated or garbage output file whenever the input fails halfway through.
- **Cost:** Output buffer grows dynamically during decoding and holds the decoded file in memory before writing.
- **Why it matters to this project:** Damaged or truncated inputs fail cleanly with an error message and never leave behind a half-written output file.

## 12. Min-Heap vs. Sorted Linked List for Huffman Construction

- **Decision:** Use `MinHeap` as the default priority queue in production compression and keep `SortedList` strictly for verification and benchmarking.
- **Other options:** Using `SortedList` everywhere because byte mode only has at most `k = 256` distinct symbols.
- **Why this one was chosen:** `SortedList` takes `O(k)` per insertion (`O(k^2)` overall), while `MinHeap` takes `O(log k)` per insertion and extraction (`O(k log k)` overall). Even though `k <= 256` in byte mode hides the difference, word mode raises `k` into the thousands where `O(k^2)` becomes orders of magnitude slower.
- **Cost:** Maintaining `MinHeap` (`siftUp` and `siftDown`) is slightly more code than inserting into a sorted list, and for very small `k` (such as `k = 16`), a sorted list can perform fewer comparisons because `extractMin` makes zero comparisons and `insert` stops early.
- **Why it matters to this project:** Directly demonstrates why `O(k log k)` scaling beats `O(k^2)` as alphabet size `k` grows in word-level compression.

## 13. Separate Chaining vs. Open Addressing in HashTable

- **Decision:** Implement `HashTable` with separate chaining (`HashEntry*` singly linked lists per bucket) alongside an `orderedEntries` vector tracking first-appearance order.
- **Other options:** Open addressing with linear probing, quadratic probing, or double hashing.
- **Why this one was chosen:** With separate chaining, each `HashEntry` stays at a fixed heap address across bucket rehashes, so `orderedEntries` pointers remain valid without rewriting index maps, and chains degrade gracefully under hash collisions.
- **Cost:** One pointer (`next`) per `HashEntry` plus dynamic allocation per distinct key.
- **Why it matters to this project:** Word-mode symbol counting needs exact first-appearance order (`0 .. k-1`) and safe collision handling even when keys map to the same bucket.

## 14. Load Factor Threshold of 0.75 and Doubling Bucket Count

- **Decision:** Double the bucket array and rehash whenever inserting a new distinct key would push the load factor strictly above `0.75` (`(size + 1) * 4 > buckets * 3`).
- **Other options:** Thresholds such as `0.5` or `1.0`, or resizing by fixed increments instead of doubling.
- **Why this one was chosen:** Doubling guarantees `O(1)` amortized insertion cost across any number of distinct tokens, and keeping the load factor at or below `0.75` limits average bucket chain length to less than 1 entry.
- **Cost:** At least 25% of buckets remain empty on average, and a single resize takes `O(k)` time to relink entries.
- **Why it matters to this project:** Prevents bucket chains from slowing down word-mode tokenization on large text files with thousands of distinct words.

## 15. Word Token Definition (Runs of ASCII Letters up to 255 Bytes)

- **Decision:** Define a word token as a contiguous run of ASCII letters (`A-Z` or `a-z`) split at most every 255 bytes, and treat every other byte (spaces, punctuation, digits, newlines, UTF-8 bytes) as a 1-byte token by itself.
- **Other options:** Splitting only on whitespace (`' '`, `'\n'`, `'\t'`) with arbitrary-length tokens.
- **Why this one was chosen:** Whitespace splitting lumps punctuation with words (making `"cat"` and `"cat,"` different symbols) and allows arbitrarily long tokens that cannot fit in an 8-bit leaf length field. Splitting ASCII letter runs at 255 bytes caps every leaf length to 1 byte (`1..255`) and compresses spaces, punctuation, and repeated words cleanly.
- **Cost:** Non-English UTF-8 words are tokenized byte by byte, and runs of more than 255 ASCII letters (such as 1,000 copies of `'a'`) emit multiple 255-byte tokens.
- **Why it matters to this project:** Produces dramatic size savings on structured English text (`the cat ` repeated 500 times drops from 1,271 bytes to 399 bytes) while remaining 100% lossless on arbitrary binary data.
