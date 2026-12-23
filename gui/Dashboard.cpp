// MarginPulse dashboard: a raylib window that shows the three data structures,
// lets you run searches on them, draws what they look like inside, and charts
// the benchmark results.
//
// raylib is "immediate mode": every frame we draw the whole screen again, and
// a function like button() both draws the button and tells us if it was clicked.

#include "Widgets.h"

#include "AVLTreeStore.h"
#include "Benchmark.h"
#include "CSVLoader.h"
#include "DynamicArrayStore.h"
#include "HashTableStore.h"

#include "rlgl.h"

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <thread>

const string SAMPLE_CSV = "data_scripts/sample_100_rows.csv";
const string RESULTS_CSV = "benchmarks/results.csv";

const float SIDEBAR_WIDTH = 240;
const float PAD = 20;        // Space between cards.
const float HEADER_HEIGHT = 92;

// ---------- The three data structures ----------

DynamicArrayStore* arrayStore = NULL;
AVLTreeStore* avlStore = NULL;
HashTableStore* hashStore = NULL;

string datasetPath = "";
int datasetRows = 0;
double insertMs[3] = {0, 0, 0};   // Time to insert every row, per structure.

const string STORE_NAMES[3] = {"Dynamic Array", "AVL Tree", "Hash Table"};
const Color STORE_COLORS[3] = {COL_ARRAY, COL_AVL, COL_HASH};
const string STORE_INFO[3] = {
    "Unsorted array that doubles when it is full",
    "Balanced tree sorted by (profit, order ID)",
    "Slots found by orderId % capacity, linear probing"
};

int storeSize(int s) {
    if (s == 0) return arrayStore->getSize();
    if (s == 1) return avlStore->getSize();
    return hashStore->getSize();
}

double storeMemoryMB(int s) {
    int bytes;
    if (s == 0) bytes = arrayStore->getMemoryBytes();
    else if (s == 1) bytes = avlStore->getMemoryBytes();
    else bytes = hashStore->getMemoryBytes();
    return bytes / (1024.0 * 1024.0);
}

SalesRecord* findById(int s, long long id) {
    if (s == 0) return arrayStore->findByOrderId(id);
    if (s == 1) return avlStore->findByOrderId(id);
    return hashStore->findByOrderId(id);
}

int findRange(int s, double minProfit, double maxProfit, SalesRecord* results) {
    if (s == 0) return arrayStore->findByProfitRange(minProfit, maxProfit, results);
    if (s == 1) return avlStore->findByProfitRange(minProfit, maxProfit, results);
    return hashStore->findByProfitRange(minProfit, maxProfit, results);
}

// ---------- Pages ----------

const int PAGE_OVERVIEW = 0;
const int PAGE_QUERIES = 1;
const int PAGE_STRUCTURES = 2;
const int PAGE_BENCHMARKS = 3;
const string PAGE_TITLES[4] = {"Overview", "Search & Edit", "Structures", "Benchmarks"};
const string PAGE_SUBTITLES[4] = {
    "The dataset and the three data structures that hold it",
    "Run the same operation on all three structures and compare the time",
    "What the AVL tree, hash table and dynamic array look like inside",
    "The 10,000-operation workload for N = 10k, 25k, 50k and 100k"
};
int page = PAGE_OVERVIEW;

// ---------- Toast (a short message in the corner) ----------

string toastText = "";
Color toastColor = COL_GOOD;
double toastTime = -100;

void showToast(string text, Color color) {
    toastText = text;
    toastColor = color;
    toastTime = GetTime();
}

void drawToast() {
    double age = GetTime() - toastTime;
    if (age > 4.0) {
        return;
    }
    float alpha = 1.0f;
    if (age > 3.5) {
        alpha = (float)((4.0 - age) / 0.5);
    }

    float width = textWidth(toastText, 16) + 56;
    float x = GetScreenWidth() - width - 24;
    float y = GetScreenHeight() - 68.0f;
    Rectangle r = {x, y, width, 48};
    DrawRectangleRounded({x + 2, y + 4, width, 48}, 0.3f, 8, Fade(BLACK, 0.3f * alpha));
    DrawRectangleRounded(r, 0.3f, 8, Fade(COL_CARD_LIGHT, alpha));
    DrawCircle((int)x + 22, (int)y + 24, 6, Fade(toastColor, alpha));
    drawText(toastText, x + 38, y + 15, 16, Fade(COL_TEXT, alpha));
}

// ---------- Loading a dataset ----------

TextBox pathBox;
string pendingLoad = "";     // A file waiting to be loaded.
int pendingFrames = 0;       // Frames the "Loading..." message has been on screen.

// Results table on the Search page (declared here because loading clears it).
SalesRecord* tableRows = NULL;
int tableCount = 0;
string tableTitle = "";
float tableScroll = 0;

void setTable(SalesRecord* rows, int count, string title) {
    delete[] tableRows;
    tableRows = rows;
    tableCount = count;
    tableTitle = title;
    tableScroll = 0;
}

// Timing card on the Search page.
bool hasTiming = false;
string timingTitle = "";
bool timingUsed[3];        // false = this structure does not support the operation.
double timingMs[3];
int timingRuns[3];
string timingResult[3];

void startTiming(string title) {
    hasTiming = true;
    timingTitle = title;
    for (int s = 0; s < 3; s++) {
        timingUsed[s] = false;
        timingMs[s] = 0;
        timingRuns[s] = 1;
        timingResult[s] = "";
    }
}

bool hashMapDirty = true;  // The hash table picture must be recalculated.

void loadDataset(string path) {
    SalesRecord* records = new SalesRecord[MAX_RECORDS];
    int count = loadCSV(path, records, MAX_RECORDS);
    if (count == 0) {
        delete[] records;
        showToast("Could not read any records from " + string(GetFileName(path.c_str())), COL_BAD);
        return;
    }

    delete arrayStore;
    delete avlStore;
    delete hashStore;
    arrayStore = new DynamicArrayStore();
    avlStore = new AVLTreeStore();
    hashStore = new HashTableStore();

    double start = getTimeMs();
    for (int i = 0; i < count; i++) arrayStore->insert(records[i]);
    insertMs[0] = getTimeMs() - start;

    start = getTimeMs();
    for (int i = 0; i < count; i++) avlStore->insert(records[i]);
    insertMs[1] = getTimeMs() - start;

    start = getTimeMs();
    for (int i = 0; i < count; i++) hashStore->insert(records[i]);
    insertMs[2] = getTimeMs() - start;

    delete[] records;

    datasetPath = path;
    datasetRows = count;
    setTable(NULL, 0, "");
    hasTiming = false;
    hashMapDirty = true;
    showToast("Loaded " + withCommas(count) + " records into all 3 structures", COL_GOOD);
}

// Loading 100,000 rows takes about a second, so we first draw a
// "Loading..." message and load on a later frame.
void requestLoad(string path) {
    if (path == "") {
        showToast("Type the path of a CSV file first", COL_BAD);
        return;
    }
    pendingLoad = path;
    pendingFrames = 0;
}

void drawSpinner(float x, float y, float radius) {
    float angle = (float)(GetTime() * 300.0);
    DrawRing({x, y}, radius - 3, radius, angle, angle + 270, 32, COL_ACCENT);
}

void drawLoadingOverlay() {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.55f));
    float w = 420, h = 110;
    float x = (GetScreenWidth() - w) / 2;
    float y = (GetScreenHeight() - h) / 2;
    drawCard({x, y, w, h});
    drawSpinner(x + 48, y + h / 2, 18);
    drawText("Loading dataset...", x + 84, y + 30, 20, COL_TEXT, true);
    drawText(fitText(GetFileName(pendingLoad.c_str()), 14, w - 110), x + 84, y + 60, 14, COL_MUTED);
}

// ---------- Benchmark results file ----------

struct BenchRow {
    int store;          // 0 = array, 1 = AVL, 2 = hash
    int n;
    double values[6];   // load, lookup, range, update, delete (ms) and memory (MB)
};

const int MAX_BENCH_ROWS = 60;
BenchRow benchRows[MAX_BENCH_ROWS];
int benchCount = 0;
int benchSizes[10];     // The different N values, smallest first.
int sizeCount = 0;

const string METRIC_TITLES[6] = {
    "Bulk load", "4,000 lookups by ID", "2,000 profit-range queries",
    "2,000 profit updates", "2,000 delete + re-insert", "Memory used"
};

