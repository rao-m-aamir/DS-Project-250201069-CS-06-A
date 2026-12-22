#include "CSVLoader.h"

#include <fstream>
#include <sstream>

// CSV columns we use:
// 0 = Region, 2 = Item Type, 3 = Sales Channel, 6 = Order ID,
// 8 = Units Sold, 9 = Unit Price, 11 = Total Revenue, 13 = Total Profit
bool parseLine(string line, SalesRecord& rec) {
    // Windows files end each line with '\r', remove it.
    if (!line.empty() && line[line.length() - 1] == '\r') {
        line.pop_back();
    }

    // Split the line at every comma.
    string fields[14];
    int count = 0;
    stringstream ss(line);
    string field;
    while (count < 14 && getline(ss, field, ',')) {
        fields[count] = field;
        count++;
    }

    if (count < 14) {
        return false;
    }

    // stoll / stoi / stod turn text into numbers. They throw an error if the text is not a number.
    try {
        rec.region       = fields[0];
        rec.itemType     = fields[2];
        rec.salesChannel = fields[3];
        rec.orderId      = stoll(fields[6]);
        rec.unitsSold    = stoi(fields[8]);
        rec.unitPrice    = stod(fields[9]);
        rec.totalRevenue = stod(fields[11]);
        rec.totalProfit  = stod(fields[13]);
    } catch (...) {
        return false;
    }

    return true;
}

int loadCSV(string path, vector<SalesRecord>& records, int maxRows) {
    ifstream file(path);
    if (!file.is_open()) {
        return 0;
    }

    records.clear();

    string line;
    getline(file, line); // Skip the header row.

    int loaded = 0;
    SalesRecord rec;
    while (getline(file, line)) {
        if (maxRows > 0 && loaded == maxRows) {
            break;
        }
        if (parseLine(line, rec)) {
            records.push_back(rec);
            loaded++;
        }
    }

    return loaded;
}

int loadCSVIntoStore(string path, DataStore& store, int maxRows) {
    ifstream file(path);
    if (!file.is_open()) {
        return 0;
    }

    string line;
    getline(file, line); // Skip the header row.

    int loaded = 0;
    SalesRecord rec;
    while (getline(file, line)) {
        if (maxRows > 0 && loaded == maxRows) {
            break;
        }
        if (parseLine(line, rec)) {
            store.insert(rec);
            loaded++;
        }
    }

    return loaded;
}
