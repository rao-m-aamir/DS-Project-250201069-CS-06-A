#include "Benchmark.h"

#include "AVLTreeStore.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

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
//
// "template <class Store>" means Store can be any class. The compiler makes one
// copy of the function for each class we call it with (DynamicArrayStore,
// AVLTreeStore, HashTableStore). This works because all 3 classes have functions
// with the same names: insert, findByOrderId, findByProfitRange, and so on.

// Reads the CSV and inserts the first n rows into the store. Returns how many were inserted.
template <class Store>
int loadIntoStore(Store& store, string path, int n) {
    ifstream file(path);
    if (!file.is_open()) {
        return 0;
    }

    string line;
    getline(file, line); // Skip the header row.

    int loaded = 0;
    SalesRecord rec;
    while (loaded < n && getline(file, line)) {
        if (parseLine(line, rec)) {
            store.insert(rec);
            loaded++;
        }
    }
    return loaded;
}

template <class Store>
Result runBenchmark(Store& store, string csvPath, int n, SalesRecord* allRecords) {
    Result result;
    result.name = store.getName();

    seed = 42;

    // Prepare 4,000 lookups: 2,000 IDs that exist and 2,000 that do not.
    long long lookupIds[4000];
    for (int i = 0; i < 2000; i++) {
        lookupIds[2 * i] = allRecords[randomIndex(n)].orderId;
        lookupIds[2 * i + 1] = -100000000LL - i;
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

    // Prepare 2,000 records to delete and insert again (we store their position in allRecords).
    int deleteIndex[2000];
    for (int i = 0; i < 2000; i++) {
        deleteIndex[i] = randomIndex(n);
    }

    // Room for the results of one range query. At most n records can match.
    SalesRecord* matches = new SalesRecord[n];

    // 1. Load: read the CSV and insert n records.
    double start = getTimeMs();
    result.n = loadIntoStore(store, csvPath, n);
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
        store.findByProfitRange(rangeLow[i], rangeHigh[i], matches);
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
        SalesRecord& rec = allRecords[deleteIndex[i]];
        if (store.removeByOrderId(rec.orderId)) {
            store.insert(rec);
        }
    }
    result.deleteMs = getTimeMs() - start;

    delete[] matches;
    return result;
}

// ---------- Printing and saving ----------

void printResults(Result* results, int count) {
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
    for (int i = 0; i < count; i++) {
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

bool saveResults(Result* results, int count, string outputPath) {
    ofstream out(outputPath);
    if (!out.is_open()) {
        return false;
    }

    out << "DS_Name,N,Load_ms,Lookup_ms,Range_ms,Update_ms,Delete_ms,Peak_RAM_MB\n";
    out << fixed << setprecision(3);
    for (int i = 0; i < count; i++) {
        Result& r = results[i];
        out << r.name << "," << r.n << "," << r.loadMs << "," << r.lookupMs << ","
            << r.rangeMs << "," << r.updateMs << "," << r.deleteMs << "," << r.ramMB << "\n";
    }
    return true;
}

// ---------- Full suite ----------

bool runAllBenchmarks(string csvPath, string outputPath) {
    SalesRecord* allRecords = new SalesRecord[MAX_RECORDS];
    int total = loadCSV(csvPath, allRecords, MAX_RECORDS);
    if (total == 0) {
        cout << "Error: Could not load records from " << csvPath << "\n";
        delete[] allRecords;
        return false;
    }

    cout << "Loaded " << total << " records for benchmarking.\n";
    cout << "Running 10,000-op workload across N = 10k, 25k, 50k, 100k...\n\n";

    int sizes[4] = {10000, 25000, 50000, 100000};
    string names[3] = {"DynamicArray", "AVLTree", "HashTable"};
    Result results[12];
    int resultCount = 0;

    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        if (n > total) {
            cout << "Skipping N=" << n << " (dataset only has " << total << " rows).\n";
            continue;
        }

        for (int type = 0; type < 3; type++) {
            cout << "  Benchmarking " << left << setw(12) << names[type] << " | N = " << n << "..." << flush;

            // Each store is created fresh inside its own { } block, and its
            // destructor frees its memory when the block ends.
            Result r;
            if (type == 0) {
                DynamicArrayStore store;
                r = runBenchmark(store, csvPath, n, allRecords);
            } else if (type == 1) {
                AVLTreeStore store;
                r = runBenchmark(store, csvPath, n, allRecords);
            } else {
                HashTableStore store;
                r = runBenchmark(store, csvPath, n, allRecords);
            }

            cout << " done (Load: " << fixed << setprecision(1) << r.loadMs
                 << " ms, Lookup: " << r.lookupMs
                 << " ms, Range: " << r.rangeMs << " ms)\n";

            results[resultCount] = r;
            resultCount++;
        }
    }

    cout << "\n";
    printResults(results, resultCount);

    if (saveResults(results, resultCount, outputPath)) {
        cout << "\nExported benchmark results to: " << outputPath << "\n";
    } else {
        cout << "\nWarning: Failed to export CSV to: " << outputPath << "\n";
    }

    delete[] allRecords;
    return true;
}