void loadBenchmarkCsv() {
    benchCount = 0;
    sizeCount = 0;

    ifstream file(RESULTS_CSV);
    if (!file.is_open()) {
        return;
    }

    string line;
    getline(file, line); // Skip the header row.
    while (getline(file, line) && benchCount < MAX_BENCH_ROWS) {
        string fields[8];
        int count = 0;
        stringstream ss(line);
        string field;
        while (count < 8 && getline(ss, field, ',')) {
            fields[count] = field;
            count++;
        }
        if (count < 8) {
            continue;
        }

        BenchRow row;
        if (fields[0] == "DynamicArray") row.store = 0;
        else if (fields[0] == "AVLTree") row.store = 1;
        else if (fields[0] == "HashTable") row.store = 2;
        else continue;

        try {
            row.n = stoi(fields[1]);
            for (int i = 0; i < 6; i++) {
                row.values[i] = stod(fields[2 + i]);
            }
        } catch (...) {
            continue;
        }
        benchRows[benchCount] = row;
        benchCount++;

        // Remember each new N, kept in increasing order (insertion sort step).
        bool known = false;
        for (int i = 0; i < sizeCount; i++) {
            if (benchSizes[i] == row.n) known = true;
        }
        if (!known && sizeCount < 10) {
            int i = sizeCount - 1;
            while (i >= 0 && benchSizes[i] > row.n) {
                benchSizes[i + 1] = benchSizes[i];
                i--;
            }
            benchSizes[i + 1] = row.n;
            sizeCount++;
        }
    }
}

// Returns the value for one store at one N, or -1 if it is not in the file.
double benchValue(int store, int n, int metric) {
    for (int i = 0; i < benchCount; i++) {
        if (benchRows[i].store == store && benchRows[i].n == n) {
            return benchRows[i].values[metric];
        }
    }
    return -1;
}

// ---------- Running the benchmark in the background ----------
// The benchmark takes minutes. Running it on a second thread keeps the window
// responsive. atomic<bool> is a bool that two threads can safely share.

atomic<bool> benchmarkRunning(false);
atomic<bool> benchmarkDone(false);
atomic<bool> benchmarkOk(false);
double benchmarkStartTime = 0;
TextBox benchPathBox;

void benchmarkWorker(string csvPath) {
    benchmarkOk = runAllBenchmarks(csvPath, RESULTS_CSV);
    benchmarkDone = true;
}

int countLines(string path) {
    ifstream file(path);
    int count = 0;
    string line;
    while (getline(file, line)) {
        count++;
    }
    return count;
}

void startBenchmark(string path) {
    if (benchmarkRunning) {
        return;
    }
    // The benchmark starts at N = 10,000. A smaller file would replace the
    // results file with an empty one, so we check first.
    if (countLines(path) < 10001) {
        showToast("The benchmark needs a CSV with at least 10,000 rows", COL_BAD);
        return;
    }
    benchmarkRunning = true;
    benchmarkDone = false;
    benchmarkStartTime = GetTime();
    thread worker(benchmarkWorker, path);
    worker.detach(); // Let it run on its own; benchmarkDone tells us when it ends.
}

void checkBenchmarkFinished() {
    if (!benchmarkDone) {
        return;
    }
    benchmarkDone = false;
    benchmarkRunning = false;
    if (benchmarkOk) {
        loadBenchmarkCsv();
        showToast("Benchmark finished. Charts updated.", COL_GOOD);
    } else {
        showToast("Benchmark failed: could not read the CSV", COL_BAD);
    }
}

// ---------- Sidebar ----------

void drawNavIcon(int p, float x, float y, Color c) {
    if (p == PAGE_OVERVIEW) {
        DrawRectangleRounded({x, y, 7, 7}, 0.3f, 4, c);
        DrawRectangleRounded({x + 9, y, 7, 7}, 0.3f, 4, c);
        DrawRectangleRounded({x, y + 9, 7, 7}, 0.3f, 4, c);
        DrawRectangleRounded({x + 9, y + 9, 7, 7}, 0.3f, 4, c);
    } else if (p == PAGE_QUERIES) {
        DrawRing({x + 7, y + 7}, 4.5f, 6.5f, 0, 360, 24, c);
        DrawLineEx({x + 11, y + 11}, {x + 16, y + 16}, 2.5f, c);
    } else if (p == PAGE_STRUCTURES) {
        DrawLineEx({x + 8, y + 3}, {x + 3, y + 13}, 1.5f, c);
        DrawLineEx({x + 8, y + 3}, {x + 13, y + 13}, 1.5f, c);
        DrawCircleV({x + 8, y + 3}, 3, c);
        DrawCircleV({x + 3, y + 13}, 3, c);
        DrawCircleV({x + 13, y + 13}, 3, c);
    } else {
        DrawRectangle((int)x, (int)y + 8, 4, 8, c);
        DrawRectangle((int)x + 6, (int)y + 2, 4, 14, c);
        DrawRectangle((int)x + 12, (int)y + 5, 4, 11, c);
    }
}

void drawSidebar() {
    float h = (float)GetScreenHeight();
    DrawRectangle(0, 0, (int)SIDEBAR_WIDTH, (int)h, COL_SIDEBAR);
    DrawRectangle((int)SIDEBAR_WIDTH - 1, 0, 1, (int)h, COL_BORDER);

    // Logo.
    DrawRectangleRounded({20, 24, 40, 40}, 0.3f, 8, COL_ACCENT);
    drawTextCentered("MP", {20, 24, 40, 40}, 16, WHITE, true);
    drawText("MarginPulse", 72, 24, 20, COL_TEXT, true);
    drawText("Data structures dashboard", 72, 48, 14, COL_MUTED);

    // Navigation buttons.
    for (int p = 0; p < 4; p++) {
        Rectangle r = {12, 100 + p * 48.0f, SIDEBAR_WIDTH - 24, 40};
        bool active = (p == page);
        bool hovered = isHovered(r);

        if (active) {
            DrawRectangleRounded(r, 0.25f, 8, COL_CARD);
            DrawRectangleRounded({r.x, r.y + 8, 4, 24}, 1.0f, 4, COL_ACCENT);
        } else if (hovered) {
            DrawRectangleRounded(r, 0.25f, 8, Fade(COL_CARD, 0.5f));
        }

        Color c = COL_MUTED;
        if (active) c = COL_TEXT;
        drawNavIcon(p, r.x + 18, r.y + 12, c);
        drawText(PAGE_TITLES[p], r.x + 48, r.y + 10, 16, c, active);

        if (hovered) {
            setHandCursor();
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                page = p;
            }
        }
    }

    // Legend: one color per data structure.
    float y = h - 190;
    drawText("STRUCTURES", 24, y, 14, COL_MUTED, true);
    for (int s = 0; s < 3; s++) {
        DrawCircle(30, (int)(y + 36 + s * 26), 5, STORE_COLORS[s]);
        drawText(STORE_NAMES[s], 44, y + 27 + s * 26, 16, COL_TEXT);
    }

    DrawRectangle(20, (int)h - 76, (int)SIDEBAR_WIDTH - 40, 1, COL_BORDER);
    drawText("Muhammad Aamir Saifi", 24, h - 62, 14, COL_TEXT, true);
    drawText("250201069  |  CS-06-A", 24, h - 42, 14, COL_MUTED);
}

void drawHeader() {
    float x = SIDEBAR_WIDTH + PAD + 4;
    drawText(PAGE_TITLES[page], x, 22, 26, COL_TEXT, true);
    drawText(PAGE_SUBTITLES[page], x, 56, 16, COL_MUTED);

    // Dataset chip in the top-right corner.
    string chip = withCommas(datasetRows) + " records  |  " + string(GetFileName(datasetPath.c_str()));
    chip = fitText(chip, 14, 380);
    float w = textWidth(chip, 14) + 40;
    Rectangle r = {GetScreenWidth() - PAD - w, 30, w, 32};
    drawPill(r, COL_CARD);
    DrawCircle((int)r.x + 16, (int)r.y + 16, 4, COL_GOOD);
    drawText(chip, r.x + 28, r.y + 8, 14, COL_TEXT);
}

Rectangle contentArea() {
    float x = SIDEBAR_WIDTH + PAD;
    float y = HEADER_HEIGHT;
    float w = GetScreenWidth() - x - PAD;
    float h = GetScreenHeight() - y - PAD;
    return {x, y, w, h};
}

