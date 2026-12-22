#ifndef HASH_TABLE_STORE_H
#define HASH_TABLE_STORE_H

#include "DataStore.h"

// The 3 states a slot in the table can be in.
const int EMPTY = 0;     // Never used.
const int OCCUPIED = 1;  // Holds a record.
const int DELETED = 2;   // Held a record that was removed (a "tombstone").

struct HashSlot {
    SalesRecord data;
    int state = EMPTY;
};

// Hash table keyed by orderId. Collisions are solved with linear probing
// (if a slot is taken, try the next one).
class HashTableStore : public DataStore {
    HashSlot* table;
    int capacity;     // Number of slots.
    int size;         // Number of OCCUPIED slots.
    int tombstones;   // Number of DELETED slots.

    int hashFunction(long long orderId);
    int findIndex(long long orderId);
    void rehash(int newCapacity);

public:
    HashTableStore();
    ~HashTableStore();

    void insert(const SalesRecord& rec);
    SalesRecord* findByOrderId(long long orderId);
    vector<SalesRecord> findByProfitRange(double minProfit, double maxProfit);
    bool updateProfit(long long orderId, double newProfit);
    bool removeByOrderId(long long orderId);

    int getCapacity();
    int getTombstones();
    double getLoadFactor();

    int getSize();
    int getMemoryBytes();
    string getName();
};

#endif
