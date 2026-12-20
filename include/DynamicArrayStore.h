#ifndef DYNAMIC_ARRAY_STORE_H
#define DYNAMIC_ARRAY_STORE_H

#include "IDataStore.h"

class DynamicArrayStore : public IDataStore {
private:
    SalesRecord* data_;
    size_t count_;
    size_t capacity_;

    void grow();

public:
    explicit DynamicArrayStore(size_t initialCapacity = 16);
    ~DynamicArrayStore() override;

    // Disable copying to prevent double-free of raw heap buffer.
    DynamicArrayStore(const DynamicArrayStore&) = delete;
    DynamicArrayStore& operator=(const DynamicArrayStore&) = delete;

    void insert(const SalesRecord& rec) override;
    const SalesRecord* findByOrderId(long long orderId) const override;
    std::vector<SalesRecord> findByProfitRange(double minProfit, double maxProfit) const override;
    bool updateProfit(long long orderId, double newProfit) override;
    bool removeByOrderId(long long orderId) override;

    size_t size() const override;
    size_t getMemoryBytes() const override;
    std::string getName() const override;
};

#endif // DYNAMIC_ARRAY_STORE_H
