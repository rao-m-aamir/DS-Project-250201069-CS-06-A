#pragma once

#include "SalesRecord.h"

// Where the datasets are, relative to the project folder.
const string DATASET_CSV = "data/100000 Sales Records.csv";    // Full Kaggle dataset (100,000 rows).
const string SAMPLE_CSV = "data_scripts/sample_100_rows.csv";  // 100 rows for quick tests.

// Reads one CSV line into rec. Returns false if the line is broken.
bool parseLine(string line, SalesRecord& rec);

// Reads up to maxRows rows into the records array (it must have room for maxRows records).
// Returns how many rows were read (0 if the file could not be opened).
int loadCSV(string path, SalesRecord* records, int maxRows);
