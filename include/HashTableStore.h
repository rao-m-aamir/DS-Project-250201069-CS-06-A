#pragma once

#include "SalesRecord.h"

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
class HashTableStore {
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

    // A store must not be copied: both copies would point to the same memory
    // and both destructors would delete it. These lines make copying a compile error.
    HashTableStore(const HashTableStore&) = delete;
    HashTableStore& operator=(const HashTableStore&) = delete;

    void insert(const SalesRecord& rec);
    SalesRecord* findByOrderId(long long orderId);
    bool updateProfit(long long orderId, double newProfit);
    bool removeByOrderId(long long orderId);

    // Copies every record with minProfit <= profit <= maxProfit into results.
    // results must have room for getSize() records. Returns how many were copied.
    int findByProfitRange(double minProfit, double maxProfit, SalesRecord* results);

    // EMPTY, OCCUPIED or DELETED (used by the dashboard to draw the table).
    int getSlotState(int index);
    int getCapacity();
    int getTombstones();
    double getLoadFactor();

    int getSize();
    int getMemoryBytes();
    string getName();
};
