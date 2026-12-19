# Benchmark and Compression Results

## 1. Priority Queue Comparison (`make bench`)

Output from `./compare_queues` using a fixed pseudo-random seed across symbol counts `k` from 16 to 16,384:

```text
=== Priority Queue Benchmark: MinHeap vs. SortedList ===
k            Heap Comp       List Comp  Heap Time (ms)  List Time (ms)
----------------------------------------------------------------------
16                 156             137          0.0047          0.0038
64                1124            2474          0.0126          0.0179
256               6453           38828          0.0480          0.0977
1024             33899          610268          0.2447          2.1132
4096            168102         9729819          1.3420         53.8634
16384           803107       156489179          7.2172       1390.8193
```

### What the numbers show

- **Small `k` where the heap does not win (`k = 16`):** At `k = 16`, `SortedList` performed fewer comparisons (`137` vs. `156`) and finished faster (`0.0038 ms` vs. `0.0047 ms`). `SortedList::extractMin` performs zero comparisons and `SortedList::insert` stops scanning as soon as it passes smaller nodes, while `MinHeap::siftDown` performs up to two child comparisons per level.
- **Crossover in byte-mode range (`k = 64` to `256`):** By `k = 64`, `MinHeap` already cuts comparisons in half (`1,124` vs. `2,474`), and by `k = 256` (the maximum alphabet size of byte mode), `MinHeap` uses 6.0x fewer comparisons (`6,453` vs. `38,828`) and roughly half the runtime (`0.0480 ms` vs. `0.0977 ms`).
- **Word-mode scale (`k = 1,024` to `16,384`):** Because `SortedList` scales as `O(k^2)` while `MinHeap` scales as `O(k log k)`, doubling `k` multiplies `SortedList` work by ~4x. At `k = 16,384`, `SortedList` needs `156,489,179` comparisons and `1.39` seconds, whereas `MinHeap` needs only `803,107` comparisons (194.9x fewer) and `7.22 ms` (192.7x faster).

---

## 2. Byte Mode vs. Word Mode on Three Real Text Files

Measured directly with `./huff compress` and `./huff compress --words`:

| File | Original (bytes) | Byte Mode (bytes) | Byte Ratio | Word Mode (bytes) | Word Ratio |
|---|---:|---:|---:|---:|---:|
| `/usr/share/common-licenses/GPL-3` | 35149 | 20360 | 57.92% | 18546 | 52.76% |
| `/usr/share/common-licenses/MPL-2.0` | 16726 | 9667 | 57.80% | 8989 | 53.74% |
| `/usr/share/common-licenses/Apache-2.0` | 11358 | 6428 | 56.59% | 6581 | 57.94% |

### Interpretation

- On larger English prose (`GPL-3` and `MPL-2.0`), word mode shrinks the output further (`52.76%` vs. `57.92%`, and `53.74%` vs. `57.80%`) because whole recurring words such as `"the"`, `"of"`, `"and"`, and `"License"` receive short Huffman codes instead of encoding one character at a time.
- On the smaller `Apache-2.0` file (`11,358` bytes), byte mode beats word mode (`6,428` bytes vs. `6,581` bytes). In word mode, the serialized tree stores `1 + 8 + 8 * L` bits for every distinct word, so when a file is small and has many distinct words used only a few times, the larger tree header outweighs the shorter data stream.

---

## 3. Core Regression Corpus Sizes

Verified by `tests/roundtrip.sh` with `cmp`:

| Input | Original (bytes) | Byte Mode (bytes) | Word Mode (`--words`, bytes) |
|---|---:|---:|---:|
| Empty file | 0 | 13 | 13 |
| `a` | 1 | 14 | 14 |
| `a` repeated 1000 times | 1000 | 140 | 507 |
| Every byte value 0..255 once | 256 | 269 | 269 |
| `abracadabra` | 11 | 23 | 24 |
| `the cat ` repeated 500 times | 4000 | 1271 | 399 |
| `x` repeated 600 times + space | 601 | 92 | 364 |

- Files with zero redundancy or overhead larger than any savings (`empty`, `a`, `0..255`, and `abracadabra` in `--words` mode) cleanly trigger stored mode (`mode 0`), capping file growth at the 13-byte header.
- Highly repetitive word text (`the cat ` repeated 500 times) drops from `4,000` bytes to `1,271` bytes in byte mode (`31.78%`) and `399` bytes in word mode (`9.98%`).