// ---------- Horizontal bars (one per structure) ----------

// Draws 3 bars. values[s] < 0 means "not used". Smaller is better.
void drawStoreBars(float x, float y, float width, double values[3], string texts[3]) {
    double maxValue = 0;
    int best = -1;
    for (int s = 0; s < 3; s++) {
        if (values[s] < 0) continue;
        if (values[s] > maxValue) maxValue = values[s];
        if (best == -1 || values[s] < values[best]) best = s;
    }

    float labelWidth = 112;
    float valueWidth = 96;
    float barWidth = width - labelWidth - valueWidth;
    for (int s = 0; s < 3; s++) {
        float rowY = y + s * 34;
        drawText(STORE_NAMES[s], x, rowY + 2, 14, COL_MUTED);

        Rectangle track = {x + labelWidth, rowY + 5, barWidth, 12};
        DrawRectangleRounded(track, 1.0f, 8, COL_BG);
        if (values[s] >= 0 && maxValue > 0) {
            float fill = (float)(barWidth * values[s] / maxValue);
            if (fill < 6) fill = 6;
            DrawRectangleRounded({track.x, track.y, fill, track.height}, 1.0f, 8, STORE_COLORS[s]);
        }
        drawTextRight(texts[s], x + width, rowY + 1, 16, COL_TEXT, s == best);
    }
}

// ---------- Overview page ----------

void drawOverview(Rectangle area) {
    // Row 1: dataset card.
    Rectangle card = {area.x, area.y, area.width, 124};
    drawCard(card);
    drawText("DATASET", card.x + 24, card.y + 20, 14, COL_MUTED, true);
    drawText(withCommas(datasetRows) + " records", card.x + 24, card.y + 40, 36, COL_TEXT, true);
    drawText(fitText(datasetPath, 14, card.width * 0.4f), card.x + 24, card.y + 88, 14, COL_MUTED);

    float right = card.x + card.width - 24;
    float boxWidth = card.width * 0.42f;
    if (boxWidth > 560) boxWidth = 560;
    Rectangle loadButton = {right - 100, card.y + 24, 100, 40};
    Rectangle box = {loadButton.x - 12 - boxWidth, card.y + 24, boxWidth, 40};
    bool enter = textBox(box, pathBox, "Path to a sales CSV file", false);
    if (button(loadButton, "Load", COL_ACCENT) || enter) {
        requestLoad(pathBox.text);
    }
    drawText("Or drag and drop a CSV file onto this window.", box.x + 2, card.y + 80, 14, COL_MUTED);
    if (button({right - 148, card.y + 74, 148, 32}, "Load 100-row sample", COL_CARD_LIGHT)) {
        pathBox.text = SAMPLE_CSV;
        requestLoad(SAMPLE_CSV);
    }

    // Row 2: one card per data structure.
    float y = card.y + card.height + PAD;
    float cardWidth = (area.width - 2 * PAD) / 3;
    for (int s = 0; s < 3; s++) {
        Rectangle c = {area.x + s * (cardWidth + PAD), y, cardWidth, 200};
        drawCard(c);
        DrawRectangleRounded({c.x + 16, c.y, c.width - 32, 4}, 1.0f, 4, STORE_COLORS[s]);

        DrawCircle((int)c.x + 34, (int)c.y + 36, 11, Fade(STORE_COLORS[s], 0.25f));
        DrawCircle((int)c.x + 34, (int)c.y + 36, 5, STORE_COLORS[s]);
        drawText(STORE_NAMES[s], c.x + 54, c.y + 24, 20, COL_TEXT, true);
        drawText(fitText(STORE_INFO[s], 14, c.width - 48), c.x + 24, c.y + 58, 14, COL_MUTED);

        string labels[3] = {"RECORDS", "MEMORY", "INSERT ALL"};
        string values[3] = {withCommas(storeSize(s)), toFixed(storeMemoryMB(s), 2) + " MB", formatTime(insertMs[s])};
        float colWidth = (c.width - 48) / 3;
        for (int i = 0; i < 3; i++) {
            drawText(labels[i], c.x + 24 + i * colWidth, c.y + 92, 14, COL_MUTED, true);
            drawText(fitText(values[i], 20, colWidth - 8), c.x + 24 + i * colWidth, c.y + 112, 20, COL_TEXT, true);
        }

        DrawRectangle((int)c.x + 24, (int)c.y + 150, (int)c.width - 48, 1, COL_BORDER);
        string detail;
        if (s == 0) {
            int cap = arrayStore->getCapacity();
            detail = "Capacity " + withCommas(cap) + " slots, " + toFixed(100.0 * arrayStore->getSize() / cap, 0) + "% used";
        } else if (s == 1) {
            int minHeight = (int)ceil(log2(avlStore->getSize() + 1.0));
            detail = "Height " + to_string(avlStore->getTreeHeight()) + " (smallest possible: " + to_string(minHeight) + ")";
        } else {
            detail = "Capacity " + withCommas(hashStore->getCapacity()) + ", " +
                     toFixed(hashStore->getLoadFactor() * 100, 0) + "% full, " +
                     withCommas(hashStore->getTombstones()) + " tombstones";
        }
        drawText(fitText(detail, 14, c.width - 48), c.x + 24, c.y + 166, 14, COL_MUTED);
    }

    // Row 3, left: complexity table.
    float rowY = y + 200 + PAD;
    float rowHeight = area.y + area.height - rowY;
    float leftWidth = area.width * 0.56f;
    Rectangle table = {area.x, rowY, leftWidth, rowHeight};
    drawCard(table);
    drawText("Time complexity", table.x + 24, table.y + 20, 20, COL_TEXT, true);
    drawText("Green = the best of the three for that operation", table.x + 24, table.y + 48, 14, COL_MUTED);

    const string ops[6] = {"Insert", "Find by order ID", "Profit range", "Update profit", "Delete", "Top-K by profit"};
    const string cells[6][3] = {
        {"O(1)*", "O(log N)", "O(1) avg"},
        {"O(N)", "O(N)", "O(1) avg"},
        {"O(N)", "O(log N + k)", "O(N)"},
        {"O(N)", "O(N)", "O(1) avg"},
        {"O(N)", "O(N)", "O(1) avg"},
        {"-", "O(log N + K)", "-"}
    };
    const bool best[6][3] = {
        {true, false, true}, {false, false, true}, {false, true, false},
        {false, false, true}, {false, false, true}, {false, true, false}
    };

    float tx = table.x + 24;
    float tw = table.width - 48;
    float firstCol = tw * 0.31f;
    float col = (tw - firstCol) / 3;
    float headY = table.y + 82;
    drawText("OPERATION", tx, headY, 14, COL_MUTED, true);
    for (int s = 0; s < 3; s++) {
        drawText(STORE_NAMES[s], tx + firstCol + s * col, headY, 14, STORE_COLORS[s], true);
    }
    float line = (table.y + table.height - 44 - (headY + 28)) / 6;
    if (line > 38) line = 38;
    for (int r = 0; r < 6; r++) {
        float cy = headY + 28 + r * line;
        DrawRectangle((int)tx, (int)cy, (int)tw, 1, COL_BORDER);
        drawText(ops[r], tx, cy + (line - 16) / 2, 16, COL_TEXT);
        for (int s = 0; s < 3; s++) {
            float cx = tx + firstCol + s * col;
            if (best[r][s]) {
                float w = textWidth(cells[r][s], 16, true) + 20;
                drawPill({cx - 10, cy + (line - 26) / 2, w, 26}, Fade(COL_GOOD, 0.15f));
                drawText(cells[r][s], cx, cy + (line - 16) / 2, 16, COL_GOOD, true);
            } else {
                drawText(cells[r][s], cx, cy + (line - 16) / 2, 16, COL_MUTED);
            }
        }
    }
    drawText(fitText("* amortized: sometimes the array must grow.  AVL find/update/delete are O(N) because the tree is sorted by profit, not ID.", 14, tw),
             tx, table.y + table.height - 32, 14, COL_MUTED);

    // Row 3, right: memory and insert-time bars.
    Rectangle bars = {area.x + leftWidth + PAD, rowY, area.width - leftWidth - PAD, rowHeight};
    drawCard(bars);
    double memory[3];
    double insert[3];
    string memoryText[3];
    string insertText[3];
    for (int s = 0; s < 3; s++) {
        memory[s] = storeMemoryMB(s);
        insert[s] = insertMs[s];
        memoryText[s] = toFixed(memory[s], 2) + " MB";
        insertText[s] = formatTime(insert[s]);
    }
    float bx = bars.x + 24;
    float bw = bars.width - 48;
    drawText("Memory used", bx, bars.y + 20, 20, COL_TEXT, true);
    drawText("Hash table keeps empty slots so it stays under 70% full", bx, bars.y + 48, 14, COL_MUTED);
    drawStoreBars(bx, bars.y + 80, bw, memory, memoryText);

    float half = bars.y + bars.height / 2 + 14;
    if (half < bars.y + 190) half = bars.y + 190;
    drawText("Time to insert all records", bx, half, 20, COL_TEXT, true);
    drawText("Measured when the dataset was loaded", bx, half + 28, 14, COL_MUTED);
    drawStoreBars(bx, half + 60, bw, insert, insertText);
}

