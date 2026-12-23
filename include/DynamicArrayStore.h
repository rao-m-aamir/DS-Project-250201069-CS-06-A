#pragma once

#include "SalesRecord.h"

// Unsorted array on the heap. When it is full, it doubles in size.
class DynamicArrayStore {
    SalesRecord* records;
    int size;       // How many records are stored.
    int capacity;   // How many records fit before the array must grow.

    void grow();

public:
    DynamicArrayStore();
    ~DynamicArrayStore();

    // A store must not be copied: both copies would point to the same memory
    // and both destructors would delete it. These lines make copying a compile error.
    DynamicArrayStore(const DynamicArrayStore&) = delete;
    DynamicArrayStore& operator=(const DynamicArrayStore&) = delete;

    void insert(const SalesRecord& rec);
    SalesRecord* findByOrderId(long long orderId);
    bool updateProfit(long long orderId, double newProfit);
    bool removeByOrderId(long long orderId);

    // Copies every record with minProfit <= profit <= maxProfit into results.
    // results must have room for getSize() records. Returns how many were copied.
    int findByProfitRange(double minProfit, double maxProfit, SalesRecord* results);

    int getCapacity();
    int getSize();
    int getMemoryBytes();
    string getName();
};
