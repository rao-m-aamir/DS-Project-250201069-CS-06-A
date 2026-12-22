#ifndef CSV_LOADER_H
#define CSV_LOADER_H

#include "DataStore.h"

// Reads one CSV line into rec. Returns false if the line is broken.
bool parseLine(string line, SalesRecord& rec);

// Reads up to maxRows rows (0 = all rows) into the records list.
// Returns how many rows were read (0 if the file could not be opened).
int loadCSV(string path, vector<SalesRecord>& records, int maxRows);

// Reads up to maxRows rows (0 = all rows) and inserts each one into the store.
// Returns how many rows were inserted.
int loadCSVIntoStore(string path, DataStore& store, int maxRows);

#endif
