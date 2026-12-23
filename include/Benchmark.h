#pragma once

#include <string>
using namespace std;

// Current time in milliseconds. Subtract two values to get how long something took.
double getTimeMs();

// Runs all 3 stores for N = 10k, 25k, 50k, 100k, prints a table and saves it to outputPath.
// Returns false if the CSV could not be loaded.
bool runAllBenchmarks(string csvPath, string outputPath);
