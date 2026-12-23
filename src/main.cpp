#include "AVLTreeStore.h"
#include "Benchmark.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include <iomanip>
#include <iostream>
using namespace std;

DynamicArrayStore arrayStore;
AVLTreeStore avlStore;
HashTableStore hashStore;
string csvPath = DATASET_CSV;
bool loaded = false;

void printRecord(SalesRecord& r) {
    cout << "  Order ID: " << r.orderId
         << " | Region: " << r.region
         << " | Item: " << r.itemType
         << " | Channel: " << r.salesChannel
         << " | Units: " << r.unitsSold
         << " | Price: $" << fixed << setprecision(2) << r.unitPrice
         << " | Revenue: $" << r.totalRevenue
         << " | Profit: $" << r.totalProfit << "\n";
}

// Throws away the rest of the line the user typed (including the Enter key).
void clearInput() {
    cin.clear();
    cin.ignore(10000, '\n');
}

string yesNo(bool value) {
    if (value) {
        return "yes";
    }
    return "no";
}

void loadDataset() {
    if (loaded) {
        cout << "Note: restart CLI to reload a fresh dataset.\n";
        return;
    }

    cout << "Enter CSV path [" << csvPath << "]: ";
    string input;
    getline(cin, input);
    if (input != "") {
        csvPath = input;
    }

    cout << "Max rows to load (0 = all, up to " << MAX_RECORDS << "): ";
    int maxRows = 0;
    if (!(cin >> maxRows)) {
        maxRows = 0;
    }
    clearInput();
    if (maxRows <= 0 || maxRows > MAX_RECORDS) {
        maxRows = MAX_RECORDS;
    }

    SalesRecord* records = new SalesRecord[maxRows];
    int count = loadCSV(csvPath, records, maxRows);
    if (count == 0) {
        cout << "Failed to load CSV from: " << csvPath << "\n";
        delete[] records;
        return;
    }

    double start = getTimeMs();
    for (int i = 0; i < count; i++) arrayStore.insert(records[i]);
    double arrayMs = getTimeMs() - start;

    start = getTimeMs();
    for (int i = 0; i < count; i++) avlStore.insert(records[i]);
    double avlMs = getTimeMs() - start;

    start = getTimeMs();
    for (int i = 0; i < count; i++) hashStore.insert(records[i]);
    double hashMs = getTimeMs() - start;

    delete[] records;
    loaded = true;
    cout << "Loaded " << count << " records:\n" << fixed << setprecision(2)
         << "  DynamicArray insert: " << arrayMs << " ms\n"
         << "  AVLTree      insert: " << avlMs << " ms\n"
         << "  HashTable    insert: " << hashMs << " ms\n";
}

void findOrder() {
    long long orderId;
    cout << "Enter Order ID: ";
    if (!(cin >> orderId)) {
        cout << "Invalid input.\n";
        clearInput();
        return;
    }
    clearInput();

    double start = getTimeMs();
    SalesRecord* inArray = arrayStore.findByOrderId(orderId);
    double arrayMs = getTimeMs() - start;

    start = getTimeMs();
    SalesRecord* inAvl = avlStore.findByOrderId(orderId);
    double avlMs = getTimeMs() - start;

    start = getTimeMs();
    SalesRecord* inHash = hashStore.findByOrderId(orderId);
    double hashMs = getTimeMs() - start;

    if (inHash != NULL) {
        printRecord(*inHash);
    } else {
        cout << "Order ID " << orderId << " not found.\n";
    }
    cout << "Found - Array: " << yesNo(inArray != NULL)
         << " | AVL: " << yesNo(inAvl != NULL)
         << " | Hash: " << yesNo(inHash != NULL) << "\n";
    cout << "Timings (us) - Array: " << fixed << setprecision(2) << arrayMs * 1000
         << " | AVL: " << avlMs * 1000
         << " | Hash: " << hashMs * 1000 << "\n";
}

void profitRange() {
    double minProfit, maxProfit;
    cout << "Enter minProfit and maxProfit (space-separated): ";
    if (!(cin >> minProfit >> maxProfit)) {
        cout << "Invalid input.\n";
        clearInput();
        return;
    }
    clearInput();

    // Room for every record, in case they all match. The array store never
    // merges duplicate IDs, so it always holds the most records of the three.
    SalesRecord* results = new SalesRecord[arrayStore.getSize()];

    double start = getTimeMs();
    int arrayCount = arrayStore.findByProfitRange(minProfit, maxProfit, results);
    double arrayMs = getTimeMs() - start;

    start = getTimeMs();
    int hashCount = hashStore.findByProfitRange(minProfit, maxProfit, results);
    double hashMs = getTimeMs() - start;

    // AVL goes last, so its results (sorted by profit) are the ones left in the array to print.
    start = getTimeMs();
    int avlCount = avlStore.findByProfitRange(minProfit, maxProfit, results);
    double avlMs = getTimeMs() - start;

    cout << "Matches - Array: " << arrayCount
         << " | AVL: " << avlCount
         << " | Hash: " << hashCount << "\n";
    cout << "Timings (us) - Array: " << fixed << setprecision(2) << arrayMs * 1000
         << " | AVL: " << avlMs * 1000
         << " | Hash: " << hashMs * 1000 << "\n";

    int toShow = avlCount;
    if (toShow > 5) {
        toShow = 5;
    }
    if (toShow > 0) {
        cout << "First " << toShow << " matches (sorted by profit via AVL):\n";
        for (int i = 0; i < toShow; i++) {
            printRecord(results[i]);
        }
    }

    delete[] results;
}

