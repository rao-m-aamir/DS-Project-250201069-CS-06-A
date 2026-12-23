#pragma once

#include <string>
using namespace std;

// The full dataset has 100,000 rows. Arrays that hold loaded rows use this size.
const int MAX_RECORDS = 100000;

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
