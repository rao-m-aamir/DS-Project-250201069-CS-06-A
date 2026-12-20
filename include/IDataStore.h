#ifndef IDATA_STORE_H
#define IDATA_STORE_H

#include <cstddef>
#include <string>
#include <vector>

struct SalesRecord {
    long long orderId;
    std::string region;
    std::string itemType;
    std::string salesChannel;
    int unitsSold;
    double unitPrice;
    double totalRevenue;
    double totalProfit;
};

// Estimates extra heap bytes allocated by a std::string beyond SSO (~15 bytes).
inline size_t stringHeapBytes(const std::string& s) {
    return (s.capacity() > 15) ? (s.capacity() + 1) : 0;
}

inline size_t recordHeapBytes(const SalesRecord& r) {
    return stringHeapBytes(r.region) +
           stringHeapBytes(r.itemType) +
           stringHeapBytes(r.salesChannel);
}

class IDataStore {
public:
    virtual ~IDataStore() = default;

    virtual void insert(const SalesRecord& rec) = 0;
    virtual const SalesRecord* findByOrderId(long long orderId) const = 0;
    virtual std::vector<SalesRecord> findByProfitRange(double minProfit, double maxProfit) const = 0;
    virtual bool updateProfit(long long orderId, double newProfit) = 0;
    virtual bool removeByOrderId(long long orderId) = 0;

    virtual size_t size() const = 0;
    virtual size_t getMemoryBytes() const = 0;
    virtual std::string getName() const = 0;
};

#endif // IDATA_STORE_H
