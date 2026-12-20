#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "IDataStore.h"
#include <cstddef>
#include <string>
#include <vector>

struct BenchmarkResult {
    std::string dsName;
    size_t n;
    double loadMs;
    double lookupMs;
    double rangeMs;
    double updateMs;
    double deleteMs;
    double peakRamMB;
};

class Benchmark {
public:
    // Runs identical workloads for all three data structures across
    // N = 10000, 25000, 50000, 100000 (skipping sizes larger than dataset).
    static std::vector<BenchmarkResult> runSuite(const std::string& csvPath,
                                                 const std::string& outputCsvPath);

    // Runs one benchmark for a given store type: "array", "avl", or "hash".
    static BenchmarkResult runSingle(const std::string& storeType,
                                     const std::string& csvPath,
                                     size_t n,
                                     const std::vector<SalesRecord>& referenceRecords);

    // Prints a simple summary table to the console.
    static void printTable(const std::vector<BenchmarkResult>& results);

    // Writes results to a CSV file.
    static bool exportCsv(const std::vector<BenchmarkResult>& results,
                          const std::string& outputCsvPath);
};

#endif // BENCHMARK_H
