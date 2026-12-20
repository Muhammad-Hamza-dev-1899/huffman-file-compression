# Benchmark and Compression Results

## 1. Priority Queue Comparison (`make bench`)

These original timings predate the heap tracing fix. See [the review](REVIEW.md) for updated medians.

Output from `./compare_queues` using a fixed pseudo-random seed across symbol counts `k` from 16 to 16,384:

```text
=== Priority Queue Benchmark: MinHeap vs. SortedList ===
k            Heap Comp       List Comp  Heap Time (ms)  List Time (ms)
----------------------------------------------------------------------
16                 156             137          0.0110          0.0040
64                1124            2474          0.0337          0.0187
256               6453           38828          0.1341          0.1027
1024             33899          610268          0.5488          2.1317
4096            168102         9729819          2.6932         48.4140
16384           803107       156489179         12.7610       1492.8014
```

### What the numbers show

- **Small `k` where the heap does not win on comparisons (`k = 16`):** At `k = 16`, `SortedList` performed fewer comparisons (`137` vs. `156`). `SortedList::extractMin` performs zero comparisons and `SortedList::insert` stops scanning as soon as it passes smaller nodes, while `MinHeap::siftDown` performs up to two child comparisons per level. Sub-millisecond wall-clock timings at small `k` are too short to trust reliably across runs and machines, so comparison count is the stable metric there.
- **Crossover in byte-mode range (`k = 64` to `256`):** By `k = 64`, `MinHeap` already cuts comparisons in half (`1,124` vs. `2,474`), and by `k = 256` (the maximum alphabet size of byte mode), `MinHeap` uses 6.0x fewer comparisons (`6,453` vs. `38,828`).
- **Word-mode scale (`k = 1,024` to `16,384`):** Because `SortedList` scales as `O(k^2)` while `MinHeap` scales as `O(k log k)`, each fourfold increase in `k` at the larger sizes multiplies list comparisons by about 16. At `k = 16,384`, `SortedList` needs `156,489,179` comparisons and `1.49` seconds, whereas `MinHeap` needs only `803,107` comparisons (194.9x fewer) and `12.76 ms` (117.0x faster).

---

## 2. Byte Mode vs. Word Mode on Three Real Text Files

Measured directly with `./huff compress` and `./huff compress --words`:

| File | Original (bytes) | Byte Mode (bytes) | Byte Ratio | Word Mode (bytes) | Word Ratio |
|---|---:|---:|---:|---:|---:|
| `/usr/share/common-licenses/GPL-3` | 35149 | 20364 | 57.94% | 18550 | 52.78% |
| `/usr/share/common-licenses/MPL-2.0` | 16726 | 9671 | 57.82% | 8993 | 53.77% |
| `/usr/share/common-licenses/Apache-2.0` | 11358 | 6432 | 56.63% | 6585 | 57.98% |

### Interpretation

- On larger English prose (`GPL-3` and `MPL-2.0`), word mode shrinks the output further (`52.78%` vs. `57.94%`, and `53.77%` vs. `57.82%`) because whole recurring words such as `"the"`, `"of"`, `"and"`, and `"License"` receive short Huffman codes instead of encoding one character at a time.
- On the smaller `Apache-2.0` file (`11,358` bytes), byte mode beats word mode (`6,432` bytes vs. `6,585` bytes). In word mode, the serialized tree stores `1 + 8 + 8 * L` bits for every distinct word, so when a file is small and has many distinct words used only a few times, the larger tree header outweighs the shorter data stream.

---

## 3. Core Regression Corpus Sizes

Verified by `tests/roundtrip.sh` with `cmp`:

| Input | Original (bytes) | Byte Mode (bytes) | Word Mode (`--words`, bytes) |
|---|---:|---:|---:|
| Empty file | 0 | 17 | 17 |
| `a` | 1 | 18 | 18 |
| `a` repeated 1000 times | 1000 | 144 | 511 |
| Every byte value 0..255 once | 256 | 273 | 273 |
| `abracadabra` | 11 | 27 | 28 |
| `the cat ` repeated 500 times | 4000 | 1275 | 403 |
| `x` repeated 600 times + space | 601 | 96 | 368 |

- Files with zero redundancy or overhead larger than any savings (`empty`, `a`, `0..255`, and `abracadabra` in `--words` mode) cleanly trigger stored mode (`mode 0`), capping file growth at the 17-byte header.
- Highly repetitive word text (`the cat ` repeated 500 times) drops from `4,000` bytes to `1,275` bytes in byte mode (`31.88%`) and `403` bytes in word mode (`exactly 10.075%, displayed as 10.07% by the CLI on this build due to binary floating-point rounding`).
