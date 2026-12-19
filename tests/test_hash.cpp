#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "HashTable.h"

using namespace std;

void testResizeAndCounts() {
    cout << "=== HashTable Resizes and Appearance Order ===\n";
    HashTable table(16);
    assert(table.getBucketCount() == 16);
    assert(table.size() == 0);

    // Inserting 12 distinct keys reaches load factor 12 / 16 = 0.75 without resizing.
    for (int i = 0; i < 12; i++) {
        table.increment("init_" + to_string(i));
    }
    assert(table.size() == 12);
    assert(table.getBucketCount() == 16);
    assert(table.loadFactor() == 0.75);

    // Adding the 13th distinct key exceeds 0.75 and must double the bucket count to 32.
    table.increment("init_12");
    assert(table.size() == 13);
    assert(table.getBucketCount() == 32);

    // Now insert 2500 more distinct keys with repeated counts across multiple resizes.
    const int EXTRA_KEYS = 2500;
    for (int i = 0; i < EXTRA_KEYS; i++) {
        string key = "word_" + to_string(i);
        int repeats = (i % 5) + 1;
        for (int r = 0; r < repeats; r++) {
            table.increment(key);
        }
    }

    assert(table.size() == 13 + EXTRA_KEYS);
    assert(table.getBucketCount() == 4096);
    assert(table.loadFactor() <= 0.75);

    for (int i = 0; i < 13; i++) {
        assert(table.getKeyAt(i) == "init_" + to_string(i));
        assert(table.getCountAt(i) == 1);
        assert(table.getOrder("init_" + to_string(i)) == i);
    }

    for (int i = 0; i < EXTRA_KEYS; i++) {
        int pos = 13 + i;
        string expectedKey = "word_" + to_string(i);
        uint64_t expectedCount = static_cast<uint64_t>((i % 5) + 1);
        assert(table.getKeyAt(pos) == expectedKey);
        assert(table.getCountAt(pos) == expectedCount);
        assert(table.getCount(expectedKey) == expectedCount);
        assert(table.getOrder(expectedKey) == pos);
    }

    assert(!table.contains("missing_key"));
    assert(table.getCount("missing_key") == 0);

    cout << "Distinct keys   : " << table.size() << '\n';
    cout << "Final buckets   : " << table.getBucketCount() << '\n';
    cout << "Status          : passed\n\n";
}

void testForcedSingleBucketCollisions() {
    cout << "=== HashTable Forced Single-Bucket Collisions ===\n";
    HashTable table(256);

    // We collect 40 distinct keys that all map to bucket 0 in the 256-bucket table,
    // forcing them into one separate-chaining linked list.
    vector<string> collidingKeys;
    for (int candidate = 0; collidingKeys.size() < 40; candidate++) {
        string key = "c_" + to_string(candidate);
        if (table.getBucketIndex(key) == 0) {
            collidingKeys.push_back(key);
        }
    }

    for (size_t i = 0; i < collidingKeys.size(); i++) {
        int repeats = static_cast<int>(i % 4) + 1;
        for (int r = 0; r < repeats; r++) {
            table.increment(collidingKeys[i]);
        }
    }
    assert(table.getBucketCount() == 256);
    assert(table.getBucketsInUse() == 1);
    assert(table.getLongestChain() == 40);

    // Verify counts while all 40 keys share bucket 0, then trigger a rehash to 512
    // and verify every colliding key survives intact.
    for (size_t i = 0; i < collidingKeys.size(); i++) {
        uint64_t expected = static_cast<uint64_t>(i % 4) + 1;
        assert(table.getCount(collidingKeys[i]) == expected);
        assert(table.getKeyAt(static_cast<int>(i)) == collidingKeys[i]);
    }

    for (int extra = 0; extra < 160; extra++) {
        table.increment("filler_" + to_string(extra));
    }
    assert(table.getBucketCount() == 512);

    for (size_t i = 0; i < collidingKeys.size(); i++) {
        uint64_t expected = static_cast<uint64_t>(i % 4) + 1;
        assert(table.getCount(collidingKeys[i]) == expected);
        assert(table.getOrder(collidingKeys[i]) == static_cast<int>(i));
    }

    cout << "Colliding keys  : " << collidingKeys.size() << '\n';
    cout << "Buckets after   : " << table.getBucketCount() << '\n';
    cout << "Status          : passed\n\n";
}

void testInvalidInputsAndBounds() {
    cout << "=== HashTable Error and Binary Key Checks ===\n";
    bool threwBadBuckets = false;
    try {
        HashTable bad(0);
    } catch (const exception& e) {
        threwBadBuckets = true;
        cout << "Bad bucket err  : " << e.what() << '\n';
    }
    assert(threwBadBuckets);

    HashTable table;
    string zeroOne(1, '\0');
    string zeroTwo(2, '\0');
    table.increment(zeroOne);
    table.increment(zeroTwo);
    table.increment(zeroOne);
    assert(table.size() == 2);
    assert(table.getCount(zeroOne) == 2);
    assert(table.getCount(zeroTwo) == 1);

    bool threwBadOrder = false;
    try {
        table.getOrder("absent");
    } catch (const exception& e) {
        threwBadOrder = true;
        cout << "Missing key err : " << e.what() << '\n';
    }
    assert(threwBadOrder);

    bool threwBadIndex = false;
    try {
        table.getKeyAt(99);
    } catch (const exception& e) {
        threwBadIndex = true;
        cout << "Bad index err   : " << e.what() << '\n';
    }
    assert(threwBadIndex);

    cout << "Status          : passed\n\n";
}

int main() {
    testResizeAndCounts();
    testForcedSingleBucketCollisions();
    testInvalidInputsAndBounds();
    return 0;
}
