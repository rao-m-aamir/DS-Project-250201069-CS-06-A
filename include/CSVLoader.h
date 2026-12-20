#ifndef CSV_LOADER_H
#define CSV_LOADER_H

#include "IDataStore.h"
#include <cstddef>
#include <string>
#include <vector>

class CSVLoader {
public:
    // Loads up to maxRows records from CSV into a vector buffer (0 = load all).
    // Returns number of valid records loaded, or 0 if file could not be opened.
    static size_t loadToVector(const std::string& filePath,
                               std::vector<SalesRecord>& outRecords,
                               size_t maxRows = 0);

    // Parses CSV and inserts up to maxRows records directly into a data store (0 = all).
    // Returns number of valid records inserted.
    static size_t loadIntoStore(const std::string& filePath,
                                IDataStore& store,
                                size_t maxRows = 0);

    // Parses a single CSV line into SalesRecord. Returns false if malformed.
    static bool parseLine(const std::string& line, SalesRecord& outRecord);
};

#endif // CSV_LOADER_H
