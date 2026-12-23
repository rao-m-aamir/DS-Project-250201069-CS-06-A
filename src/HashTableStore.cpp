#include "HashTableStore.h"

HashTableStore::HashTableStore() {
    capacity = 32;
    size = 0;
    tombstones = 0;
    table = new HashSlot[capacity];
}

HashTableStore::~HashTableStore() {
    delete[] table;
}

// Turns an orderId into a slot number between 0 and capacity - 1.
int HashTableStore::hashFunction(long long orderId) {
    if (orderId < 0) {
        orderId = -orderId;
    }
    return (int)(orderId % capacity);
}

// Returns the slot number holding orderId, or -1 if it is not in the table.
int HashTableStore::findIndex(long long orderId) {
    int index = hashFunction(orderId);

    // Keep walking forward until an EMPTY slot. DELETED slots are skipped, because
    // the record we want may have been placed after them.
    // The table is never more than 70% full, so an EMPTY slot always exists.
    while (table[index].state != EMPTY) {
        if (table[index].state == OCCUPIED && table[index].data.orderId == orderId) {
            return index;
        }
        index = (index + 1) % capacity;
    }
    return -1;
}

// Builds a new table with newCapacity slots and puts every record back in.
// DELETED slots are not copied, so this also cleans out the tombstones.
void HashTableStore::rehash(int newCapacity) {
    HashSlot* oldTable = table;
    int oldCapacity = capacity;

    table = new HashSlot[newCapacity];
    capacity = newCapacity;
    tombstones = 0;

    for (int i = 0; i < oldCapacity; i++) {
        if (oldTable[i].state == OCCUPIED) {
            int index = hashFunction(oldTable[i].data.orderId);
            while (table[index].state == OCCUPIED) {
                index = (index + 1) % capacity;
            }
            table[index].data = oldTable[i].data;
            table[index].state = OCCUPIED;
        }
    }

    delete[] oldTable;
}

void HashTableStore::insert(const SalesRecord& rec) {
    // Rehash if the table would be more than 70% full (counting tombstones).
    if (size + tombstones + 1 > capacity * 0.70) {
        if (size + 1 > capacity * 0.55) {
            rehash(capacity * 2);   // Many real records: make the table bigger.
        } else {
            rehash(capacity);       // Mostly tombstones: same size, just clean up.
        }
    }

    // If the orderId is already in the table, replace that record.
    int index = findIndex(rec.orderId);
    if (index != -1) {
        table[index].data = rec;
        return;
    }

    // Otherwise use the first slot that is EMPTY or DELETED.
    index = hashFunction(rec.orderId);
    while (table[index].state == OCCUPIED) {
        index = (index + 1) % capacity;
    }
    if (table[index].state == DELETED) {
        tombstones--;
    }
    table[index].data = rec;
    table[index].state = OCCUPIED;
    size++;
}

SalesRecord* HashTableStore::findByOrderId(long long orderId) {
    int index = findIndex(orderId);
    if (index == -1) {
        return NULL;
    }
    return &table[index].data;
}

// A hash table is not sorted by profit, so every slot must be checked.
int HashTableStore::findByProfitRange(double minProfit, double maxProfit, SalesRecord* results) {
    int count = 0;
    for (int i = 0; i < capacity; i++) {
        if (table[i].state == OCCUPIED &&
            table[i].data.totalProfit >= minProfit &&
            table[i].data.totalProfit <= maxProfit) {
            results[count] = table[i].data;
            count++;
        }
    }
    return count;
}

bool HashTableStore::updateProfit(long long orderId, double newProfit) {
    int index = findIndex(orderId);
    if (index == -1) {
        return false;
    }
    table[index].data.totalProfit = newProfit;
    return true;
}

// The slot is marked DELETED instead of EMPTY, so searches for other
// records keep walking past it.
bool HashTableStore::removeByOrderId(long long orderId) {
    int index = findIndex(orderId);
    if (index == -1) {
        return false;
    }
    table[index].state = DELETED;
    size--;
    tombstones++;
    return true;
}

int HashTableStore::getSlotState(int index) {
    return table[index].state;
}

int HashTableStore::getCapacity() {
    return capacity;
}

int HashTableStore::getTombstones() {
    return tombstones;
}

double HashTableStore::getLoadFactor() {
    return (double)size / capacity;
}

int HashTableStore::getSize() {
    return size;
}

int HashTableStore::getMemoryBytes() {
    int bytes = capacity * (int)sizeof(HashSlot);
    for (int i = 0; i < capacity; i++) {
        if (table[i].state == OCCUPIED) {
            bytes += table[i].data.extraBytes();
        }
    }
    return bytes;
}

string HashTableStore::getName() {
    return "HashTable";
}
