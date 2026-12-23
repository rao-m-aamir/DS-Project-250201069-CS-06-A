#include "DynamicArrayStore.h"

DynamicArrayStore::DynamicArrayStore() {
    capacity = 16;
    size = 0;
    records = new SalesRecord[capacity];
}

DynamicArrayStore::~DynamicArrayStore() {
    delete[] records;
}

// Make a new array twice as big, copy everything over, delete the old one.
void DynamicArrayStore::grow() {
    int newCapacity = capacity * 2;
    SalesRecord* newRecords = new SalesRecord[newCapacity];

    for (int i = 0; i < size; i++) {
        newRecords[i] = records[i];
    }

    delete[] records;
    records = newRecords;
    capacity = newCapacity;
}

void DynamicArrayStore::insert(const SalesRecord& rec) {
    if (size == capacity) {
        grow();
    }
    records[size] = rec;
    size++;
}

// Check every record one by one: O(N).
SalesRecord* DynamicArrayStore::findByOrderId(long long orderId) {
    for (int i = 0; i < size; i++) {
        if (records[i].orderId == orderId) {
            return &records[i];
        }
    }
    return NULL;
}

int DynamicArrayStore::findByProfitRange(double minProfit, double maxProfit, SalesRecord* results) {
    int count = 0;
    for (int i = 0; i < size; i++) {
        if (records[i].totalProfit >= minProfit && records[i].totalProfit <= maxProfit) {
            results[count] = records[i];
            count++;
        }
    }
    return count;
}

bool DynamicArrayStore::updateProfit(long long orderId, double newProfit) {
    SalesRecord* rec = findByOrderId(orderId);
    if (rec == NULL) {
        return false;
    }
    rec->totalProfit = newProfit;
    return true;
}

bool DynamicArrayStore::removeByOrderId(long long orderId) {
    for (int i = 0; i < size; i++) {
        if (records[i].orderId == orderId) {
            // The array is not sorted, so move the last record into the empty spot.
            // This is faster than shifting every record after i one step left.
            records[i] = records[size - 1];
            size--;
            return true;
        }
    }
    return false;
}

int DynamicArrayStore::getCapacity() {
    return capacity;
}

int DynamicArrayStore::getSize() {
    return size;
}

int DynamicArrayStore::getMemoryBytes() {
    int bytes = capacity * (int)sizeof(SalesRecord);
    for (int i = 0; i < size; i++) {
        bytes += records[i].extraBytes();
    }
    return bytes;
}

string DynamicArrayStore::getName() {
    return "DynamicArray";
}
