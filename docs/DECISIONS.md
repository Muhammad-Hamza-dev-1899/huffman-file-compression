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