// ---------- Search & Edit page ----------

TextBox idBox, profitBox, minBox, maxBox, kBox;

bool readNumber(TextBox& box, double& value) {
    try {
        value = stod(box.text);
    } catch (...) {
        return false;
    }
    return true;
}

bool readOrderId(long long& id) {
    try {
        id = stoll(idBox.text);
    } catch (...) {
        showToast("Type an Order ID first", COL_BAD);
        return false;
    }
    return true;
}

void findOrder() {
    long long id;
    if (!readOrderId(id)) return;

    startTiming("Find order " + to_string(id));
    for (int s = 0; s < 3; s++) {
        // One search can be faster than the timer can measure, so we repeat it
        // (in groups of 10) for at least 5 ms and take the average.
        bool found = false;
        int runs = 0;
        double start = getTimeMs();
        double elapsed = 0;
        while (elapsed < 5.0 && runs < 10000) {
            for (int i = 0; i < 10; i++) {
                found = (findById(s, id) != NULL);
            }
            runs += 10;
            elapsed = getTimeMs() - start;
        }
        timingUsed[s] = true;
        timingMs[s] = elapsed / runs;
        timingRuns[s] = runs;
        if (found) timingResult[s] = "found";
        else timingResult[s] = "not found";
    }

    SalesRecord* rec = hashStore->findByOrderId(id);
    if (rec != NULL) {
        SalesRecord* rows = new SalesRecord[1];
        rows[0] = *rec;
        setTable(rows, 1, "Order " + to_string(id));
    } else {
        setTable(NULL, 0, "Order " + to_string(id) + " was not found");
    }
}

void updateOrder() {
    long long id;
    if (!readOrderId(id)) return;
    double newProfit;
    if (!readNumber(profitBox, newProfit)) {
        showToast("Type the new profit first", COL_BAD);
        return;
    }

    // Changing data can only be done once, so each structure is timed once.
    startTiming("Update order " + to_string(id) + " to " + formatMoney(newProfit));
    for (int s = 0; s < 3; s++) {
        double start = getTimeMs();
        bool ok;
        if (s == 0) ok = arrayStore->updateProfit(id, newProfit);
        else if (s == 1) ok = avlStore->updateProfit(id, newProfit);
        else ok = hashStore->updateProfit(id, newProfit);
        timingMs[s] = getTimeMs() - start;
        timingUsed[s] = true;
        if (ok) timingResult[s] = "updated";
        else timingResult[s] = "not found";
    }

    hashMapDirty = true;
    SalesRecord* rec = hashStore->findByOrderId(id);
    if (rec != NULL) {
        SalesRecord* rows = new SalesRecord[1];
        rows[0] = *rec;
        setTable(rows, 1, "Order " + to_string(id) + " after the update");
        showToast("Profit updated in all 3 structures", COL_GOOD);
    } else {
        setTable(NULL, 0, "Order " + to_string(id) + " was not found");
    }
}

void deleteOrder() {
    long long id;
    if (!readOrderId(id)) return;

    startTiming("Delete order " + to_string(id));
    bool any = false;
    for (int s = 0; s < 3; s++) {
        double start = getTimeMs();
        bool ok;
        if (s == 0) ok = arrayStore->removeByOrderId(id);
        else if (s == 1) ok = avlStore->removeByOrderId(id);
        else ok = hashStore->removeByOrderId(id);
        timingMs[s] = getTimeMs() - start;
        timingUsed[s] = true;
        if (ok) {
            timingResult[s] = "deleted";
            any = true;
        } else {
            timingResult[s] = "not found";
        }
    }

    hashMapDirty = true;
    if (any) {
        setTable(NULL, 0, "Order " + to_string(id) + " was deleted");
        showToast("Order deleted from all 3 structures", COL_GOOD);
    } else {
        setTable(NULL, 0, "Order " + to_string(id) + " was not found");
    }
}

void rangeQuery() {
    double minProfit, maxProfit;
    if (!readNumber(minBox, minProfit) || !readNumber(maxBox, maxProfit)) {
        showToast("Type a minimum and a maximum profit", COL_BAD);
        return;
    }
    if (minProfit > maxProfit) {
        showToast("The minimum must not be bigger than the maximum", COL_BAD);
        return;
    }

    // Room for every record, in case they all match. The array never merges
    // duplicate IDs, so it always holds the most records of the three.
    SalesRecord* results = new SalesRecord[arrayStore->getSize() + 1];

    startTiming("Profit between " + formatMoney(minProfit) + " and " + formatMoney(maxProfit));
    int avlCount = 0;
    // AVL goes last, so its results (sorted by profit) are the ones left in the array.
    int order[3] = {0, 2, 1};
    for (int k = 0; k < 3; k++) {
        int s = order[k];
        int count = 0;
        int runs = 0;
        double start = getTimeMs();
        double elapsed = 0;
        while (elapsed < 5.0 && runs < 1000) {
            count = findRange(s, minProfit, maxProfit, results);
            runs++;
            elapsed = getTimeMs() - start;
        }
        timingUsed[s] = true;
        timingMs[s] = elapsed / runs;
        timingRuns[s] = runs;
        timingResult[s] = withCommas(count) + " matches";
        if (s == 1) avlCount = count;
    }

    setTable(results, avlCount, withCommas(avlCount) + " orders with profit from " +
             formatMoney(minProfit) + " to " + formatMoney(maxProfit) + ", sorted by profit");
}

void topKQuery() {
    double value;
    if (!readNumber(kBox, value) || value < 1) {
        showToast("Type how many orders to show (K)", COL_BAD);
        return;
    }
    int k = (int)value;
    if (k > avlStore->getSize()) {
        k = avlStore->getSize();
    }

    SalesRecord* results = new SalesRecord[k + 1];
    startTiming("Top " + withCommas(k) + " orders by profit");

    int count = 0;
    int runs = 0;
    double start = getTimeMs();
    double elapsed = 0;
    while (elapsed < 5.0 && runs < 1000) {
        count = avlStore->getTopK(k, results);
        runs++;
        elapsed = getTimeMs() - start;
    }
    timingUsed[1] = true;
    timingMs[1] = elapsed / runs;
    timingRuns[1] = runs;
    timingResult[1] = withCommas(count) + " orders";
    timingResult[0] = "would need to sort all records first";
    timingResult[2] = "would need to sort all records first";

    setTable(results, count, "Top " + withCommas(count) + " orders by profit, highest first");
}

// Columns of the results table.
const string COLUMN_NAMES[8] = {"Order ID", "Region", "Item", "Channel", "Units", "Unit price", "Revenue", "Profit"};
const float COLUMN_WIDTHS[8] = {0.12f, 0.22f, 0.13f, 0.09f, 0.08f, 0.11f, 0.12f, 0.13f};
const bool COLUMN_RIGHT[8] = {false, false, false, false, true, true, true, true};

string cellText(SalesRecord& r, int column) {
    switch (column) {
        case 0: return to_string(r.orderId);
        case 1: return r.region;
        case 2: return r.itemType;
        case 3: return r.salesChannel;
        case 4: return withCommas(r.unitsSold);
        case 5: return formatMoney(r.unitPrice);
        case 6: return formatMoney(r.totalRevenue);
        default: return formatMoney(r.totalProfit);
    }
}

