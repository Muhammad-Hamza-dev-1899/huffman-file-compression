#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <cstdint>
#include <string>
#include <vector>

class HashTable {
private:
    struct HashEntry {
        std::string key;
        uint64_t count;
        int appearanceOrder;
        HashEntry* next;
    };

    std::vector<HashEntry*> buckets;
    std::vector<HashEntry*> orderedEntries;

    uint64_t computeHash(const std::string& key) const;
    HashEntry* findEntry(const std::string& key, int bucketIndex) const;
    void rehash();

public:
    explicit HashTable(int initialBucketCount = 16);
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void increment(const std::string& key);
    bool contains(const std::string& key) const;
    uint64_t getCount(const std::string& key) const;
    int getOrder(const std::string& key) const;

    int size() const;
    int getBucketCount() const;
    double loadFactor() const;
    int getBucketIndex(const std::string& key) const;
    int getBucketsInUse() const;
    int getLongestChain() const;

    const std::string& getKeyAt(int appearanceIndex) const;
    uint64_t getCountAt(int appearanceIndex) const;
};

#endif
