#include "DynamicArrayStore.h"

DynamicArrayStore::DynamicArrayStore(size_t initialCapacity)
    : data_(nullptr), count_(0), capacity_(0) {
    if (initialCapacity > 0) {
        data_ = new SalesRecord[initialCapacity];
        capacity_ = initialCapacity;
    }
}

DynamicArrayStore::~DynamicArrayStore() {
    delete[] data_;
}

void DynamicArrayStore::grow() {
    size_t newCapacity = (capacity_ == 0) ? 16 : capacity_ * 2;
    SalesRecord* newData = new SalesRecord[newCapacity];

    for (size_t i = 0; i < count_; ++i) {
        newData[i] = data_[i];
    }

    delete[] data_;
    data_ = newData;
    capacity_ = newCapacity;
}

void DynamicArrayStore::insert(const SalesRecord& rec) {
    if (count_ == capacity_) {
        grow();
    }
    data_[count_] = rec;
    ++count_;
}

const SalesRecord* DynamicArrayStore::findByOrderId(long long orderId) const {
    for (size_t i = 0; i < count_; ++i) {
        if (data_[i].orderId == orderId) {
            return &data_[i];
        }
    }
    return nullptr;
}

std::vector<SalesRecord> DynamicArrayStore::findByProfitRange(double minProfit, double maxProfit) const {
    std::vector<SalesRecord> results;
    for (size_t i = 0; i < count_; ++i) {
        if (data_[i].totalProfit >= minProfit && data_[i].totalProfit <= maxProfit) {
            results.push_back(data_[i]);
        }
    }
    return results;
}

bool DynamicArrayStore::updateProfit(long long orderId, double newProfit) {
    for (size_t i = 0; i < count_; ++i) {
        if (data_[i].orderId == orderId) {
            data_[i].totalProfit = newProfit;
            return true;
        }
    }
    return false;
}

bool DynamicArrayStore::removeByOrderId(long long orderId) {
    for (size_t i = 0; i < count_; ++i) {
        if (data_[i].orderId == orderId) {
            // Unsorted array: swap with the last element to delete in O(1) after finding it.
            data_[i] = data_[count_ - 1];
            --count_;
            return true;
        }
    }
    return false;
}

size_t DynamicArrayStore::size() const {
    return count_;
}

size_t DynamicArrayStore::getMemoryBytes() const {
    size_t bytes = capacity_ * sizeof(SalesRecord);
    for (size_t i = 0; i < count_; ++i) {
        bytes += recordHeapBytes(data_[i]);
    }
    return bytes;
}

std::string DynamicArrayStore::getName() const {
    return "DynamicArray";
}