void drawResultsTable(Rectangle r) {
    drawCard(r);
    drawText("Records", r.x + 20, r.y + 18, 20, COL_TEXT, true);
    if (tableTitle != "") {
        drawText(fitText(tableTitle, 14, r.width - 40), r.x + 20, r.y + 46, 14, COL_MUTED);
    }

    float x = r.x + 20;
    float width = r.width - 40;
    float headerY = r.y + 78;
    const float ROW = 32;

    // Column headers.
    float cx = x;
    for (int c = 0; c < 8; c++) {
        float cw = width * COLUMN_WIDTHS[c];
        if (COLUMN_RIGHT[c]) drawTextRight(COLUMN_NAMES[c], cx + cw - 10, headerY, 14, COL_MUTED, true);
        else drawText(COLUMN_NAMES[c], cx, headerY, 14, COL_MUTED, true);
        cx += cw;
    }
    DrawRectangle((int)x, (int)headerY + 26, (int)width, 1, COL_BORDER);

    Rectangle rowsArea = {x, headerY + 30, width, r.y + r.height - 12 - (headerY + 30)};
    if (tableCount == 0) {
        string message = "Run a search above to see records here.";
        if (tableTitle != "") message = "No records to show.";
        drawTextCentered(message, rowsArea, 16, COL_MUTED);
        return;
    }

    // Scrolling with the mouse wheel.
    float maxScroll = tableCount * ROW - rowsArea.height;
    if (maxScroll < 0) maxScroll = 0;
    if (isHovered(rowsArea)) {
        tableScroll -= GetMouseWheelMove() * ROW * 3;
    }
    if (tableScroll < 0) tableScroll = 0;
    if (tableScroll > maxScroll) tableScroll = maxScroll;

    // Only the rows that are on screen are drawn, so 100,000 rows are no problem.
    BeginScissorMode((int)rowsArea.x, (int)rowsArea.y, (int)rowsArea.width, (int)rowsArea.height);
    int first = (int)(tableScroll / ROW);
    int last = first + (int)(rowsArea.height / ROW) + 2;
    if (last > tableCount) last = tableCount;
    for (int i = first; i < last; i++) {
        float y = rowsArea.y + i * ROW - tableScroll;
        Rectangle rowRect = {x - 8, y, width + 16, ROW};

        if (i % 2 == 1) DrawRectangleRec(rowRect, Fade(COL_BG, 0.35f));
        if (isHovered(rowRect) && isHovered(rowsArea)) {
            DrawRectangleRounded(rowRect, 0.3f, 6, COL_CARD_LIGHT);
            showTooltip("Click to copy the Order ID\ninto the search box");
            setHandCursor();
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                idBox.text = to_string(tableRows[i].orderId);
                showToast("Order ID " + idBox.text + " copied to the search box", COL_GOOD);
            }
        }

        cx = x;
        for (int c = 0; c < 8; c++) {
            float cw = width * COLUMN_WIDTHS[c];
            string text = fitText(cellText(tableRows[i], c), 14, cw - 14);
            Color color = COL_TEXT;
            if (c == 7) color = COL_GOOD;
            if (COLUMN_RIGHT[c]) drawTextRight(text, cx + cw - 10, y + 8, 14, color, c == 7);
            else drawText(text, cx, y + 8, 14, color);
            cx += cw;
        }
    }
    EndScissorMode();

    // Scrollbar.
    if (maxScroll > 0) {
        float barHeight = rowsArea.height * rowsArea.height / (tableCount * ROW);
        if (barHeight < 30) barHeight = 30;
        float barY = rowsArea.y + (rowsArea.height - barHeight) * (tableScroll / maxScroll);
        DrawRectangleRounded({r.x + r.width - 10, barY, 4, barHeight}, 1.0f, 4, COL_BORDER);
    }
}

void drawTimingCard(Rectangle r) {
    drawCard(r);
    drawText("Time taken", r.x + 20, r.y + 18, 20, COL_TEXT, true);
    if (!hasTiming) {
        drawText("Run an operation above to compare", r.x + 20, r.y + 46, 14, COL_MUTED);
        drawText("the three structures.", r.x + 20, r.y + 64, 14, COL_MUTED);
        return;
    }
    drawText(fitText(timingTitle, 14, r.width - 40), r.x + 20, r.y + 46, 14, COL_MUTED);

    int fastest = -1;
    int slowest = -1;
    double maxMs = 0;
    for (int s = 0; s < 3; s++) {
        if (!timingUsed[s]) continue;
        if (fastest == -1 || timingMs[s] < timingMs[fastest]) fastest = s;
        if (slowest == -1 || timingMs[s] > timingMs[slowest]) slowest = s;
        if (timingMs[s] > maxMs) maxMs = timingMs[s];
    }

    float x = r.x + 20;
    float w = r.width - 40;
    float y = r.y + 84;
    for (int s = 0; s < 3; s++) {
        DrawCircle((int)x + 5, (int)y + 10, 5, STORE_COLORS[s]);
        drawText(STORE_NAMES[s], x + 18, y, 16, COL_TEXT, true);
        if (s == fastest && slowest != fastest) {
            float nameEnd = x + 18 + textWidth(STORE_NAMES[s], 16, true) + 10;
            drawPill({nameEnd, y + 1, 64, 20}, Fade(COL_GOOD, 0.18f));
            drawTextCentered("FASTEST", {nameEnd, y + 1, 64, 20}, 14, COL_GOOD, true);
        }

        Rectangle track = {x, y + 28, w, 10};
        DrawRectangleRounded(track, 1.0f, 8, COL_BG);
        if (timingUsed[s]) {
            drawTextRight(formatTime(timingMs[s]), x + w, y, 16, COL_TEXT, true);
            float fill = 6;
            if (maxMs > 0) fill = (float)(w * timingMs[s] / maxMs);
            if (fill < 6) fill = 6;
            DrawRectangleRounded({x, y + 28, fill, 10}, 1.0f, 8, STORE_COLORS[s]);
        } else {
            drawTextRight("n/a", x + w, y, 16, COL_MUTED);
        }

        string note = timingResult[s];
        if (timingUsed[s] && timingRuns[s] > 1) {
            note += "  |  average of " + withCommas(timingRuns[s]) + " runs";
        }
        drawText(fitText(note, 14, w), x, y + 46, 14, COL_MUTED);
        y += 82;
    }

    if (fastest != -1 && slowest != fastest && timingMs[fastest] > 0) {
        double times = timingMs[slowest] / timingMs[fastest];
        string summary = STORE_NAMES[fastest] + " was " + withCommas((long long)(times + 0.5)) + "x faster than " + STORE_NAMES[slowest];
        if (times < 10) {
            summary = STORE_NAMES[fastest] + " was " + toFixed(times, 1) + "x faster than " + STORE_NAMES[slowest];
        }
        Rectangle box = {x, y + 4, w, 40};
        DrawRectangleRounded(box, 0.3f, 8, Fade(COL_ACCENT, 0.15f));
        drawTextCentered(fitText(summary, 14, w - 20), box, 14, COL_TEXT, true);
    }
}

