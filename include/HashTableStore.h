#ifndef HASH_TABLE_STORE_H
#define HASH_TABLE_STORE_H

#include "IDataStore.h"

enum class SlotState {
    EMPTY,
    OCCUPIED,
    DELETED
};

struct HashSlot {
    SalesRecord data;
    SlotState state;

    HashSlot() : state(SlotState::EMPTY) {}
};

// Open-addressed hash table keyed by orderId using linear probing and tombstones.
class HashTableStore : public IDataStore {
private:
    HashSlot* table_;
    size_t capacity_;
    size_t count_;       // Number of OCCUPIED slots.
    size_t tombstones_;  // Number of DELETED slots.

    static constexpr double MAX_LOAD_FACTOR = 0.70;

    size_t hashKey(long long orderId) const;
    void rehash(size_t newCapacity);
    void ensureCapacity();

public:
    explicit HashTableStore(size_t initialCapacity = 32);
    ~HashTableStore() override;

    // Disable copying to prevent double-free of raw slot table.
    HashTableStore(const HashTableStore&) = delete;
    HashTableStore& operator=(const HashTableStore&) = delete;

    void insert(const SalesRecord& rec) override;
    const SalesRecord* findByOrderId(long long orderId) const override;
    std::vector<SalesRecord> findByProfitRange(double minProfit, double maxProfit) const override;
    bool updateProfit(long long orderId, double newProfit) override;
    bool removeByOrderId(long long orderId) override;

    size_t getCapacity() const;
    size_t getTombstoneCount() const;
    double getLoadFactor() const;

    size_t size() const override;
    size_t getMemoryBytes() const override;
    std::string getName() const override;
};

#endif // HASH_TABLE_STORE_H
