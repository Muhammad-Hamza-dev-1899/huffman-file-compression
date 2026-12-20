# Huffman project review

Reviewed the local C++17 project at commit `02e7b22` against the Fall 2026 DSA Project 13 scope. The follow-up fixes cover node ownership and output replacement. The PDF and style example are local, ignored files.

## Reproduce the evidence

Run from the project root with g++, Make, Bash, GNU coreutils and Python 3.

```sh
make -B test
python3 tests/verify_results.py
make bench
make sanitize
```

The six test programs and CLI suite passed, including a separate run with AddressSanitizer and UndefinedBehaviorSanitizer. LeakSanitizer required running outside the traced sandbox. The shell suite compares restored bytes with cmp. It also rejects all 216 single-bit changes to the 27-byte abracadabra archive and all 864 strict prefixes of five archives (17 + 27 + 144 + 273 + 403). Each of those failures must exit with status 1 and leave no new output. This covers selected archives. CRC-32 cannot guarantee detection of every possible change.

The independent Python test builds a reference tree with two sorted queues, uses zlib for CRC-32, packs the tree and data separately, and compares the complete archive, displayed ratio and restored bytes. It also compares every nonempty byte code table from show, including files that fall back to raw storage. All 24 archives matched. Missing system licenses are reported as skips on other machines. File contents may differ by distribution.

Each row gives input bytes, then archive bytes with mode in parentheses, ratio and entropy/mean code length for byte mode followed by word mode. Units are bits per byte and bits per token respectively. For stored files these are the candidate Huffman statistics. The entropy test requires at least two symbols.

```text
case input archive(mode) ratio H/L per symbol, byte then word
empty 0 17(0) n/a n/a 17(0) n/a n/a
one 1 18(0) 1800.00% n/a 18(0) 1800.00% n/a
repeat 1000 144(1) 14.40% n/a 511(2) 51.10% 0.81128/1.00000
all256 256 273(0) 106.64% 8.00000/8.00000 273(0) 106.64% 7.68650/7.75728
abra 11 27(1) 245.45% 2.04037/2.09091 28(0) 254.55% n/a
cat 4000 1275(1) 31.88% 2.50000/2.50000 403(2) 10.07% 1.50000/1.50000
long 601 96(1) 15.97% 0.01776/1.00000 368(2) 61.23% 1.50000/1.50000
Urdu 3000 1412(1) 47.07% 3.64441/3.66667 1428(2) 47.60% 3.64441/3.66667
random 100000 100017(0) 100.02% 7.99817/8.00000 100017(0) 100.02% 8.29508/8.31177
GPL-3 35149 20364(1) 57.94% 4.57328/4.60941 18550(2) 52.78% 5.36581/5.39285
MPL-2.0 16726 9671(1) 57.82% 4.53704/4.57491 8993(2) 53.77% 4.72631/4.75700
Apache-2.0 11358 6432(1) 56.63% 4.42672/4.45122 6585(2) 57.98% 4.32552/4.34300
```

The benchmark reproduced all six pairs of key comparison counts in [RESULTS](RESULTS.md). The table gives median times across five invocations on an Intel Core i5-13420H with g++ 15.2.0 and -O2. Other processes can affect timings. Timings include construction, code generation and destruction. Trace labels are now formatted only when requested. Use counts for the algorithm comparison.

```text
k            Heap Comp       List Comp  Heap Time (ms)  List Time (ms)
16                 156             137          0.0042          0.0041
64                1124            2474          0.0112          0.0158
256               6453           38828          0.0489          0.0979
1024             33899          610268          0.2424          2.1097
4096            168102         9729819          1.3361         47.2222
16384           803107       156489179          7.5419       1451.7175
```

## What to explain in the viva

1. **Heap invariant.** Every parent precedes its children by (frequency, creation order). The array need only satisfy this local ordering. Byte leaves enter in increasing byte order, word tokens in first-seen order. A sorted list pays up to linear time on insertion for constant-time removal. A heap pays logarithmic time for both operations, amortized for insertion.
2. **Why greedy works.** In an optimal full prefix tree, take two sibling leaves at maximum depth. Moving the two smallest weights there by exchanging labels cannot increase the weighted path length. Contract those siblings into one leaf. Expanding it adds exactly their combined weight to the cost, so an optimal solution to the smaller problem gives an optimal full tree. Repeat until one root remains.
3. **Why decoding works.** Only leaves carry symbols, so no code can prefix another. Each merge reduces the queue size by one. Thus k leaves require k−1 internal nodes, giving 2k−1 markers plus 8k byte-label bits. A single leaf uses code 0. The decoder stops at the original byte count and checks both padding and CRC.
4. **What the ratio measures.** For abracadabra the merge costs sum to 2 + 4 + 6 + 11 = 23 bits. The mean is 23/11 = 2.09091. With p equal to relative frequency, H = −Σp log₂ p = 2.04037. For k ≥ 2, H ≤ mean < H + 1 applies to codes alone. The file occupies 17 + ceil(49/8) + ceil(23/8) = 27 bytes. It beats the stored alternative of 28 bytes while exceeding the 11-byte original. The CLI reports 100 × archive/original. Percentage saved is 100 minus that ratio.
5. **What a word means.** ASCII letter runs split at 255 bytes. Every remaining byte, including spaces, is a token. Urdu round-trips as UTF-8 bytes. The top-ten display includes separators. A load factor of 0.75 limits average occupancy, while individual chains can still be long. Rehashing preserves first-seen order.
6. **Space costs.** Visiting 2k−1 nodes takes linear visits. Copying prefixes and keeping codes can cost O(kh). Recursion has O(h) frames and the live prefix strings can total O(h²). The decoder caps depth at 92. The program buffers entire files and copies the payload into BitReader.

## Follow-up fixes and regression checks

- **Ownership.** During a merge, cleanup follows the subtree from extraction to insertion. Once the heap accepts the parent, only the outer cleanup handles a trace failure. The hash table holds a new entry in a unique_ptr until its owner list accepts it. Top-ten selection reserves space before extraction.
- **Allocation failures.** tests/test_failures.cpp uses the GNU linker on 64-bit Linux to fail successive operator new calls in the test executable only. The sample heap trace exercised 56 failure points and the hash table exercised six. The counts depend on the build.
- **Output preservation.** The CLI test caps file writes at five bytes for both compression and decompression. It verifies that the original destination survives, no temporary file remains and a later successful replacement leaves another hard link unchanged. See README for permission and symlink behavior.

## Before submission

- Confirm the proposed team responsibilities and complete the scope sheet if required. The PDF is ignored by Git.
- Record the license file versions if reproducing the measurements elsewhere. The three license files illustrate a tradeoff and cannot establish a universal file-size cutoff. The historical memory figures in DECISIONS section 17 were not independently reproduced.
- Demonstrate show --steps on abracadabra, compare both modes on repeated text and use cmp to prove restoration.
