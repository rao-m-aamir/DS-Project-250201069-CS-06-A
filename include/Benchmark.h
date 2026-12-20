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
    double osRssMB;
};

class Benchmark {
public:
    // Runs identical stress workloads for all three data structures across
    // N in {10000, 25000, 50000, 100000} (skipping sizes larger than dataset).
    static std::vector<BenchmarkResult> runSuite(const std::string& csvPath,
                                                 const std::string& outputCsvPath);

    // Runs a single benchmark for one store type: "array", "avl", or "hash".
    static BenchmarkResult runSingle(const std::string& storeType,
                                     const std::string& csvPath,
                                     size_t n,
                                     const std::vector<SalesRecord>& sampleRecords);

    // Prints a formatted console summary table.
    static void printTable(const std::vector<BenchmarkResult>& results);

    // Exports results to CSV matching spec columns.
    static bool exportCsv(const std::vector<BenchmarkResult>& results,
                          const std::string& outputCsvPath);

    // Returns current process resident memory in MB (best-effort OS check).
    static double getProcessRssMB();
};

#endif // BENCHMARK_H
