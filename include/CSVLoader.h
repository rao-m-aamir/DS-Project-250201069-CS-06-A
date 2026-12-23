#pragma once

#include "SalesRecord.h"

// Reads one CSV line into rec. Returns false if the line is broken.
bool parseLine(string line, SalesRecord& rec);

// Reads up to maxRows rows into the records array (it must have room for maxRows records).
// Returns how many rows were read (0 if the file could not be opened).
int loadCSV(string path, SalesRecord* records, int maxRows);
