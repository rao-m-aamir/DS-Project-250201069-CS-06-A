#include "Benchmark.h"

#include "AVLTreeStore.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

// Simple pseudo-random number generator (same sequence on every computer).
static unsigned long long nextRandom(unsigned long long& state) {
    state = (state * 48271ULL) % 2147483647ULL;
    return state;
}

static size_t randomIndex(unsigned long long& state, size_t maxExclusive) {
    return static_cast<size_t>(nextRandom(state) % maxExclusive);
}

static double randomDouble(unsigned long long& state, double low, double high) {
    double fraction = static_cast<double>(nextRandom(state)) / 2147483647.0;
    return low + fraction * (high - low);
}

static double elapsedMs(std::chrono::high_resolution_clock::time_point start,
                        std::chrono::high_resolution_clock::time_point end) {
    long long us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    return static_cast<double>(us) / 1000.0;
}

static IDataStore* createStore(const std::string& storeType) {
    if (storeType == "array") {
        return new DynamicArrayStore();
    }
    if (storeType == "avl") {
        return new AVLTreeStore();
    }
    return new HashTableStore();
}

BenchmarkResult Benchmark::runSingle(const std::string& storeType,
                                     const std::string& csvPath,
                                     size_t n,
                                     const std::vector<SalesRecord>& referenceRecords) {
    BenchmarkResult res;
    res.n = n;
    res.loadMs = 0.0;
    res.lookupMs = 0.0;
    res.rangeMs = 0.0;
    res.updateMs = 0.0;
    res.deleteMs = 0.0;
    res.peakRamMB = 0.0;

    IDataStore* store = createStore(storeType);
    res.dsName = store->getName();

    // Fixed seed so every data structure gets the exact same queries.
    unsigned long long seed = 42;

    // Prepare 4,000 exact ID lookups (2,000 hits + 2,000 misses).
    const size_t lookupCount = 4000;
    std::vector<long long> lookupIds;
    for (size_t i = 0; i < lookupCount / 2; ++i) {
        size_t idx = randomIndex(seed, n);
        lookupIds.push_back(referenceRecords[idx].orderId);
        lookupIds.push_back(-100000000LL - static_cast<long long>(i));
    }

    // Find min and max profit in the first N records.
    double minP = referenceRecords[0].totalProfit;
    double maxP = referenceRecords[0].totalProfit;
    for (size_t i = 1; i < n; ++i) {
        if (referenceRecords[i].totalProfit < minP) minP = referenceRecords[i].totalProfit;
        if (referenceRecords[i].totalProfit > maxP) maxP = referenceRecords[i].totalProfit;
    }

    // Prepare 2,000 profit-range queries (window width between $500 and $20,000).
    const size_t rangeCount = 2000;
    std::vector<double> rangeLow;
    std::vector<double> rangeHigh;
    for (size_t i = 0; i < rangeCount; ++i) {
        double lo = randomDouble(seed, minP, maxP);
        double width = randomDouble(seed, 500.0, 20000.0);
        rangeLow.push_back(lo);
        rangeHigh.push_back(lo + width);
    }

    // Prepare 2,000 profit updates.
    const size_t updateCount = 2000;
    std::vector<long long> updateIds;
    std::vector<double> newProfits;
    for (size_t i = 0; i < updateCount; ++i) {
        size_t idx = randomIndex(seed, n);
        updateIds.push_back(referenceRecords[idx].orderId);
        newProfits.push_back(randomDouble(seed, minP, maxP));
    }

    // Prepare 2,000 delete + re-insert records.
    const size_t deleteCount = 2000;
    std::vector<SalesRecord> deleteRecords;
    for (size_t i = 0; i < deleteCount; ++i) {
        size_t idx = randomIndex(seed, n);
        deleteRecords.push_back(referenceRecords[idx]);
    }

    // 1. Bulk Load (parse CSV and insert N records).
    auto t0 = std::chrono::high_resolution_clock::now();
    size_t loaded = CSVLoader::loadIntoStore(csvPath, *store, n);
    auto t1 = std::chrono::high_resolution_clock::now();
    res.loadMs = elapsedMs(t0, t1);
    res.n = loaded;
    res.peakRamMB = static_cast<double>(store->getMemoryBytes()) / (1024.0 * 1024.0);

    // Keeps compiler from skipping timed calls.
    volatile size_t checkCount = 0;

    // 2. 4,000 Exact Order ID Lookups.
    t0 = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < lookupIds.size(); ++i) {
        const SalesRecord* found = store->findByOrderId(lookupIds[i]);
        if (found != nullptr) {
            checkCount = checkCount + 1;
        }
    }
    t1 = std::chrono::high_resolution_clock::now();
    res.lookupMs = elapsedMs(t0, t1);

    // 3. 2,000 Profit-Range Queries.
    t0 = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < rangeCount; ++i) {
        std::vector<SalesRecord> matches = store->findByProfitRange(rangeLow[i], rangeHigh[i]);
        checkCount = checkCount + matches.size();
    }
    t1 = std::chrono::high_resolution_clock::now();
    res.rangeMs = elapsedMs(t0, t1);

    // 4. 2,000 Profit Updates.
    t0 = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < updateCount; ++i) {
        if (store->updateProfit(updateIds[i], newProfits[i])) {
            checkCount = checkCount + 1;
        }
    }
    t1 = std::chrono::high_resolution_clock::now();
    res.updateMs = elapsedMs(t0, t1);

    // 5. 2,000 Deletions + Re-insertions.
    t0 = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < deleteCount; ++i) {
        if (store->removeByOrderId(deleteRecords[i].orderId)) {
            store->insert(deleteRecords[i]);
            checkCount = checkCount + 1;
        }
    }
    t1 = std::chrono::high_resolution_clock::now();
    res.deleteMs = elapsedMs(t0, t1);

    delete store;
    return res;
}

