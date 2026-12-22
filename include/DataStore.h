#ifndef DATA_STORE_H
#define DATA_STORE_H

#include <cstddef> // for NULL
#include <string>
#include <vector>
using namespace std;

// One row of the sales CSV file.
struct SalesRecord {
    long long orderId;
    string region;
    string itemType;
    string salesChannel;
    int unitsSold;
    double unitPrice;
    double totalRevenue;
    double totalProfit;

    // Bytes a string uses on the heap.
    // Strings of 15 characters or less are stored inside the string itself, so they use 0 extra bytes.
    int stringBytes(string& s) {
        if (s.capacity() > 15) {
            return (int)s.capacity() + 1;
        }
        return 0;
    }

    // Extra heap bytes used by the 3 strings of this record.
    int extraBytes() {
        return stringBytes(region) + stringBytes(itemType) + stringBytes(salesChannel);
    }
};

// Base class for the 3 data structures.
// Every store must have these functions, so main, the tests and the benchmark
// can use any of them in the same way.
class DataStore {
public:
    virtual void insert(const SalesRecord& rec) = 0;
    virtual SalesRecord* findByOrderId(long long orderId) = 0;
    virtual vector<SalesRecord> findByProfitRange(double minProfit, double maxProfit) = 0;
    virtual bool updateProfit(long long orderId, double newProfit) = 0;
    virtual bool removeByOrderId(long long orderId) = 0;

    virtual int getSize() = 0;
    virtual int getMemoryBytes() = 0;
    virtual string getName() = 0;

    virtual ~DataStore() {}
};

#endif