void drawQueries(Rectangle area) {
    float cardHeight = 164;
    float w1 = area.width * 0.40f;
    float w2 = area.width * 0.32f;
    float w3 = area.width - w1 - w2 - 2 * PAD;

    // Card 1: order ID actions.
    Rectangle c1 = {area.x, area.y, w1, cardHeight};
    drawCard(c1);
    drawText("Find, update or delete one order", c1.x + 20, c1.y + 18, 16, COL_TEXT, true);
    float bw = 96;
    float boxW = c1.width - 40 - 2 * bw - 20;
    bool enter = textBox({c1.x + 20, c1.y + 54, boxW, 40}, idBox, "Order ID, e.g. 686800706", true);
    if (button({c1.x + 30 + boxW, c1.y + 54, bw, 40}, "Find", COL_ACCENT) || enter) findOrder();
    if (button({c1.x + 40 + boxW + bw, c1.y + 54, bw, 40}, "Delete", COL_BAD)) deleteOrder();
    bool enter2 = textBox({c1.x + 20, c1.y + 106, boxW, 40}, profitBox, "New profit, e.g. 125000", true);
    if (button({c1.x + 30 + boxW, c1.y + 106, 2 * bw + 10, 40}, "Update profit", COL_CARD_LIGHT) || enter2) updateOrder();

    // Card 2: profit range.
    Rectangle c2 = {c1.x + w1 + PAD, area.y, w2, cardHeight};
    drawCard(c2);
    drawText("Orders in a profit range", c2.x + 20, c2.y + 18, 16, COL_TEXT, true);
    float half = (c2.width - 50) / 2;
    bool e1 = textBox({c2.x + 20, c2.y + 54, half, 40}, minBox, "Min profit", true);
    bool e2 = textBox({c2.x + 30 + half, c2.y + 54, half, 40}, maxBox, "Max profit", true);
    if (button({c2.x + 20, c2.y + 106, c2.width - 40, 40}, "Search range", COL_ACCENT) || e1 || e2) rangeQuery();

    // Card 3: top K.
    Rectangle c3 = {c2.x + w2 + PAD, area.y, w3, cardHeight};
    drawCard(c3);
    drawText("Highest-profit orders", c3.x + 20, c3.y + 18, 16, COL_TEXT, true);
    drawTextRight("AVL only", c3.x + c3.width - 20, c3.y + 20, 14, COL_AVL, true);
    bool e3 = textBox({c3.x + 20, c3.y + 54, c3.width - 40, 40}, kBox, "How many (K), e.g. 10", true);
    if (button({c3.x + 20, c3.y + 106, c3.width - 40, 40}, "Show top K", COL_AVL) || e3) topKQuery();

    // Row 2: results and timing.
    float y = area.y + cardHeight + PAD;
    float h = area.y + area.height - y;
    float timingWidth = 380;
    drawResultsTable({area.x, y, area.width - timingWidth - PAD, h});
    drawTimingCard({area.x + area.width - timingWidth, y, timingWidth, h});
}

// ---------- Structures page ----------

int nodeHeight(AVLNode* node) {
    if (node == NULL) return 0;
    return node->height;
}

// Draws one node and (up to maxDepth) everything below it.
void drawTreeNode(AVLNode* node, float x, float y, float gap, int depth, int maxDepth,
                  float levelHeight, float radius) {
    if (node == NULL) {
        return;
    }

    if (depth < maxDepth) {
        float childY = y + levelHeight;
        if (node->left != NULL) {
            DrawLineEx({x, y}, {x - gap, childY}, 2, COL_BORDER);
            drawTreeNode(node->left, x - gap, childY, gap / 2, depth + 1, maxDepth, levelHeight, radius);
        }
        if (node->right != NULL) {
            DrawLineEx({x, y}, {x + gap, childY}, 2, COL_BORDER);
            drawTreeNode(node->right, x + gap, childY, gap / 2, depth + 1, maxDepth, levelHeight, radius);
        }
    } else if (node->left != NULL || node->right != NULL) {
        // There are more levels below that we do not draw.
        DrawLineEx({x, y + radius}, {x, y + radius + 10}, 2, Fade(COL_AVL, 0.5f));
        DrawCircle((int)x, (int)(y + radius + 14), 3, Fade(COL_AVL, 0.5f));
    }

    Vector2 mouse = GetMousePosition();
    float dx = mouse.x - x;
    float dy = mouse.y - y;
    bool hovered = (dx * dx + dy * dy) <= radius * radius;

    Color fill = COL_CARD_LIGHT;
    if (hovered) fill = ColorLerp(COL_CARD_LIGHT, COL_AVL, 0.35f);
    if (depth == 1) fill = ColorLerp(fill, COL_AVL, 0.2f);
    DrawCircleV({x, y}, radius, fill);
    DrawRing({x, y}, radius - 2, radius, 0, 360, 36, COL_AVL);
    drawTextCentered(formatShortMoney(node->data.totalProfit), {x - radius, y - radius, radius * 2, radius * 2}, 14, COL_TEXT, true);

    if (hovered) {
        int balance = nodeHeight(node->left) - nodeHeight(node->right);
        string balanceText = to_string(balance);
        if (balance > 0) balanceText = "+" + balanceText;
        showTooltip("Order " + to_string(node->data.orderId) +
                    "\nProfit " + formatMoney(node->data.totalProfit) +
                    "\nHeight " + to_string(node->height) + ", balance " + balanceText +
                    "\n" + node->data.itemType + ", " + node->data.region);
    }
}

void drawAvlCard(Rectangle r) {
    drawCard(r);
    drawText("AVL tree", r.x + 20, r.y + 18, 20, COL_TEXT, true);
    drawText("Sorted by profit: smaller to the left, bigger to the right. Hover a node for details.", r.x + 20, r.y + 46, 14, COL_MUTED);

    int height = avlStore->getTreeHeight();
    int minHeight = (int)ceil(log2(avlStore->getSize() + 1.0));
    string stats = withCommas(avlStore->getSize()) + " nodes  |  height " + to_string(height) +
                   "  |  smallest possible " + to_string(minHeight);
    drawTextRight(stats, r.x + r.width - 20, r.y + 22, 14, COL_TEXT, true);

    if (avlStore->getRoot() == NULL) {
        drawTextCentered("The tree is empty.", r, 16, COL_MUTED);
        return;
    }

    int maxDepth = height;
    if (maxDepth > 5) maxDepth = 5;
    if (height > 5) {
        drawTextRight("Showing the top 5 of " + to_string(height) + " levels", r.x + r.width - 20, r.y + 46, 14, COL_MUTED);
    }

    // The widest level has 2^(maxDepth-1) nodes. Space them evenly.
    float leaves = (float)pow(2.0, maxDepth - 1);
    float leafGap = (r.width - 80) / leaves;
    float radius = leafGap * 0.42f;
    if (radius > 24) radius = 24;
    if (radius < 12) radius = 12;

    // Leave room under the last level for the "more levels" marks.
    float top = r.y + 76 + radius;
    float bottom = r.y + r.height - radius - 26;
    float levelHeight = 70;
    if (maxDepth > 1) levelHeight = (bottom - top) / (maxDepth - 1);
    if (levelHeight > 90) levelHeight = 90;

    drawTreeNode(avlStore->getRoot(), r.x + r.width / 2, top, (r.width - 80) / 4, 1, maxDepth, levelHeight, radius);
}

// The hash table can have 262,144 slots, too many to draw one by one.
// So each square on screen stands for a group of slots.
const int MAX_CELLS = 4096;
float cellUsed[MAX_CELLS];
float cellDeleted[MAX_CELLS];
int cellCount = 0;
int slotsPerCell = 1;

void updateHashMap() {
    int capacity = hashStore->getCapacity();
    slotsPerCell = 1;
    while (capacity / slotsPerCell > MAX_CELLS) {
        slotsPerCell *= 2;
    }
    cellCount = capacity / slotsPerCell;

    for (int c = 0; c < cellCount; c++) {
        int used = 0;
        int deleted = 0;
        for (int k = 0; k < slotsPerCell; k++) {
            int state = hashStore->getSlotState(c * slotsPerCell + k);
            if (state == OCCUPIED) used++;
            else if (state == DELETED) deleted++;
        }
        cellUsed[c] = (float)used / slotsPerCell;
        cellDeleted[c] = (float)deleted / slotsPerCell;
    }
    hashMapDirty = false;
}

