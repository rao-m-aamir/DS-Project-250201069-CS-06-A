#include "AVLTreeStore.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include <cassert>
#include <iostream>
using namespace std;

// assert(condition) stops the program with an error message if the condition is false.

SalesRecord makeRecord(long long id, double profit) {
    SalesRecord r;
    r.orderId = id;
    r.region = "Asia";
    r.itemType = "Snacks";
    r.salesChannel = "Online";
    r.unitsSold = 10;
    r.unitPrice = 20.0;
    r.totalRevenue = 200.0;
    r.totalProfit = profit;
    return r;
}

// Returns the order IDs of the records, sorted from smallest to largest (selection sort).
// The stores return records in different orders, so we sort before comparing.
vector<long long> sortedIds(vector<SalesRecord> records) {
    vector<long long> ids;
    for (int i = 0; i < (int)records.size(); i++) {
        ids.push_back(records[i].orderId);
    }
    for (int i = 0; i < (int)ids.size(); i++) {
        int minIndex = i;
        for (int j = i + 1; j < (int)ids.size(); j++) {
            if (ids[j] < ids[minIndex]) {
                minIndex = j;
            }
        }
        long long temp = ids[i];
        ids[i] = ids[minIndex];
        ids[minIndex] = temp;
    }
    return ids;
}

// The same checks run on all 3 stores.
void testBasicOperations(DataStore& store) {
    // Empty store.
    assert(store.getSize() == 0);
    assert(store.findByOrderId(1) == NULL);
    assert(store.updateProfit(1, 50.0) == false);
    assert(store.removeByOrderId(1) == false);
    assert(store.findByProfitRange(0.0, 100.0).empty());

    // Insert records. 101, 103 and 104 have the same profit.
    store.insert(makeRecord(101, 500.0));
    store.insert(makeRecord(102, 100.0));
    store.insert(makeRecord(103, 500.0));
    store.insert(makeRecord(104, 500.0));
    store.insert(makeRecord(105, 900.0));
    store.insert(makeRecord(106, 250.0));
    assert(store.getSize() == 6);

    // Lookup by ID.
    SalesRecord* found = store.findByOrderId(103);
    assert(found != NULL && found->totalProfit == 500.0);
    assert(store.findByOrderId(999) == NULL);

    // A range of exactly 500 to 500 must return all 3 records with profit 500.
    vector<long long> expected = {101, 103, 104};
    assert(sortedIds(store.findByProfitRange(500.0, 500.0)) == expected);

    expected = {101, 103, 104, 106};
    assert(sortedIds(store.findByProfitRange(150.0, 600.0)) == expected);

    // Update profit (in the AVL tree this moves the record to a new place).
    assert(store.updateProfit(102, 750.0) == true);
    assert(store.updateProfit(999, 750.0) == false);
    assert(store.findByOrderId(102)->totalProfit == 750.0);
    expected = {102, 105};
    assert(sortedIds(store.findByProfitRange(700.0, 1000.0)) == expected);

    // Delete.
    assert(store.removeByOrderId(103) == true);
    assert(store.removeByOrderId(103) == false);
    assert(store.getSize() == 5);
    assert(store.findByOrderId(103) == NULL);
    expected = {101, 104};
    assert(sortedIds(store.findByProfitRange(500.0, 500.0)) == expected);

    // Insert the deleted ID again.
    store.insert(makeRecord(103, 550.0));
    assert(store.getSize() == 6);
    assert(store.findByOrderId(103)->totalProfit == 550.0);
    assert(store.getMemoryBytes() > 0);
}

// Load the 100-row sample into all 3 stores and check they give the same answers.
void testSameResultsOnSampleCsv() {
    vector<SalesRecord> records;
    int loaded = loadCSV("data_scripts/sample_100_rows.csv", records, 0);
    assert(loaded == 100);

    DynamicArrayStore arr;
    AVLTreeStore avl;
    HashTableStore hash;
    for (int i = 0; i < loaded; i++) {
        arr.insert(records[i]);
        avl.insert(records[i]);
        hash.insert(records[i]);
    }
    assert(arr.getSize() == 100 && avl.getSize() == 100 && hash.getSize() == 100);

    vector<long long> arrRange = sortedIds(arr.findByProfitRange(100000.0, 500000.0));
    vector<long long> avlRange = sortedIds(avl.findByProfitRange(100000.0, 500000.0));
    vector<long long> hashRange = sortedIds(hash.findByProfitRange(100000.0, 500000.0));
    assert(arrRange == avlRange);
    assert(avlRange == hashRange);

    // Top 5 must come out from highest to lowest profit.
    vector<SalesRecord> top5 = avl.getTopK(5);
    assert(top5.size() == 5);
    for (int i = 1; i < 5; i++) {
        assert(top5[i - 1].totalProfit >= top5[i].totalProfit);
    }

    // Delete and re-insert 60 records to create tombstones and force a rehash.
    for (int i = 0; i < 60; i++) {
        assert(hash.removeByOrderId(records[i].orderId) == true);
        hash.insert(records[i]);
    }
    assert(hash.getSize() == 100);
    for (int i = 0; i < loaded; i++) {
        assert(hash.findByOrderId(records[i].orderId) != NULL);
    }
}

void testAvlBalanceAndHashRehash() {
    AVLTreeStore avl;
    HashTableStore hash;

    // Profits in increasing order would make a plain BST a straight line.
    // The AVL tree must rotate to stay short.
    for (int i = 1; i <= 500; i++) {
        SalesRecord r = makeRecord(1000 + i, i * 10.0);
        avl.insert(r);
        hash.insert(r);
    }

    assert(avl.getSize() == 500);
    assert(avl.getTreeHeight() <= 13); // An AVL tree with 500 nodes is at most about 12 levels tall.
    assert(hash.getSize() == 500);
    assert(hash.getCapacity() > 500);
    assert(hash.getLoadFactor() <= 0.70);
}

int main() {
    DynamicArrayStore arr;
    AVLTreeStore avl;
    HashTableStore hash;

    testBasicOperations(arr);
    testBasicOperations(avl);
    testBasicOperations(hash);
    testSameResultsOnSampleCsv();
    testAvlBalanceAndHashRehash();

    cout << "ALL TESTS PASSED!" << endl;
    return 0;
}
