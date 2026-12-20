#include "CSVLoader.h"

#include <exception>
#include <fstream>
#include <sstream>

bool CSVLoader::parseLine(const std::string& line, SalesRecord& outRecord) {
    if (line.empty()) {
        return false;
    }

    // Trim trailing carriage return (\r) for Windows CRLF files.
    std::string clean = line;
    if (!clean.empty() && clean.back() == '\r') {
        clean.pop_back();
    }

    std::vector<std::string> fields;
    fields.reserve(14);

    std::stringstream ss(clean);
    std::string field;
    while (std::getline(ss, field, ',')) {
        fields.push_back(field);
    }

    // Expected Kaggle CSV format has 14 columns.
    if (fields.size() < 14) {
        return false;
    }

    try {
        outRecord.region = fields[0];
        outRecord.itemType = fields[2];
        outRecord.salesChannel = fields[3];
        outRecord.orderId = std::stoll(fields[6]);
        outRecord.unitsSold = std::stoi(fields[8]);
        outRecord.unitPrice = std::stod(fields[9]);
        outRecord.totalRevenue = std::stod(fields[11]);
        outRecord.totalProfit = std::stod(fields[13]);
    } catch (const std::exception&) {
        return false;
    }

    return true;
}

size_t CSVLoader::loadToVector(const std::string& filePath,
                               std::vector<SalesRecord>& outRecords,
                               size_t maxRows) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return 0;
    }

    outRecords.clear();
    if (maxRows > 0) {
        outRecords.reserve(maxRows);
    }

    std::string line;
    // Skip header row.
    if (!std::getline(file, line)) {
        return 0;
    }

    size_t loaded = 0;
    SalesRecord rec;
    while (std::getline(file, line)) {
        if (maxRows > 0 && loaded >= maxRows) {
            break;
        }
        if (parseLine(line, rec)) {
            outRecords.push_back(rec);
            ++loaded;
        }
    }

    return loaded;
}

size_t CSVLoader::loadIntoStore(const std::string& filePath,
                                IDataStore& store,
                                size_t maxRows) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return 0;
    }

    std::string line;
    // Skip header row.
    if (!std::getline(file, line)) {
        return 0;
    }

    size_t loaded = 0;
    SalesRecord rec;
    while (std::getline(file, line)) {
        if (maxRows > 0 && loaded >= maxRows) {
            break;
        }
        if (parseLine(line, rec)) {
            store.insert(rec);
            ++loaded;
        }
    }

    return loaded;
}