void drawHashCard(Rectangle r) {
    drawCard(r);
    drawText("Hash table slots", r.x + 20, r.y + 18, 20, COL_TEXT, true);
    string stats = withCommas(hashStore->getCapacity()) + " slots  |  " +
                   toFixed(hashStore->getLoadFactor() * 100, 1) + "% full  |  " +
                   withCommas(hashStore->getTombstones()) + " tombstones";
    drawTextRight(stats, r.x + r.width - 20, r.y + 22, 14, COL_TEXT, true);

    string perCell = "Each square is 1 slot.";
    if (slotsPerCell > 1) perCell = "Each square is a group of " + to_string(slotsPerCell) + " slots; brighter = fuller.";
    drawText(fitText(perCell + " The table grows when it would pass 70% full.", 14, r.width - 40), r.x + 20, r.y + 46, 14, COL_MUTED);

    if (hashMapDirty) {
        updateHashMap();
    }

    Rectangle grid = {r.x + 20, r.y + 76, r.width - 40, r.height - 76 - 44};
    int cols = (int)ceil(sqrt(cellCount * grid.width / grid.height));
    if (cols < 1) cols = 1;
    int rows = (cellCount + cols - 1) / cols;
    float cell = grid.width / cols;
    if (grid.height / rows < cell) cell = grid.height / rows;
    float gap = 1;
    if (cell > 8) gap = 2;

    Color emptyColor = {38, 50, 70, 255};
    int hoveredCell = -1;
    for (int c = 0; c < cellCount; c++) {
        float x = grid.x + (c % cols) * cell;
        float y = grid.y + (c / cols) * cell;
        Color color = ColorLerp(emptyColor, COL_HASH, cellUsed[c]);
        if (cellDeleted[c] > 0) {
            float amount = 0.45f + cellDeleted[c];
            if (amount > 1) amount = 1;
            color = ColorLerp(color, COL_BAD, amount);
        }
        Rectangle square = {x, y, cell - gap, cell - gap};
        DrawRectangleRec(square, color);
        if (isHovered(square)) hoveredCell = c;
    }

    if (hoveredCell != -1) {
        int firstSlot = hoveredCell * slotsPerCell;
        int used = (int)(cellUsed[hoveredCell] * slotsPerCell + 0.5f);
        int deleted = (int)(cellDeleted[hoveredCell] * slotsPerCell + 0.5f);
        string title = "Slot " + withCommas(firstSlot);
        if (slotsPerCell > 1) title = "Slots " + withCommas(firstSlot) + " to " + withCommas(firstSlot + slotsPerCell - 1);
        showTooltip(title + "\n" + to_string(used) + " occupied, " + to_string(deleted) + " deleted, " +
                    to_string(slotsPerCell - used - deleted) + " empty");
    }

    // Legend.
    float ly = r.y + r.height - 32;
    Color legendColors[3] = {emptyColor, COL_HASH, COL_BAD};
    string legendNames[3] = {"Empty", "Occupied", "Deleted (tombstone)"};
    float lx = r.x + 20;
    for (int i = 0; i < 3; i++) {
        DrawRectangleRounded({lx, ly + 2, 14, 14}, 0.3f, 4, legendColors[i]);
        drawText(legendNames[i], lx + 22, ly, 14, COL_MUTED);
        lx += 22 + textWidth(legendNames[i], 14) + 24;
    }
}

void drawArrayCard(Rectangle r) {
    drawCard(r);
    drawText("Dynamic array", r.x + 20, r.y + 18, 20, COL_TEXT, true);
    drawText("Records sit next to each other in one block of memory.", r.x + 20, r.y + 46, 14, COL_MUTED);

    int size = arrayStore->getSize();
    int capacity = arrayStore->getCapacity();
    float used = (float)size / capacity;

    float x = r.x + 20;
    float w = r.width - 40;
    float y = r.y + 86;

    drawText(withCommas(size), x, y, 36, COL_TEXT, true);
    drawText("of " + withCommas(capacity) + " slots used (" + toFixed(used * 100, 0) + "%)",
             x + textWidth(withCommas(size), 36, true) + 12, y + 16, 16, COL_MUTED);

    // Strip of 32 boxes: each one is 1/32 of the capacity.
    y += 60;
    float boxW = w / 32;
    int filled = (int)(used * 32 + 0.5f);
    for (int i = 0; i < 32; i++) {
        Color color = {38, 50, 70, 255};
        if (i < filled) color = COL_ARRAY;
        DrawRectangleRounded({x + i * boxW, y, boxW - 3, 34}, 0.25f, 4, color);
    }
    drawText("Each box is 1/32 of the capacity", x, y + 42, 14, COL_MUTED);

    y += 78;
    int unusedBytes = (capacity - size) * (int)sizeof(SalesRecord);
    string lines[3] = {
        "When the array is full, grow() makes a new array of " + withCommas(capacity * 2) + " slots",
        "and copies every record into it.",
        "Unused slots right now: " + withCommas(capacity - size) + " (" + toFixed(unusedBytes / (1024.0 * 1024.0), 2) + " MB)."
    };
    for (int i = 0; i < 3; i++) {
        if (y + i * 22 + 16 < r.y + r.height - 12) {
            drawText(fitText(lines[i], 14, w), x, y + i * 22, 14, COL_TEXT);
        }
    }
}

void drawStructures(Rectangle area) {
    float topHeight = area.height * 0.52f;
    drawAvlCard({area.x, area.y, area.width, topHeight});

    float y = area.y + topHeight + PAD;
    float h = area.y + area.height - y;
    float hashWidth = area.width * 0.6f;
    drawHashCard({area.x, y, hashWidth, h});
    drawArrayCard({area.x + hashWidth + PAD, y, area.width - hashWidth - PAD, h});
}

// ---------- Benchmarks page ----------

string axisLabel(double value) {
    if (value <= 0) return "0";
    if (value >= 1000) return toFixed(value / 1000, 0) + "k";
    if (value >= 1) return toFixed(value, 0);
    int digits = (int)ceil(-log10(value) - 1e-9);
    return toFixed(value, digits);
}

string sizeLabel(int n) {
    if (n >= 1000) return to_string(n / 1000) + "k";
    return to_string(n);
}

void drawChart(Rectangle r, int metric) {
    drawCard(r);
    bool logScale = (metric != 5);
    string unit = "ms";
    if (metric == 5) unit = "MB";

    drawText(METRIC_TITLES[metric], r.x + 18, r.y + 14, 16, COL_TEXT, true);
    string scaleNote = unit;
    if (logScale) scaleNote = "ms, log scale";
    drawText(scaleNote, r.x + 26 + textWidth(METRIC_TITLES[metric], 16, true), r.y + 15, 14, COL_MUTED);

    // Best structure at the biggest N.
    int bigN = benchSizes[sizeCount - 1];
    int best = -1;
    for (int s = 0; s < 3; s++) {
        double v = benchValue(s, bigN, metric);
        if (v >= 0 && (best == -1 || v < benchValue(best, bigN, metric))) best = s;
    }
    if (best != -1) {
        string value = toFixed(benchValue(best, bigN, metric), 2) + " " + unit;
        drawText(fitText("Best at N = " + withCommas(bigN) + ": " + STORE_NAMES[best] + " (" + value + ")", 14, r.width - 36),
                 r.x + 18, r.y + 36, 14, STORE_COLORS[best]);
    }

    Rectangle plot = {r.x + 58, r.y + 66, r.width - 58 - 22, r.height - 66 - 34};

    // Range of values on the y axis.
    double minV = -1, maxV = 0;
    for (int i = 0; i < benchCount; i++) {
        double v = benchRows[i].values[metric];
        if (v <= 0) continue;
        if (minV < 0 || v < minV) minV = v;
        if (v > maxV) maxV = v;
    }
    if (minV < 0) return;

    double low, high;
    if (logScale) {
        low = floor(log10(minV));
        high = ceil(log10(maxV));
        if (high == low) high = low + 1;
        for (double p = low; p <= high + 0.01; p += 1) {
            float gy = (float)(plot.y + plot.height * (1 - (p - low) / (high - low)));
            DrawRectangle((int)plot.x, (int)gy, (int)plot.width, 1, Fade(COL_BORDER, 0.7f));
            drawTextRight(axisLabel(pow(10.0, p)), plot.x - 8, gy - 8, 14, COL_MUTED);
        }
    } else {
        low = 0;
        high = ceil(maxV / 10) * 10;
        for (int i = 0; i <= 4; i++) {
            double v = high * i / 4;
            float gy = (float)(plot.y + plot.height * (1 - v / high));
            DrawRectangle((int)plot.x, (int)gy, (int)plot.width, 1, Fade(COL_BORDER, 0.7f));
            drawTextRight(axisLabel(v), plot.x - 8, gy - 8, 14, COL_MUTED);
        }
    }

    // The x axis is proportional to N (50k is twice as far as 25k).
    int minN = benchSizes[0];
    int maxN = bigN;
    for (int i = 0; i < sizeCount; i++) {
        float gx = plot.x + plot.width / 2;
        if (maxN > minN) gx = plot.x + plot.width * (benchSizes[i] - minN) / (float)(maxN - minN);
        drawTextCentered(sizeLabel(benchSizes[i]), {gx - 30, plot.y + plot.height + 8, 60, 16}, 14, COL_MUTED);
    }

    // Lines and points.
    Vector2 mouse = GetMousePosition();
    for (int s = 0; s < 3; s++) {
        Vector2 previous = {0, 0};
        bool hasPrevious = false;
        for (int i = 0; i < sizeCount; i++) {
            double v = benchValue(s, benchSizes[i], metric);
            if (v <= 0) continue;

            float px = plot.x + plot.width / 2;
            if (maxN > minN) px = plot.x + plot.width * (benchSizes[i] - minN) / (float)(maxN - minN);
            float fraction;
            if (logScale) fraction = (float)((log10(v) - low) / (high - low));
            else fraction = (float)(v / high);
            float py = plot.y + plot.height * (1 - fraction);
            Vector2 point = {px, py};

            if (hasPrevious) DrawLineEx(previous, point, 2.5f, STORE_COLORS[s]);
            previous = point;
            hasPrevious = true;
        }
        for (int i = 0; i < sizeCount; i++) {
            double v = benchValue(s, benchSizes[i], metric);
            if (v <= 0) continue;
            float px = plot.x + plot.width / 2;
            if (maxN > minN) px = plot.x + plot.width * (benchSizes[i] - minN) / (float)(maxN - minN);
            float fraction;
            if (logScale) fraction = (float)((log10(v) - low) / (high - low));
            else fraction = (float)(v / high);
            float py = plot.y + plot.height * (1 - fraction);

            float dx = mouse.x - px;
            float dy = mouse.y - py;
            bool hovered = dx * dx + dy * dy < 81;
            float radius = 4;
            if (hovered) radius = 6;
            DrawCircleV({px, py}, radius + 2, COL_CARD);
            DrawCircleV({px, py}, radius, STORE_COLORS[s]);
            if (hovered) {
                showTooltip(STORE_NAMES[s] + "\nN = " + withCommas(benchSizes[i]) + ": " + toFixed(v, 2) + " " + unit);
            }
        }
    }
}

