#ifndef DYNAMIC_ARRAY_STORE_H
#define DYNAMIC_ARRAY_STORE_H

#include "DataStore.h"

// Unsorted array on the heap. When it is full, it doubles in size.
class DynamicArrayStore : public DataStore {
    SalesRecord* records;
    int size;       // How many records are stored.
    int capacity;   // How many records fit before the array must grow.

    void grow();

public:
    DynamicArrayStore();
    ~DynamicArrayStore();

    void insert(const SalesRecord& rec);
    SalesRecord* findByOrderId(long long orderId);
    vector<SalesRecord> findByProfitRange(double minProfit, double maxProfit);
    bool updateProfit(long long orderId, double newProfit);
    bool removeByOrderId(long long orderId);

    int getSize();
    int getMemoryBytes();
    string getName();
};

#endif
