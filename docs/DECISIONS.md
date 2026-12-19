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