void drawBenchmarks(Rectangle area) {
    // Row 1: run card.
    Rectangle card = {area.x, area.y, area.width, 104};
    drawCard(card);
    drawText("Run the benchmark", card.x + 24, card.y + 20, 20, COL_TEXT, true);
    drawText("Runs all 3 structures at N = 10k, 25k, 50k, 100k and saves benchmarks/results.csv.",
             card.x + 24, card.y + 50, 14, COL_MUTED);
    drawText("It takes a few minutes. You can keep using the dashboard meanwhile.", card.x + 24, card.y + 70, 14, COL_MUTED);

    float right = card.x + card.width - 24;
    Rectangle runButton = {right - 150, card.y + 32, 150, 40};
    float boxWidth = card.width - 24 - 620 - 162;
    if (boxWidth > 480) boxWidth = 480;
    if (boxWidth < 200) boxWidth = 200;
    Rectangle box = {runButton.x - 12 - boxWidth, card.y + 32, boxWidth, 40};

    if (benchmarkRunning) {
        int seconds = (int)(GetTime() - benchmarkStartTime);
        string clock = to_string(seconds / 60) + ":";
        if (seconds % 60 < 10) clock += "0";
        clock += to_string(seconds % 60);
        drawSpinner(box.x + 20, box.y + 20, 14);
        drawText("Benchmark running...  " + clock, box.x + 44, box.y + 10, 16, COL_TEXT, true);
        button(runButton, "Running", COL_ACCENT, false);
    } else {
        bool enter = textBox(box, benchPathBox, "Path to the 100,000-row CSV", false);
        if (button(runButton, "Run benchmark", COL_ACCENT) || enter) {
            startBenchmark(benchPathBox.text);
        }
    }

    // Row 2: charts.
    float y = card.y + card.height + PAD;
    if (benchCount == 0) {
        Rectangle empty = {area.x, y, area.width, area.y + area.height - y};
        drawCard(empty);
        drawTextCentered("No results yet. Run the benchmark to fill " + RESULTS_CSV + ".", empty, 16, COL_MUTED);
        return;
    }

    float chartW = (area.width - 2 * PAD) / 3;
    float chartH = (area.y + area.height - y - PAD) / 2;
    for (int m = 0; m < 6; m++) {
        int col = m % 3;
        int row = m / 3;
        drawChart({area.x + col * (chartW + PAD), y + row * (chartH + PAD), chartW, chartH}, m);
    }
}

// ---------- Screenshots (for the report) ----------
// "dashboard --screenshots [csv]" loads the data, opens each page and saves a
// picture of it into report/screenshots, then closes.

const string SCREENSHOT_NAMES[4] = {"overview", "search", "structures", "benchmarks"};

void saveScreenshot(int p) {
    MakeDirectory("report/screenshots");
    // raylib collects shapes and sends them to the GPU in groups. Send what is
    // still waiting, so the picture contains everything drawn this frame.
    rlDrawRenderBatchActive();
    Image image = LoadImageFromScreen();
    string path = "report/screenshots/dashboard_" + SCREENSHOT_NAMES[p] + ".png";
    ExportImage(image, path.c_str());
    UnloadImage(image);
}

// ---------- Main ----------

int main(int argc, char* argv[]) {
    bool screenshotMode = (argc >= 2 && string(argv[1]) == "--screenshots");
    string startCsv = SAMPLE_CSV;
    if (screenshotMode && argc >= 3) startCsv = argv[2];
    if (!screenshotMode && argc >= 2) startCsv = argv[1];

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1440, 900, "MarginPulse - Data Structures Dashboard");
    SetWindowMinSize(1200, 760);
    SetTargetFPS(60);
    SetExitKey(0); // Esc should not close the window.

    // If the program was started from inside build/, move up to the project
    // folder so the relative paths (data_scripts/, benchmarks/) work.
    if (!FileExists(SAMPLE_CSV.c_str()) && FileExists(("../" + SAMPLE_CSV).c_str())) {
        ChangeDirectory("..");
    }

    loadFonts();
    arrayStore = new DynamicArrayStore();
    avlStore = new AVLTreeStore();
    hashStore = new HashTableStore();
    loadBenchmarkCsv();

    pathBox.text = startCsv;
    benchPathBox.text = startCsv;
    minBox.text = "100000";
    maxBox.text = "120000";
    kBox.text = "10";

    if (screenshotMode) {
        // Fill every page with something to show.
        loadDataset(startCsv);
        // Run each kind of operation once, so all the code is used.
        topKQuery();
        idBox.text = to_string(tableRows[0].orderId);
        profitBox.text = toFixed(tableRows[0].totalProfit, 2);
        findOrder();
        updateOrder();   // Sets the profit to the value it already has.
        rangeQuery();    // Last, so its results are in the screenshot.
        profitBox.text = "";
        toastTime = -100;
    } else {
        requestLoad(startCsv);
    }

    int frame = 0;
    while (!WindowShouldClose()) {
        // A file dropped on the window gets loaded.
        if (IsFileDropped()) {
            FilePathList files = LoadDroppedFiles();
            if (files.count > 0) {
                pathBox.text = files.paths[0];
                benchPathBox.text = files.paths[0];
                requestLoad(files.paths[0]);
            }
            UnloadDroppedFiles(files);
        }

        // Do a waiting load once its "Loading..." message has been shown.
        if (pendingLoad != "" && pendingFrames >= 2) {
            string path = pendingLoad;
            pendingLoad = "";
            loadDataset(path);
            if (datasetRows >= 10000) benchPathBox.text = datasetPath;
        }

        checkBenchmarkFinished();

        BeginDrawing();
        ClearBackground(COL_BG);
        beginFrame();

        drawSidebar();
        drawHeader();
        Rectangle area = contentArea();
        if (page == PAGE_OVERVIEW) drawOverview(area);
        else if (page == PAGE_QUERIES) drawQueries(area);
        else if (page == PAGE_STRUCTURES) drawStructures(area);
        else drawBenchmarks(area);

        drawToast();
        if (pendingLoad != "") {
            drawLoadingOverlay();
            pendingFrames++;
        }
        endFrame();

        if (screenshotMode && frame % 6 == 5) {
            saveScreenshot(page);
        }
        EndDrawing();

        if (screenshotMode) {
            frame++;
            if (frame % 6 == 0) {
                page++;
                if (page > PAGE_BENCHMARKS) break;
            }
        }
    }

    setTable(NULL, 0, "");
    delete arrayStore;
    delete avlStore;
    delete hashStore;
    unloadFonts();
    CloseWindow();

    // A benchmark thread may still be running. Stop the whole program now
    // instead of waiting minutes for it to finish.
    if (benchmarkRunning) {
        _Exit(0);
    }
    return 0;
}
