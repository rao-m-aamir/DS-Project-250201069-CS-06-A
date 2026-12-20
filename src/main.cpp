#include "AVLTreeStore.h"
#include "Benchmark.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

static double elapsedUs(std::chrono::high_resolution_clock::time_point start,
                        std::chrono::high_resolution_clock::time_point end) {
    long long us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    return static_cast<double>(us);
}

static void printRecord(const SalesRecord& r) {
    std::cout << "  Order ID: " << r.orderId
              << " | Region: " << r.region
              << " | Item: " << r.itemType
              << " | Channel: " << r.salesChannel
              << " | Units: " << r.unitsSold
              << " | Price: $" << std::fixed << std::setprecision(2) << r.unitPrice
              << " | Revenue: $" << r.totalRevenue
              << " | Profit: $" << r.totalProfit << "\n";
}

static void clearInputLine() {
    std::cin.clear();
    std::cin.ignore(10000, '\n');
}

static void printMenu(const std::string& currentCsv, size_t loadedCount) {
    std::cout << "\n========================================\n"
              << "  MarginPulse — Retail Profit Engine\n"
              << "========================================\n"
              << "  Dataset : " << (loadedCount > 0 ? currentCsv : "(none loaded)")
              << " (" << loadedCount << " records)\n"
              << "----------------------------------------\n"
              << "  1. Load CSV dataset into all 3 stores\n"
              << "  2. Find order by Order ID (compare all 3)\n"
              << "  3. Profit-range query (compare all 3)\n"
              << "  4. Top-K highest-profit orders (AVL)\n"
              << "  5. Update order profit\n"
              << "  6. Delete order by Order ID\n"
              << "  7. Show structure stats & memory usage\n"
              << "  8. Run full benchmark (10k-100k -> CSV)\n"
              << "  0. Exit\n"
              << "----------------------------------------\n"
              << "Choice: ";
}

