#include "HashTable.h"
#include <stdexcept>
#include <memory>

using namespace std;

HashTable::HashTable(int initialBucketCount) {
    if (initialBucketCount <= 0) {
        throw invalid_argument("Initial bucket count must be positive, got " + to_string(initialBucketCount) + ".");
    }
    buckets.assign(static_cast<size_t>(initialBucketCount), nullptr);
}

HashTable::~HashTable() {
    for (size_t i = 0; i < orderedEntries.size(); i++) {
        delete orderedEntries[i];
    }
    orderedEntries.clear();
    buckets.clear();
}

uint64_t HashTable::computeHash(const string& key) const {
    // We use a polynomial rolling hash with prime base 131 and add 1 to each
    // byte so zero bytes such as "\0" and "\0\0" do not collide trivially.
    const uint64_t PRIME_BASE = 131ULL;
    uint64_t hashValue = 0;
    for (size_t i = 0; i < key.size(); i++) {
        uint64_t byteValue = static_cast<uint64_t>(static_cast<unsigned char>(key[i]));
        hashValue = hashValue * PRIME_BASE + (byteValue + 1ULL);
    }
    return hashValue;
}

HashTable::HashEntry* HashTable::findEntry(const string& key, int bucketIndex) const {
    HashEntry* current = buckets[static_cast<size_t>(bucketIndex)];
    while (current != nullptr) {
        if (current->key == key) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

void HashTable::rehash() {
    size_t newBucketCount = buckets.size() * 2;
    vector<HashEntry*> newBuckets(newBucketCount, nullptr);

    // We relink existing entries in order without reallocating them so pointers
    // in orderedEntries remain valid.
    for (size_t i = 0; i < orderedEntries.size(); i++) {
        HashEntry* entry = orderedEntries[i];
        size_t newIndex = static_cast<size_t>(computeHash(entry->key) % newBucketCount);
        // E.g. 19 % 16 gives us 3, whereas 19 % 32 gives us 19.
        // So we have to calculate the index again for each and every key.
        entry->next = newBuckets[newIndex];
        newBuckets[newIndex] = entry;
    }

    buckets.swap(newBuckets);
}

void HashTable::increment(const string& key) {
    int bucketIndex = getBucketIndex(key);
    HashEntry* existing = findEntry(key, bucketIndex);
    if (existing != nullptr) {
        existing->count++;
        return;
    }

    // We check the load factor and resize before inserting a new key so that
    // bucket chains never exceed 0.75 on average and the new entry lands directly
    // in its doubled bucket without being linked twice.
    if ((orderedEntries.size() + 1) * 4 > buckets.size() * 3) {
        rehash();
        bucketIndex = getBucketIndex(key);
    }

    int order = static_cast<int>(orderedEntries.size());
    // First of all, we have to store the address in orderedEntries since our destructor uses it.
    // If push_back fails, unique_ptr automatically deletes the entry and our chain stays the same.
    HashEntry*& head = buckets[static_cast<size_t>(bucketIndex)];
    unique_ptr<HashEntry> newEntry(new HashEntry{key, 1, order, head});
    orderedEntries.push_back(newEntry.get());
    head = newEntry.release();
}

bool HashTable::contains(const string& key) const {
    int bucketIndex = getBucketIndex(key);
    return findEntry(key, bucketIndex) != nullptr;
}

uint64_t HashTable::getCount(const string& key) const {
    int bucketIndex = getBucketIndex(key);
    HashEntry* entry = findEntry(key, bucketIndex);
    if (entry == nullptr) {
        return 0;
    }
    return entry->count;
}

int HashTable::getOrder(const string& key) const {
    int bucketIndex = getBucketIndex(key);
    HashEntry* entry = findEntry(key, bucketIndex);
    if (entry == nullptr) {
        throw out_of_range("Key not found in HashTable: " + key);
    }
    return entry->appearanceOrder;
}

int HashTable::size() const {
    return static_cast<int>(orderedEntries.size());
}

int HashTable::getBucketCount() const {
    return static_cast<int>(buckets.size());
}

double HashTable::loadFactor() const {
    return static_cast<double>(orderedEntries.size()) / static_cast<double>(buckets.size());
}

int HashTable::getBucketIndex(const string& key) const {
    return static_cast<int>(computeHash(key) % buckets.size());
}

int HashTable::getBucketsInUse() const {
    int inUse = 0;
    for (size_t i = 0; i < buckets.size(); i++) {
        if (buckets[i] != nullptr) {
            inUse++;
        }
    }
    return inUse;
}

int HashTable::getLongestChain() const {
    int longest = 0;
    for (size_t i = 0; i < buckets.size(); i++) {
        int chainLength = 0;
        HashEntry* current = buckets[i];
        while (current != nullptr) {
            chainLength++;
            current = current->next;
        }
        if (chainLength > longest) {
            longest = chainLength;
        }
    }
    return longest;
}

const string& HashTable::getKeyAt(int appearanceIndex) const {
    if (appearanceIndex < 0 || appearanceIndex >= static_cast<int>(orderedEntries.size())) {
        throw out_of_range("HashTable appearance index out of range: " + to_string(appearanceIndex));
    }
    return orderedEntries[static_cast<size_t>(appearanceIndex)]->key;
}

uint64_t HashTable::getCountAt(int appearanceIndex) const {
    if (appearanceIndex < 0 || appearanceIndex >= static_cast<int>(orderedEntries.size())) {
        throw out_of_range("HashTable appearance index out of range: " + to_string(appearanceIndex));
    }
    return orderedEntries[static_cast<size_t>(appearanceIndex)]->count;
}
