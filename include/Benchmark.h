#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "DataStore.h"

// Timings for one data structure at one size N.
struct Result {
    string name;
    int n;
    double loadMs;
    double lookupMs;
    double rangeMs;
    double updateMs;
    double deleteMs;
    double ramMB;
};

// Current time in milliseconds. Subtract two values to get how long something took.
double getTimeMs();

// Runs the same workload on one store with the first n records of the CSV.
Result runBenchmark(DataStore& store, string csvPath, int n, vector<SalesRecord>& allRecords);

// Runs all 3 stores for N = 10k, 25k, 50k, 100k, prints a table and saves it to outputPath.
// Returns false if the CSV could not be loaded.
bool runAllBenchmarks(string csvPath, string outputPath);

void printResults(vector<Result>& results);
bool saveResults(vector<Result>& results, string outputPath);

#endif