int main(int argc, char* argv[]) {
    // Non-interactive benchmark mode:
    //   marginpulse --benchmark <csv_path> [output_csv]
    if (argc >= 3 && std::string(argv[1]) == "--benchmark") {
        std::string csvPath = argv[2];
        std::string outPath = (argc >= 4) ? argv[3] : "benchmarks/results.csv";
        std::vector<BenchmarkResult> results = Benchmark::runSuite(csvPath, outPath);
        return results.empty() ? 1 : 0;
    }

    std::string csvPath = "data_scripts/sample_100_rows.csv";
    if (argc >= 2) {
        csvPath = argv[1];
    }

    DynamicArrayStore arrayStore;
    AVLTreeStore avlStore;
    HashTableStore hashStore;
    bool loaded = false;

    while (true) {
        printMenu(csvPath, arrayStore.size());

        int choice = -1;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                break;
            }
            std::cout << "Invalid input. Enter a number.\n";
            clearInputLine();
            continue;
        }
        clearInputLine();

        if (choice == 0) {
            std::cout << "Exiting MarginPulse.\n";
            break;
        }

        if (choice == 1) {
            if (loaded) {
                std::cout << "Note: restart CLI to reload a fresh dataset.\n";
                continue;
            }

            std::cout << "Enter CSV path [" << csvPath << "]: ";
            std::string inputPath;
            std::getline(std::cin, inputPath);
            if (!inputPath.empty()) {
                csvPath = inputPath;
            }

            std::cout << "Max rows to load (0 = all): ";
            size_t maxRows = 0;
            if (!(std::cin >> maxRows)) {
                maxRows = 0;
            }
            clearInputLine();

            std::vector<SalesRecord> buffer;
            size_t count = CSVLoader::loadToVector(csvPath, buffer, maxRows);
            if (count == 0) {
                std::cout << "Failed to load CSV from: " << csvPath << "\n";
                continue;
            }

            auto t0 = std::chrono::high_resolution_clock::now();
            for (size_t i = 0; i < buffer.size(); ++i) arrayStore.insert(buffer[i]);
            auto t1 = std::chrono::high_resolution_clock::now();

            auto t2 = std::chrono::high_resolution_clock::now();
            for (size_t i = 0; i < buffer.size(); ++i) avlStore.insert(buffer[i]);
            auto t3 = std::chrono::high_resolution_clock::now();

            auto t4 = std::chrono::high_resolution_clock::now();
            for (size_t i = 0; i < buffer.size(); ++i) hashStore.insert(buffer[i]);
            auto t5 = std::chrono::high_resolution_clock::now();

            loaded = true;
            std::cout << "Loaded " << count << " records:\n"
                      << "  DynamicArray insert: " << std::fixed << std::setprecision(2) << elapsedUs(t0, t1) / 1000.0 << " ms\n"
                      << "  AVLTree      insert: " << elapsedUs(t2, t3) / 1000.0 << " ms\n"
                      << "  HashTable    insert: " << elapsedUs(t4, t5) / 1000.0 << " ms\n";
        } else if (choice == 8) {
            std::cout << "Enter CSV path [" << csvPath << "]: ";
            std::string inputPath;
            std::getline(std::cin, inputPath);
            if (!inputPath.empty()) {
                csvPath = inputPath;
            }
            Benchmark::runSuite(csvPath, "benchmarks/results.csv");
        } else if (!loaded) {
            std::cout << "Please load a dataset first (Option 1).\n";
        } else if (choice == 2) {
            long long orderId = 0;
            std::cout << "Enter Order ID: ";
            if (!(std::cin >> orderId)) {
                clearInputLine();
                continue;
            }
            clearInputLine();

            auto t0 = std::chrono::high_resolution_clock::now();
            const SalesRecord* rArr = arrayStore.findByOrderId(orderId);
            auto t1 = std::chrono::high_resolution_clock::now();

            auto t2 = std::chrono::high_resolution_clock::now();
            const SalesRecord* rAvl = avlStore.findByOrderId(orderId);
            auto t3 = std::chrono::high_resolution_clock::now();

            auto t4 = std::chrono::high_resolution_clock::now();
            const SalesRecord* rHash = hashStore.findByOrderId(orderId);
            auto t5 = std::chrono::high_resolution_clock::now();

            if (rHash != nullptr) {
                printRecord(*rHash);
            } else {
                std::cout << "Order ID " << orderId << " not found.\n";
            }
            std::cout << "Found — Array: " << (rArr ? "yes" : "no")
                      << " | AVL: " << (rAvl ? "yes" : "no")
                      << " | Hash: " << (rHash ? "yes" : "no") << "\n";
            std::cout << "Timings (us) — Array: " << std::fixed << std::setprecision(2) << elapsedUs(t0, t1)
                      << " | AVL: " << elapsedUs(t2, t3)
                      << " | Hash: " << elapsedUs(t4, t5) << "\n";
        } else if (choice == 3) {
            double minP = 0.0, maxP = 0.0;
            std::cout << "Enter minProfit and maxProfit (space-separated): ";
            if (!(std::cin >> minP >> maxP)) {
                clearInputLine();
                continue;
            }
            clearInputLine();

            auto t0 = std::chrono::high_resolution_clock::now();
            std::vector<SalesRecord> resArr = arrayStore.findByProfitRange(minP, maxP);
            auto t1 = std::chrono::high_resolution_clock::now();

            auto t2 = std::chrono::high_resolution_clock::now();
            std::vector<SalesRecord> resAvl = avlStore.findByProfitRange(minP, maxP);
            auto t3 = std::chrono::high_resolution_clock::now();

            auto t4 = std::chrono::high_resolution_clock::now();
            std::vector<SalesRecord> resHash = hashStore.findByProfitRange(minP, maxP);
            auto t5 = std::chrono::high_resolution_clock::now();

            std::cout << "Matches — Array: " << resArr.size()
                      << " | AVL: " << resAvl.size()
                      << " | Hash: " << resHash.size() << "\n";
            std::cout << "Timings (us) — Array: " << std::fixed << std::setprecision(2) << elapsedUs(t0, t1)
                      << " | AVL: " << elapsedUs(t2, t3)
                      << " | Hash: " << elapsedUs(t4, t5) << "\n";

            size_t toShow = (resAvl.size() < 5) ? resAvl.size() : 5;
            if (toShow > 0) {
                std::cout << "First " << toShow << " matches (sorted by profit via AVL):\n";
                for (size_t i = 0; i < toShow; ++i) {
                    printRecord(resAvl[i]);
                }
            }
        } else if (choice == 4) {
            size_t k = 10;
            std::cout << "Enter K: ";
            if (!(std::cin >> k)) {
                clearInputLine();
                continue;
            }
            clearInputLine();

            auto t0 = std::chrono::high_resolution_clock::now();
            std::vector<SalesRecord> topK = avlStore.getTopK(k);
            auto t1 = std::chrono::high_resolution_clock::now();

            std::cout << "Top " << topK.size() << " orders (AVL reverse in-order in "
                      << std::fixed << std::setprecision(2) << elapsedUs(t0, t1) << " us):\n";
            for (size_t i = 0; i < topK.size(); ++i) {
                printRecord(topK[i]);
            }
        } else if (choice == 5) {
            long long orderId = 0;
            double newProfit = 0.0;
            std::cout << "Enter Order ID and new totalProfit: ";
            if (!(std::cin >> orderId >> newProfit)) {
                clearInputLine();
                continue;
            }
            clearInputLine();

            bool okArr = arrayStore.updateProfit(orderId, newProfit);
            bool okAvl = avlStore.updateProfit(orderId, newProfit);
            bool okHash = hashStore.updateProfit(orderId, newProfit);
            std::cout << "Updated — Array: " << (okArr ? "yes" : "no")
                      << " | AVL: " << (okAvl ? "yes" : "no")
                      << " | Hash: " << (okHash ? "yes" : "no") << "\n";
        } else if (choice == 6) {
            long long orderId = 0;
            std::cout << "Enter Order ID to delete: ";
            if (!(std::cin >> orderId)) {
                clearInputLine();
                continue;
            }
            clearInputLine();

            bool okArr = arrayStore.removeByOrderId(orderId);
            bool okAvl = avlStore.removeByOrderId(orderId);
            bool okHash = hashStore.removeByOrderId(orderId);
            std::cout << "Deleted — Array: " << (okArr ? "yes" : "no")
                      << " | AVL: " << (okAvl ? "yes" : "no")
                      << " | Hash: " << (okHash ? "yes" : "no") << "\n";
        } else if (choice == 7) {
            double mb = 1024.0 * 1024.0;
            std::cout << std::fixed << std::setprecision(3)
                      << "DynamicArray — size: " << arrayStore.size()
                      << " | RAM: " << arrayStore.getMemoryBytes() / mb << " MB\n"
                      << "AVLTree      — size: " << avlStore.size()
                      << " | height: " << avlStore.getTreeHeight()
                      << " | RAM: " << avlStore.getMemoryBytes() / mb << " MB\n"
                      << "HashTable    — size: " << hashStore.size()
                      << " | cap: " << hashStore.getCapacity()
                      << " | load: " << hashStore.getLoadFactor()
                      << " | tombstones: " << hashStore.getTombstoneCount()
                      << " | RAM: " << hashStore.getMemoryBytes() / mb << " MB\n";
        } else {
            std::cout << "Unknown option.\n";
        }
    }

    return 0;
}
