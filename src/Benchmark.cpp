#include "Benchmark.h"

#include "AVLTreeStore.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

double getTimeMs() {
    return chrono::duration<double, milli>(chrono::steady_clock::now().time_since_epoch()).count();
}

// ---------- Random numbers ----------
// A simple random number generator. It always gives the same numbers for the
// same starting seed, so every data structure gets exactly the same queries.

long long seed = 42;

long long nextRandom() {
    seed = (seed * 48271) % 2147483647;
    return seed;
}

// Random whole number from 0 to max - 1.
int randomIndex(int max) {
    return (int)(nextRandom() % max);
}

// Random decimal number between low and high.
double randomDouble(double low, double high) {
    double fraction = (double)nextRandom() / 2147483647.0;
    return low + fraction * (high - low);
}

// ---------- One benchmark run ----------

Result runBenchmark(DataStore& store, string csvPath, int n, vector<SalesRecord>& allRecords) {
    Result result;
    result.name = store.getName();

    seed = 42;

    // Prepare 4,000 lookups: 2,000 IDs that exist and 2,000 that do not.
    vector<long long> lookupIds;
    for (int i = 0; i < 2000; i++) {
        lookupIds.push_back(allRecords[randomIndex(n)].orderId);
        lookupIds.push_back(-100000000LL - i);
    }

    // Find the smallest and largest profit in the first n records.
    double minProfit = allRecords[0].totalProfit;
    double maxProfit = allRecords[0].totalProfit;
    for (int i = 1; i < n; i++) {
        if (allRecords[i].totalProfit < minProfit) minProfit = allRecords[i].totalProfit;
        if (allRecords[i].totalProfit > maxProfit) maxProfit = allRecords[i].totalProfit;
    }

    // Prepare 2,000 profit ranges, each between $500 and $20,000 wide.
    double rangeLow[2000];
    double rangeHigh[2000];
    for (int i = 0; i < 2000; i++) {
        rangeLow[i] = randomDouble(minProfit, maxProfit);
        rangeHigh[i] = rangeLow[i] + randomDouble(500.0, 20000.0);
    }

    // Prepare 2,000 profit updates.
    long long updateIds[2000];
    double newProfits[2000];
    for (int i = 0; i < 2000; i++) {
        updateIds[i] = allRecords[randomIndex(n)].orderId;
        newProfits[i] = randomDouble(minProfit, maxProfit);
    }

    // Prepare 2,000 records to delete and insert again.
    vector<SalesRecord> deleteRecords;
    for (int i = 0; i < 2000; i++) {
        deleteRecords.push_back(allRecords[randomIndex(n)]);
    }

    // 1. Load: read the CSV and insert n records.
    double start = getTimeMs();
    result.n = loadCSVIntoStore(csvPath, store, n);
    result.loadMs = getTimeMs() - start;
    result.ramMB = store.getMemoryBytes() / (1024.0 * 1024.0);

    // 2. 4,000 lookups by Order ID.
    start = getTimeMs();
    for (int i = 0; i < 4000; i++) {
        store.findByOrderId(lookupIds[i]);
    }
    result.lookupMs = getTimeMs() - start;

    // 3. 2,000 profit-range queries.
    start = getTimeMs();
    for (int i = 0; i < 2000; i++) {
        store.findByProfitRange(rangeLow[i], rangeHigh[i]);
    }
    result.rangeMs = getTimeMs() - start;

    // 4. 2,000 profit updates.
    start = getTimeMs();
    for (int i = 0; i < 2000; i++) {
        store.updateProfit(updateIds[i], newProfits[i]);
    }
    result.updateMs = getTimeMs() - start;

    // 5. 2,000 deletes, each followed by inserting the record again.
    start = getTimeMs();
    for (int i = 0; i < 2000; i++) {
        if (store.removeByOrderId(deleteRecords[i].orderId)) {
            store.insert(deleteRecords[i]);
        }
    }
    result.deleteMs = getTimeMs() - start;

    return result;
}

// ---------- Full suite ----------

bool runAllBenchmarks(string csvPath, string outputPath) {
    vector<SalesRecord> allRecords;
    int total = loadCSV(csvPath, allRecords, 0);
    if (total == 0) {
        cout << "Error: Could not load records from " << csvPath << "\n";
        return false;
    }

    cout << "Loaded " << total << " records for benchmarking.\n";
    cout << "Running 10,000-op workload across N = 10k, 25k, 50k, 100k...\n\n";

    int sizes[4] = {10000, 25000, 50000, 100000};
    vector<Result> results;

    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        if (n > total) {
            cout << "Skipping N=" << n << " (dataset only has " << total << " rows).\n";
            continue;
        }

        for (int type = 0; type < 3; type++) {
            DataStore* store;
            if (type == 0) {
                store = new DynamicArrayStore();
            } else if (type == 1) {
                store = new AVLTreeStore();
            } else {
                store = new HashTableStore();
            }

            cout << "  Benchmarking " << left << setw(12) << store->getName() << " | N = " << n << "..." << flush;
            Result r = runBenchmark(*store, csvPath, n, allRecords);
            cout << " done (Load: " << fixed << setprecision(1) << r.loadMs
                 << " ms, Lookup: " << r.lookupMs
                 << " ms, Range: " << r.rangeMs << " ms)\n";

            results.push_back(r);
            delete store;
        }
    }

    cout << "\n";
    printResults(results);

    if (saveResults(results, outputPath)) {
        cout << "\nExported benchmark results to: " << outputPath << "\n";
    } else {
        cout << "\nWarning: Failed to export CSV to: " << outputPath << "\n";
    }
    return true;
}

void printResults(vector<Result>& results) {
    cout << left << setw(14) << "DS_Name" << right
         << setw(8) << "N"
         << setw(11) << "Load_ms"
         << setw(11) << "Lookup_ms"
         << setw(11) << "Range_ms"
         << setw(11) << "Update_ms"
         << setw(11) << "Delete_ms"
         << setw(13) << "Peak_RAM_MB" << "\n";
    cout << string(90, '-') << "\n";

    cout << fixed << setprecision(2);
    for (int i = 0; i < (int)results.size(); i++) {
        Result& r = results[i];
        cout << left << setw(14) << r.name << right
             << setw(8) << r.n
             << setw(11) << r.loadMs
             << setw(11) << r.lookupMs
             << setw(11) << r.rangeMs
             << setw(11) << r.updateMs
             << setw(11) << r.deleteMs
             << setw(13) << r.ramMB << "\n";
    }
}

bool saveResults(vector<Result>& results, string outputPath) {
    ofstream out(outputPath);
    if (!out.is_open()) {
        return false;
    }

    out << "DS_Name,N,Load_ms,Lookup_ms,Range_ms,Update_ms,Delete_ms,Peak_RAM_MB\n";
    out << fixed << setprecision(3);
    for (int i = 0; i < (int)results.size(); i++) {
        Result& r = results[i];
        out << r.name << "," << r.n << "," << r.loadMs << "," << r.lookupMs << ","
            << r.rangeMs << "," << r.updateMs << "," << r.deleteMs << "," << r.ramMB << "\n";
    }
    return true;
}