std::vector<BenchmarkResult> Benchmark::runSuite(const std::string& csvPath,
                                                 const std::string& outputCsvPath) {
    std::vector<BenchmarkResult> allResults;
    std::vector<SalesRecord> allRecords;

    size_t totalAvailable = CSVLoader::loadToVector(csvPath, allRecords, 0);
    if (totalAvailable == 0) {
        std::cerr << "Error: Could not load records from " << csvPath << "\n";
        return allResults;
    }

    size_t sizes[4] = {10000, 25000, 50000, 100000};
    std::string stores[3] = {"array", "avl", "hash"};

    std::cout << "Loaded " << totalAvailable << " records for benchmarking.\n";
    std::cout << "Running 10,000-op workload across N = 10k, 25k, 50k, 100k...\n\n";

    for (int s = 0; s < 4; ++s) {
        size_t n = sizes[s];
        if (n > totalAvailable) {
            std::cout << "Skipping N=" << n << " (dataset only has " << totalAvailable << " rows).\n";
            continue;
        }
        for (int t = 0; t < 3; ++t) {
            std::cout << "  Benchmarking " << std::left << std::setw(6) << stores[t]
                      << " | N = " << n << "..." << std::flush;
            BenchmarkResult r = runSingle(stores[t], csvPath, n, allRecords);
            std::cout << " done (Load: " << std::fixed << std::setprecision(1) << r.loadMs
                      << " ms, Lookup: " << r.lookupMs
                      << " ms, Range: " << r.rangeMs << " ms)\n";
            allResults.push_back(r);
        }
    }

    std::cout << "\n";
    printTable(allResults);

    if (exportCsv(allResults, outputCsvPath)) {
        std::cout << "\nExported benchmark results to: " << outputCsvPath << "\n";
    } else {
        std::cerr << "\nWarning: Failed to export CSV to: " << outputCsvPath << "\n";
    }

    return allResults;
}

void Benchmark::printTable(const std::vector<BenchmarkResult>& results) {
    std::cout << std::left
              << std::setw(14) << "DS_Name"
              << std::right
              << std::setw(8) << "N"
              << std::setw(11) << "Load_ms"
              << std::setw(11) << "Lookup_ms"
              << std::setw(11) << "Range_ms"
              << std::setw(11) << "Update_ms"
              << std::setw(11) << "Delete_ms"
              << std::setw(13) << "Peak_RAM_MB"
              << "\n";
    std::cout << std::string(90, '-') << "\n";

    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < results.size(); ++i) {
        const BenchmarkResult& r = results[i];
        std::cout << std::left
                  << std::setw(14) << r.dsName
                  << std::right
                  << std::setw(8) << r.n
                  << std::setw(11) << r.loadMs
                  << std::setw(11) << r.lookupMs
                  << std::setw(11) << r.rangeMs
                  << std::setw(11) << r.updateMs
                  << std::setw(11) << r.deleteMs
                  << std::setw(13) << r.peakRamMB
                  << "\n";
    }
}

bool Benchmark::exportCsv(const std::vector<BenchmarkResult>& results,
                          const std::string& outputCsvPath) {
    std::ofstream out(outputCsvPath);
    if (!out.is_open()) {
        return false;
    }

    out << "DS_Name,N,Load_ms,Lookup_ms,Range_ms,Update_ms,Delete_ms,Peak_RAM_MB\n";
    out << std::fixed << std::setprecision(3);

    for (size_t i = 0; i < results.size(); ++i) {
        const BenchmarkResult& r = results[i];
        out << r.dsName << ","
            << r.n << ","
            << r.loadMs << ","
            << r.lookupMs << ","
            << r.rangeMs << ","
            << r.updateMs << ","
            << r.deleteMs << ","
            << r.peakRamMB << "\n";
    }

    return true;
}
