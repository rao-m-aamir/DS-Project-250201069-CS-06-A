#include "AVLTreeStore.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

static SalesRecord makeRecord(long long id, double profit, const std::string& item = "Snacks") {
    SalesRecord r;
    r.orderId = id;
    r.region = "Asia";
    r.itemType = item;
    r.salesChannel = "Online";
    r.unitsSold = 10;
    r.unitPrice = 20.0;
    r.totalRevenue = 200.0;
    r.totalProfit = profit;
    return r;
}

static std::vector<long long> sortedIds(const std::vector<SalesRecord>& recs) {
    std::vector<long long> ids;
    for (size_t i = 0; i < recs.size(); ++i) {
        ids.push_back(recs[i].orderId);
    }
    // Simple selection sort (no extra library needed).
    for (size_t i = 0; i < ids.size(); ++i) {
        size_t minIdx = i;
        for (size_t j = i + 1; j < ids.size(); ++j) {
            if (ids[j] < ids[minIdx]) {
                minIdx = j;
            }
        }
        long long temp = ids[i];
        ids[i] = ids[minIdx];
        ids[minIdx] = temp;
    }
    return ids;
}

static void testStoreBasicOperations(IDataStore& store) {
    // Empty store checks.
    assert(store.size() == 0);
    assert(store.findByOrderId(1) == nullptr);
    assert(store.updateProfit(1, 50.0) == false);
    assert(store.removeByOrderId(1) == false);
    assert(store.findByProfitRange(0.0, 100.0).empty());

    // Insert records including duplicate profits.
    store.insert(makeRecord(101, 500.0));
    store.insert(makeRecord(102, 100.0));
    store.insert(makeRecord(103, 500.0)); // Duplicate profit!
    store.insert(makeRecord(104, 500.0)); // Duplicate profit!
    store.insert(makeRecord(105, 900.0));
    store.insert(makeRecord(106, 250.0));
    assert(store.size() == 6);

    // Exact ID lookups (hits & miss).
    const SalesRecord* found = store.findByOrderId(103);
    assert(found != nullptr && found->totalProfit == 500.0);
    assert(store.findByOrderId(999) == nullptr);

    // Profit-range query must capture ALL duplicates at exact boundary.
    auto rangeExact = store.findByProfitRange(500.0, 500.0);
    auto exactIds = sortedIds(rangeExact);
    assert((exactIds == std::vector<long long>{101, 103, 104}));

    auto rangeMid = store.findByProfitRange(150.0, 600.0);
    auto midIds = sortedIds(rangeMid);
    assert((midIds == std::vector<long long>{101, 103, 104, 106}));

    // Update profit (changes AVL key position!).
    assert(store.updateProfit(102, 750.0) == true);
    assert(store.updateProfit(999, 750.0) == false);
    assert(store.findByOrderId(102)->totalProfit == 750.0);
    assert(sortedIds(store.findByProfitRange(700.0, 1000.0)) ==
           (std::vector<long long>{102, 105}));

    // Delete & verify.
    assert(store.removeByOrderId(103) == true);
    assert(store.removeByOrderId(103) == false);
    assert(store.size() == 5);
    assert(store.findByOrderId(103) == nullptr);
    assert(sortedIds(store.findByProfitRange(500.0, 500.0)) ==
           (std::vector<long long>{101, 104}));

    // Re-insert deleted ID.
    store.insert(makeRecord(103, 550.0));
    assert(store.size() == 6);
    assert(store.findByOrderId(103)->totalProfit == 550.0);
    assert(store.getMemoryBytes() > 0);
}

static void testCrossStoreAgreementOnSampleCsv() {
    std::vector<SalesRecord> records;
    size_t loaded = CSVLoader::loadToVector("data_scripts/sample_100_rows.csv", records);
    assert(loaded == 100);

    DynamicArrayStore arr;
    AVLTreeStore avl;
    HashTableStore hash;

    for (const auto& rec : records) {
        arr.insert(rec);
        avl.insert(rec);
        hash.insert(rec);
    }

    assert(arr.size() == 100 && avl.size() == 100 && hash.size() == 100);

    auto arrRange = sortedIds(arr.findByProfitRange(100000.0, 500000.0));
    auto avlRange = sortedIds(avl.findByProfitRange(100000.0, 500000.0));
    auto hashRange = sortedIds(hash.findByProfitRange(100000.0, 500000.0));
    assert(arrRange == avlRange);
    assert(avlRange == hashRange);

    auto top5 = avl.getTopK(5);
    assert(top5.size() == 5);
    for (size_t i = 1; i < top5.size(); ++i) {
        assert(top5[i - 1].totalProfit >= top5[i].totalProfit);
    }

    // Stress tombstones and rehashing in HashTableStore.
    for (size_t i = 0; i < 60; ++i) {
        assert(hash.removeByOrderId(records[i].orderId) == true);
        hash.insert(records[i]);
    }
    assert(hash.size() == 100);
    for (const auto& rec : records) {
        assert(hash.findByOrderId(rec.orderId) != nullptr);
    }
}

static void testAvlBalanceAndHashRehash() {
    AVLTreeStore avl;
    HashTableStore hash(16);

    // Strictly ascending profits trigger repeated RR/RL rotations in AVL.
    for (long long i = 1; i <= 500; ++i) {
        SalesRecord r = makeRecord(1000 + i, static_cast<double>(i * 10));
        avl.insert(r);
        hash.insert(r);
    }

    assert(avl.size() == 500);
    assert(avl.getTreeHeight() <= 13); // Theoretical AVL max height for 500 nodes is ~12.
    assert(hash.size() == 500);
    assert(hash.getCapacity() > 500);
    assert(hash.getLoadFactor() <= 0.70);
}

int main() {
    DynamicArrayStore arr;
    AVLTreeStore avl;
    HashTableStore hash;

    testStoreBasicOperations(arr);
    testStoreBasicOperations(avl);
    testStoreBasicOperations(hash);
    testCrossStoreAgreementOnSampleCsv();
    testAvlBalanceAndHashRehash();

    std::cout << "ALL TESTS PASSED!" << std::endl;
    return 0;
}