void topK() {
    int k;
    cout << "Enter K: ";
    if (!(cin >> k) || k <= 0) {
        cout << "Invalid input.\n";
        clearInput();
        return;
    }
    clearInput();
    if (k > avlStore.getSize()) {
        k = avlStore.getSize();
    }

    SalesRecord* top = new SalesRecord[k];

    double start = getTimeMs();
    int count = avlStore.getTopK(k, top);
    double ms = getTimeMs() - start;

    cout << "Top " << count << " orders (AVL reverse in-order in "
         << fixed << setprecision(2) << ms * 1000 << " us):\n";
    for (int i = 0; i < count; i++) {
        printRecord(top[i]);
    }

    delete[] top;
}

void updateOrder() {
    long long orderId;
    double newProfit;
    cout << "Enter Order ID and new totalProfit: ";
    if (!(cin >> orderId >> newProfit)) {
        cout << "Invalid input.\n";
        clearInput();
        return;
    }
    clearInput();

    bool inArray = arrayStore.updateProfit(orderId, newProfit);
    bool inAvl = avlStore.updateProfit(orderId, newProfit);
    bool inHash = hashStore.updateProfit(orderId, newProfit);
    cout << "Updated - Array: " << yesNo(inArray)
         << " | AVL: " << yesNo(inAvl)
         << " | Hash: " << yesNo(inHash) << "\n";
}

void deleteOrder() {
    long long orderId;
    cout << "Enter Order ID to delete: ";
    if (!(cin >> orderId)) {
        cout << "Invalid input.\n";
        clearInput();
        return;
    }
    clearInput();

    bool inArray = arrayStore.removeByOrderId(orderId);
    bool inAvl = avlStore.removeByOrderId(orderId);
    bool inHash = hashStore.removeByOrderId(orderId);
    cout << "Deleted - Array: " << yesNo(inArray)
         << " | AVL: " << yesNo(inAvl)
         << " | Hash: " << yesNo(inHash) << "\n";
}

void showStats() {
    double mb = 1024.0 * 1024.0;
    cout << fixed << setprecision(3)
         << "DynamicArray - size: " << arrayStore.getSize()
         << " | RAM: " << arrayStore.getMemoryBytes() / mb << " MB\n"
         << "AVLTree      - size: " << avlStore.getSize()
         << " | height: " << avlStore.getTreeHeight()
         << " | RAM: " << avlStore.getMemoryBytes() / mb << " MB\n"
         << "HashTable    - size: " << hashStore.getSize()
         << " | cap: " << hashStore.getCapacity()
         << " | load: " << hashStore.getLoadFactor()
         << " | tombstones: " << hashStore.getTombstones()
         << " | RAM: " << hashStore.getMemoryBytes() / mb << " MB\n";
}

void runBenchmarkMenu() {
    cout << "Enter CSV path [" << csvPath << "]: ";
    string input;
    getline(cin, input);
    if (input != "") {
        csvPath = input;
    }
    runAllBenchmarks(csvPath, "benchmarks/results.csv");
}

int main(int argc, char* argv[]) {
    // Benchmark mode without the menu:
    //   marginpulse --benchmark [csv_path] [output_csv]
    // Without csv_path it uses the dataset in the data folder.
    if (argc >= 2 && string(argv[1]) == "--benchmark") {
        string benchmarkCsv = DATASET_CSV;
        if (argc >= 3) {
            benchmarkCsv = argv[2];
        }
        string outputPath = "benchmarks/results.csv";
        if (argc >= 4) {
            outputPath = argv[3];
        }
        if (runAllBenchmarks(benchmarkCsv, outputPath)) {
            return 0;
        }
        return 1;
    }

    if (argc >= 2) {
        csvPath = argv[1];
    }

    int choice = -1;
    do {
        string datasetName = "(none loaded)";
        if (loaded) {
            datasetName = csvPath;
        }

        cout << "\n========================================\n"
             << "  MarginPulse - Retail Profit Engine\n"
             << "========================================\n"
             << "  Dataset : " << datasetName
             << " (" << arrayStore.getSize() << " records)\n"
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

        cin >> choice;
        if (cin.eof()) {
            break; // Input ended (for example a piped file ran out).
        }
        if (cin.fail()) {
            cout << "Invalid input. Enter a number.\n";
            clearInput();
            choice = -1;
            continue;
        }
        clearInput();

        // Options 2 to 7 need data loaded first.
        if (choice >= 2 && choice <= 7 && !loaded) {
            cout << "Please load a dataset first (Option 1).\n";
            continue;
        }

        switch (choice) {
            case 1: loadDataset();      break;
            case 2: findOrder();        break;
            case 3: profitRange();      break;
            case 4: topK();             break;
            case 5: updateOrder();      break;
            case 6: deleteOrder();      break;
            case 7: showStats();        break;
            case 8: runBenchmarkMenu(); break;
            case 0: cout << "Exiting MarginPulse.\n"; break;
            default: cout << "Unknown option.\n";
        }
    } while (choice != 0);

    return 0;
}
