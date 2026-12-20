#include "Benchmark.h"

#include "AVLTreeStore.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#ifdef _MSC_VER
#pragma comment(lib, "psapi.lib")
#endif
#else
#include <sys/resource.h>
#endif

using Clock = std::chrono::high_resolution_clock;

static double elapsedMs(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

static std::unique_ptr<IDataStore> createStore(const std::string& storeType) {
    if (storeType == "array") {
        return std::make_unique<DynamicArrayStore>();
    }
    if (storeType == "avl") {
        return std::make_unique<AVLTreeStore>();
    }
    return std::make_unique<HashTableStore>();
}

double Benchmark::getProcessRssMB() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0);
    }
    return 0.0;
#else
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<double>(usage.ru_maxrss) / 1024.0;
    }
    return 0.0;
#endif
}

BenchmarkResult Benchmark::runSingle(const std::string& storeType,
                                     const std::string& csvPath,
                                     size_t n,
                                     const std::vector<SalesRecord>& referenceRecords) {
    BenchmarkResult res;
    res.n = n;
    res.loadMs = res.lookupMs = res.rangeMs = res.updateMs = res.deleteMs = 0.0;
    res.peakRamMB = res.osRssMB = 0.0;

    std::unique_ptr<IDataStore> store = createStore(storeType);
    res.dsName = store->getName();

    // Fixed seed so every data structure faces identical queries.
    std::mt19937 rng(42);
    std::uniform_int_distribution<size_t> indexDist(0, n - 1);

    // Prepare 4,000 exact lookups (2,000 hits + 2,000 misses).
    const size_t lookupCount = 4000;
    std::vector<long long> lookupIds;
    lookupIds.reserve(lookupCount);
    for (size_t i = 0; i < lookupCount / 2; ++i) {
        lookupIds.push_back(referenceRecords[indexDist(rng)].orderId);
        lookupIds.push_back(-100000000LL - static_cast<long long>(i)); // Guaranteed miss.
    }

    // Prepare 2,000 profit-range queries (focused pricing windows).
    const size_t rangeCount = 2000;
    double minP = referenceRecords[0].totalProfit;
    double maxP = referenceRecords[0].totalProfit;
    for (size_t i = 1; i < n; ++i) {
        if (referenceRecords[i].totalProfit < minP) minP = referenceRecords[i].totalProfit;
        if (referenceRecords[i].totalProfit > maxP) maxP = referenceRecords[i].totalProfit;
    }
    std::uniform_real_distribution<double> profitStartDist(minP, maxP);
    std::uniform_real_distribution<double> windowWidthDist(500.0, 20000.0);

    std::vector<double> rangeLow;
    std::vector<double> rangeHigh;
    rangeLow.reserve(rangeCount);
    rangeHigh.reserve(rangeCount);
    for (size_t i = 0; i < rangeCount; ++i) {
        double lo = profitStartDist(rng);
        double hi = lo + windowWidthDist(rng);
        rangeLow.push_back(lo);
        rangeHigh.push_back(hi);
    }

    // Prepare 2,000 update operations.
    const size_t updateCount = 2000;
    std::vector<long long> updateIds;
    std::vector<double> newProfits;
    updateIds.reserve(updateCount);
    newProfits.reserve(updateCount);
    for (size_t i = 0; i < updateCount; ++i) {
        updateIds.push_back(referenceRecords[indexDist(rng)].orderId);
        newProfits.push_back(profitStartDist(rng));
    }

    // Prepare 2,000 delete + re-insert records.
    const size_t deleteCount = 2000;
    std::vector<SalesRecord> deleteRecords;
    deleteRecords.reserve(deleteCount);
    for (size_t i = 0; i < deleteCount; ++i) {
        deleteRecords.push_back(referenceRecords[indexDist(rng)]);
    }

    // 1. Bulk Load (parse CSV + insert N records).
    auto t0 = Clock::now();
    size_t loaded = CSVLoader::loadIntoStore(csvPath, *store, n);
    auto t1 = Clock::now();
    res.loadMs = elapsedMs(t0, t1);
    res.n = loaded;

    res.peakRamMB = static_cast<double>(store->getMemoryBytes()) / (1024.0 * 1024.0);
    res.osRssMB = getProcessRssMB();

    // Prevent compiler from optimizing away read-only benchmark calls.
    volatile size_t sink = 0;

    // 2. 4,000 Exact Order ID Lookups.
    t0 = Clock::now();
    for (size_t i = 0; i < lookupIds.size(); ++i) {
        const SalesRecord* found = store->findByOrderId(lookupIds[i]);
        if (found) {
            sink = sink + 1;
        }
    }
    t1 = Clock::now();
    res.lookupMs = elapsedMs(t0, t1);

    // 3. 2,000 Profit-Range Queries.
    t0 = Clock::now();
    for (size_t i = 0; i < rangeCount; ++i) {
        std::vector<SalesRecord> matches = store->findByProfitRange(rangeLow[i], rangeHigh[i]);
        sink = sink + matches.size();
    }
    t1 = Clock::now();
    res.rangeMs = elapsedMs(t0, t1);

    // 4. 2,000 Profit Updates.
    t0 = Clock::now();
    for (size_t i = 0; i < updateCount; ++i) {
        if (store->updateProfit(updateIds[i], newProfits[i])) {
            sink = sink + 1;
        }
    }
    t1 = Clock::now();
    res.updateMs = elapsedMs(t0, t1);

    // 5. 2,000 Deletions + Re-insertions.
    t0 = Clock::now();
    for (size_t i = 0; i < deleteCount; ++i) {
        if (store->removeByOrderId(deleteRecords[i].orderId)) {
            store->insert(deleteRecords[i]);
            sink = sink + 1;
        }
    }
    t1 = Clock::now();
    res.deleteMs = elapsedMs(t0, t1);

    (void)sink;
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

    const std::vector<size_t> sizes = {10000, 25000, 50000, 100000};
    const std::vector<std::string> stores = {"array", "avl", "hash"};

    std::cout << "Loaded " << totalAvailable << " records for benchmark reference.\n";
    std::cout << "Running 10,000-op mixed stress workload across N = 10k, 25k, 50k, 100k...\n\n";

    for (size_t n : sizes) {
        if (n > totalAvailable) {
            std::cout << "Skipping N=" << n << " (dataset only has " << totalAvailable << " rows).\n";
            continue;
        }
        for (const std::string& storeType : stores) {
            std::cout << "  Benchmarking " << std::left << std::setw(6) << storeType
                      << " | N = " << n << "..." << std::flush;
            BenchmarkResult r = runSingle(storeType, csvPath, n, allRecords);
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
              << std::setw(11) << "RSS_MB"
              << "\n";
    std::cout << std::string(101, '-') << "\n";

    std::cout << std::fixed << std::setprecision(2);
    for (const auto& r : results) {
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
                  << std::setw(11) << r.osRssMB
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

    for (const auto& r : results) {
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
