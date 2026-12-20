#include "HashTableStore.h"

HashTableStore::HashTableStore(size_t initialCapacity)
    : table_(nullptr), capacity_(initialCapacity < 8 ? 8 : initialCapacity),
      count_(0), tombstones_(0) {
    table_ = new HashSlot[capacity_];
}

HashTableStore::~HashTableStore() {
    delete[] table_;
}

size_t HashTableStore::hashKey(long long orderId) const {
    // Simple multiplicative hash to spread sequential or clustered IDs evenly.
    unsigned long long x = static_cast<unsigned long long>(orderId);
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    x = x ^ (x >> 31);
    return static_cast<size_t>(x % capacity_);
}

void HashTableStore::rehash(size_t newCapacity) {
    HashSlot* oldTable = table_;
    size_t oldCapacity = capacity_;

    table_ = new HashSlot[newCapacity];
    capacity_ = newCapacity;
    count_ = 0;
    tombstones_ = 0;

    for (size_t i = 0; i < oldCapacity; ++i) {
        if (oldTable[i].state == SlotState::OCCUPIED) {
            size_t idx = hashKey(oldTable[i].data.orderId);
            while (table_[idx].state == SlotState::OCCUPIED) {
                idx = (idx + 1) % capacity_;
            }
            table_[idx].data = oldTable[i].data;
            table_[idx].state = SlotState::OCCUPIED;
            ++count_;
        }
    }

    delete[] oldTable;
}

void HashTableStore::ensureCapacity() {
    double effectiveLoad = static_cast<double>(count_ + tombstones_ + 1) / static_cast<double>(capacity_);
    if (effectiveLoad <= MAX_LOAD_FACTOR) {
        return;
    }

    // If actual occupied count is high, double table size; otherwise purge tombstones in place.
    double occupiedLoad = static_cast<double>(count_ + 1) / static_cast<double>(capacity_);
    if (occupiedLoad > 0.55) {
        rehash(capacity_ * 2);
    } else {
        rehash(capacity_);
    }
}

void HashTableStore::insert(const SalesRecord& rec) {
    ensureCapacity();

    size_t start = hashKey(rec.orderId);
    size_t firstDeleted = capacity_; // Sentinel meaning "no tombstone seen yet".

    for (size_t step = 0; step < capacity_; ++step) {
        size_t idx = (start + step) % capacity_;

        if (table_[idx].state == SlotState::OCCUPIED) {
            if (table_[idx].data.orderId == rec.orderId) {
                // Key already exists: overwrite record in place.
                table_[idx].data = rec;
                return;
            }
        } else if (table_[idx].state == SlotState::DELETED) {
            if (firstDeleted == capacity_) {
                firstDeleted = idx;
            }
        } else {
            // EMPTY slot ends the probe chain.
            size_t target = (firstDeleted != capacity_) ? firstDeleted : idx;
            if (table_[target].state == SlotState::DELETED) {
                --tombstones_;
            }
            table_[target].data = rec;
            table_[target].state = SlotState::OCCUPIED;
            ++count_;
            return;
        }
    }

    // Fallback (should not happen because ensureCapacity keeps load <= 0.70).
    if (firstDeleted != capacity_) {
        table_[firstDeleted].data = rec;
        table_[firstDeleted].state = SlotState::OCCUPIED;
        --tombstones_;
        ++count_;
    }
}

const SalesRecord* HashTableStore::findByOrderId(long long orderId) const {
    size_t start = hashKey(orderId);

    for (size_t step = 0; step < capacity_; ++step) {
        size_t idx = (start + step) % capacity_;

        if (table_[idx].state == SlotState::EMPTY) {
            return nullptr;
        }
        if (table_[idx].state == SlotState::OCCUPIED &&
            table_[idx].data.orderId == orderId) {
            return &table_[idx].data;
        }
    }

    return nullptr;
}

std::vector<SalesRecord> HashTableStore::findByProfitRange(double minProfit, double maxProfit) const {
    std::vector<SalesRecord> results;
    for (size_t i = 0; i < capacity_; ++i) {
        if (table_[i].state == SlotState::OCCUPIED &&
            table_[i].data.totalProfit >= minProfit &&
            table_[i].data.totalProfit <= maxProfit) {
            results.push_back(table_[i].data);
        }
    }
    return results;
}

bool HashTableStore::updateProfit(long long orderId, double newProfit) {
    size_t start = hashKey(orderId);

    for (size_t step = 0; step < capacity_; ++step) {
        size_t idx = (start + step) % capacity_;

        if (table_[idx].state == SlotState::EMPTY) {
            return false;
        }
        if (table_[idx].state == SlotState::OCCUPIED &&
            table_[idx].data.orderId == orderId) {
            table_[idx].data.totalProfit = newProfit;
            return true;
        }
    }

    return false;
}

bool HashTableStore::removeByOrderId(long long orderId) {
    size_t start = hashKey(orderId);

    for (size_t step = 0; step < capacity_; ++step) {
        size_t idx = (start + step) % capacity_;

        if (table_[idx].state == SlotState::EMPTY) {
            return false;
        }
        if (table_[idx].state == SlotState::OCCUPIED &&
            table_[idx].data.orderId == orderId) {
            table_[idx].state = SlotState::DELETED;
            --count_;
            ++tombstones_;
            return true;
        }
    }

    return false;
}

size_t HashTableStore::getCapacity() const {
    return capacity_;
}

size_t HashTableStore::getTombstoneCount() const {
    return tombstones_;
}

double HashTableStore::getLoadFactor() const {
    return static_cast<double>(count_) / static_cast<double>(capacity_);
}

size_t HashTableStore::size() const {
    return count_;
}

size_t HashTableStore::getMemoryBytes() const {
    size_t bytes = capacity_ * sizeof(HashSlot);
    for (size_t i = 0; i < capacity_; ++i) {
        if (table_[i].state == SlotState::OCCUPIED) {
            bytes += recordHeapBytes(table_[i].data);
        }
    }
    return bytes;
}

std::string HashTableStore::getName() const {
    return "HashTable";
}
