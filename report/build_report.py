import csv
import os
from reportlab.lib import colors
from reportlab.lib.pagesizes import letter
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import inch
from reportlab.platypus import (
    Image,
    PageBreak,
    Paragraph,
    SimpleDocTemplate,
    Spacer,
    Table,
    TableStyle,
)

RESULTS_CSV = os.path.join("benchmarks", "results.csv")
PLOTS_DIR = os.path.join("report", "plots")
OUTPUT_PDF = os.path.join("report", "MarginPulse_Report.pdf")

PRIMARY = colors.HexColor("#1B365D")
ACCENT = colors.HexColor("#2E86AB")
LIGHT_BG = colors.HexColor("#F2F5F9")
BORDER = colors.HexColor("#CBD5E1")
TEXT = colors.HexColor("#1E293B")


def load_csv_rows(path):
    with open(path, "r", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def build_styles():
    styles = getSampleStyleSheet()
    styles.add(ParagraphStyle(
        name="DocTitle",
        parent=styles["Title"],
        fontSize=21,
        leading=25,
        textColor=PRIMARY,
        spaceAfter=6,
    ))
    styles.add(ParagraphStyle(
        name="DocSub",
        parent=styles["Normal"],
        fontSize=11,
        leading=15,
        textColor=ACCENT,
        spaceAfter=14,
    ))
    styles.add(ParagraphStyle(
        name="SecHead",
        parent=styles["Heading2"],
        fontSize=13,
        leading=16,
        textColor=PRIMARY,
        spaceBefore=12,
        spaceAfter=5,
        borderPadding=2,
    ))
    styles.add(ParagraphStyle(
        name="Body",
        parent=styles["Normal"],
        fontSize=9.3,
        leading=13.2,
        textColor=TEXT,
        spaceAfter=6,
    ))
    styles.add(ParagraphStyle(
        name="BulletBody",
        parent=styles["Normal"],
        fontSize=9.1,
        leading=12.8,
        textColor=TEXT,
        leftIndent=14,
        firstLineIndent=-8,
        spaceAfter=3,
    ))
    styles.add(ParagraphStyle(
        name="Caption",
        parent=styles["Italic"],
        fontSize=8.3,
        leading=10.5,
        textColor=colors.HexColor("#475569"),
        alignment=1,
        spaceAfter=8,
    ))
    return styles


def make_table(data, col_widths, header_bg=PRIMARY, font_size=8.2):
    tbl = Table(data, colWidths=col_widths, repeatRows=1)
    tbl.setStyle(TableStyle([
        ("BACKGROUND", (0, 0), (-1, 0), header_bg),
        ("TEXTCOLOR", (0, 0), (-1, 0), colors.white),
        ("FONTNAME", (0, 0), (-1, 0), "Helvetica-Bold"),
        ("FONTSIZE", (0, 0), (-1, -1), font_size),
        ("ALIGN", (0, 0), (-1, -1), "CENTER"),
        ("ALIGN", (0, 1), (0, -1), "LEFT"),
        ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.white, LIGHT_BG]),
        ("GRID", (0, 0), (-1, -1), 0.5, BORDER),
        ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
        ("TOPPADDING", (0, 0), (-1, -1), 2.8),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 2.8),
        ("LEFTPADDING", (0, 0), (-1, -1), 5),
        ("RIGHTPADDING", (0, 0), (-1, -1), 5),
    ]))
    return tbl


def main():
    styles = build_styles()
    doc = SimpleDocTemplate(
        OUTPUT_PDF,
        pagesize=letter,
        leftMargin=0.52 * inch,
        rightMargin=0.52 * inch,
        topMargin=0.42 * inch,
        bottomMargin=0.42 * inch,
        title="MarginPulse — Data Structures Project Report",
        author="Muhammad Aamir Saifi (250201069)",
    )

    story = []

    # --- PAGE 1: TITLE, PROBLEM FORMULATION, THEORETICAL COMPLEXITY ---
    story.append(Paragraph("MarginPulse: Retail Profit Margin &amp; Pricing Decision Engine", styles["DocTitle"]))
    story.append(Paragraph("Course 209111 — Data Structures (Fall 2026) | Institute of Space Technology (IST)", styles["DocSub"]))

    url_para = Paragraph(
        '<link href="https://github.com/rao-m-aamir/DS-Project-250201069-CS-06-A" color="#2E86AB">'
        'github.com/rao-m-aamir/DS-Project-250201069-CS-06-A</link>',
        ParagraphStyle("LinkCell", fontSize=8.1, leading=10),
    )
    meta = [
        ["Student Name", "Muhammad Aamir Saifi", "Registration No.", "250201069"],
        ["Section", "CS-06-A", "Instructor", "Hashim Ayub"],
        ["Repository", "DS-Project-250201069-CS-06-A", "GitHub URL", url_para],
    ]
    meta_tbl = Table(meta, colWidths=[1.15 * inch, 2.25 * inch, 1.15 * inch, 2.75 * inch])
    meta_tbl.setStyle(TableStyle([
        ("BACKGROUND", (0, 0), (0, -1), LIGHT_BG),
        ("BACKGROUND", (2, 0), (2, -1), LIGHT_BG),
        ("FONTNAME", (0, 0), (0, -1), "Helvetica-Bold"),
        ("FONTNAME", (2, 0), (2, -1), "Helvetica-Bold"),
        ("FONTSIZE", (0, 0), (-1, -1), 8.6),
        ("GRID", (0, 0), (-1, -1), 0.5, BORDER),
        ("TOPPADDING", (0, 0), (-1, -1), 2.8),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 2.8),
    ]))
    story.append(meta_tbl)
    story.append(Spacer(1, 10))

    story.append(Paragraph("1. Problem Formulation &amp; Dataset", styles["SecHead"]))
    story.append(Paragraph(
        "Retail merchandising and pricing teams frequently inspect large sales ledgers to verify individual "
        "orders, filter transactions within target profit brackets, update margin figures, and remove cancelled "
        "records. As ledger size grows to 100,000+ records, the choice of underlying in-memory data structure "
        "determines whether interactive analysis completes in microseconds or stalls for seconds.",
        styles["Body"],
    ))
    story.append(Paragraph(
        "<b>MarginPulse</b> loads the Kaggle <i>100,000 Sales Records</i> CSV dataset "
        "(<b>okhiriadaveoseghale/100000-sales-records</b>) and evaluates three from-scratch C++17 data structures "
        "under identical workloads across <b>N &isin; {10k, 25k, 50k, 100k}</b>. Data validation confirmed "
        "100,000 valid 14-column rows, 100,000 unique <code>orderId</code> values, and <b>68,269 unique "
        "<code>totalProfit</code> values</b> (meaning 31,731 records share duplicate profits in the range "
        "$4.82 to $1,738,700.00).",
        styles["Body"],
    ))

    schema = [
        ["Field", "C++ Type", "CSV Col", "Role in MarginPulse"],
        ["orderId", "long long", "6", "Unique primary key for exact lookup, update, and deletion"],
        ["region / itemType / salesChannel", "std::string", "0, 2, 3", "Order metadata (tracked for heap bytes beyond SSO)"],
        ["unitsSold / unitPrice / totalRevenue", "int / double", "8, 9, 11", "Quantity and gross pricing attributes"],
        ["totalProfit", "double", "13", "Key for profit-range filtering, AVL ordering, and Top-K queries"],
    ]
    story.append(make_table(schema, [2.15 * inch, 0.95 * inch, 0.65 * inch, 3.55 * inch], font_size=8.1))
    story.append(Spacer(1, 6))

    story.append(Paragraph("2. Theoretical Complexity Analysis", styles["SecHead"]))
    story.append(Paragraph(
        "All three implementations follow the same <code>IDataStore</code> interface with no STL associative "
        "or linked containers (<code>std::map</code>, <code>std::unordered_map</code>, <code>std::list</code>). "
        "<code>std::vector</code> is used only for CSV parsing buffers and query result lists. Because the AVL "
        "tree is keyed by <code>(totalProfit, orderId)</code> rather than <code>orderId</code> alone, any "
        "operation given only <code>orderId</code> must locate the target node via an O(N) traversal before "
        "performing O(log N) rebalancing.",
        styles["Body"],
    ))

    comp = [
        ["Operation", "DynamicArrayStore\n(Unsorted Buffer)", "AVLTreeStore\n(Keyed by Profit, ID)", "HashTableStore\n(Keyed by orderId)"],
        ["Insert", "O(1) amortized / O(N) resize", "O(log N) worst-case", "O(1) avg / O(N) rehash"],
        ["Exact ID Lookup", "O(1) best / O(N) avg & worst", "O(N) avg & worst*", "O(1) avg / O(N) worst"],
        ["Profit-Range Query", "O(N) full scan", "O(log N + k) pruned", "O(N / &alpha;) full table scan"],
        ["Update Profit (by ID)", "O(N) scan + O(1) write", "O(N) find + O(log N) reinsert*", "O(1) avg / O(N) worst"],
        ["Delete (by ID)", "O(N) scan + O(1) swap-last", "O(N) find + O(log N) rebalance*", "O(1) avg (tombstone)"],
        ["Top-K Highest Profit", "O(N log N) if sorted", "O(log N + K) reverse in-order", "O(N log N) if sorted"],
        ["Space Complexity", "O(N) contiguous (pow-2 slack)", "O(N) exact nodes + 2 ptrs", "O(N / &alpha;) slots (&alpha; &le; 0.70)"],
    ]
    story.append(make_table(comp, [1.55 * inch, 1.85 * inch, 2.05 * inch, 1.85 * inch], font_size=7.9))
    story.append(Paragraph(
        "*Honest complexity note: finding a node by orderId inside a profit-keyed AVL tree takes O(N) without "
        "a secondary ID index. Updating profit also requires delete + re-insert to preserve BST ordering.",
        styles["Caption"],
    ))

    # --- PAGE 2: ARCHITECTURE & IMPLEMENTATION DETAILS ---
    story.append(PageBreak())
    story.append(Paragraph("3. System Architecture &amp; Implementation Details", styles["SecHead"]))
    story.append(Paragraph(
        "The codebase separates data storage, CSV ingestion, benchmarking, and CLI interaction cleanly under "
        "<code>include/</code> and <code>src/</code>. A single abstract base class (<code>IDataStore</code>) "
        "exposes <code>insert</code>, <code>findByOrderId</code>, <code>findByProfitRange</code>, "
        "<code>updateProfit</code>, <code>removeByOrderId</code>, <code>size</code>, <code>getMemoryBytes</code>, "
        "and <code>getName</code>. All three stores disable copy construction and copy assignment "
        "(<code>= delete</code>) and implement destructors to prevent shallow-copy double-frees and memory leaks.",
        styles["Body"],
    ))

    story.append(Paragraph("3.1 DynamicArrayStore (Baseline)", styles["SecHead"]))
    story.append(Paragraph(
        "Stores records in a contiguous raw heap array (<code>SalesRecord* data_</code>) initialized to "
        "capacity 16. Whenever <code>count_ == capacity_</code>, <code>grow()</code> allocates a buffer of "
        "size <code>2 &times; capacity_</code>, copies existing elements, and frees the old array. Because "
        "the array is unsorted, <code>removeByOrderId()</code> overwrites the matched slot with the last "
        "element and decrements <code>count_</code> (swap-with-last), avoiding O(N) element shifting after "
        "the record is found.",
        styles["Body"],
    ))

    story.append(Paragraph("3.2 AVLTreeStore (Profit-Indexed Balanced Tree)", styles["SecHead"]))
    story.append(Paragraph(
        "Each <code>AVLNode</code> holds a <code>SalesRecord</code>, <code>left</code>/<code>right</code> "
        "pointers, and an integer <code>height</code>. Because 31,731 records in the dataset share duplicate "
        "profits, nodes are ordered by the composite key <code>(totalProfit, orderId)</code> so every record "
        "occupies a unique position.",
        styles["Body"],
    ))
    story.append(Paragraph("&bull; <b>Rotations:</b> <code>rebalance()</code> maintains |height(left) &minus; height(right)| &le; 1 after every insert and delete using textbook LL (single right), RR (single left), LR (left then right), and RL (right then left) rotations.", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Pruned Range Traversal:</b> <code>rangeCollect()</code> recurses left when <code>node.profit &ge; minProfit</code> and right when <code>node.profit &le; maxProfit</code>. Using non-strict inequalities ensures duplicate profits split across subtrees are never skipped.", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Key Updates &amp; Top-K:</b> <code>updateProfit()</code> never mutates a node's profit in place; it copies the record, deletes the old composite key, updates <code>totalProfit</code>, and re-inserts. <code>getTopK(k)</code> runs a reverse in-order traversal (right &rarr; root &rarr; left) in O(log N + K).", styles["BulletBody"]))

    story.append(Paragraph("3.3 HashTableStore (Open-Addressed Hash Table)", styles["SecHead"]))
    story.append(Paragraph(
        "Maintains a contiguous array of <code>HashSlot</code> entries keyed by <code>orderId</code>, where "
        "each slot carries a state flag: <code>EMPTY</code>, <code>OCCUPIED</code>, or <code>DELETED</code> "
        "(tombstone). Keys are hashed using simple modulo hashing (<code>|orderId| % capacity_</code>) "
        "to spread the random 9-digit order IDs evenly, with linear probing <code>(start + step) % capacity_</code> resolving collisions.",
        styles["Body"],
    ))
    story.append(Paragraph("&bull; <b>Tombstones &amp; Deletion:</b> Marking removed entries <code>DELETED</code> preserves probe chains for keys inserted later in the same cluster. During <code>insert()</code>, the first encountered tombstone is remembered and reused after confirming the key is not already present further down the chain.", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Smart Rehashing:</b> Before inserting, the table checks <code>(count_ + tombstones_ + 1) / capacity_ &gt; 0.70</code>. If live entries alone exceed 55% of capacity, it doubles table capacity; otherwise, it rehashes at the <i>same</i> capacity purely to purge accumulated tombstones and prevent probe-chain degradation.", styles["BulletBody"]))

    story.append(Paragraph("3.4 Memory Accounting &amp; Correctness Verification", styles["SecHead"]))
    story.append(Paragraph(
        "Each store reports <code>getMemoryBytes()</code> by summing its allocated buffer/node structs plus "
        "estimated heap bytes for <code>std::string</code> fields exceeding the 15-byte small-string optimization "
        "(SSO) threshold. A dedicated unit test suite (<code>tests/test_stores.cpp</code>) verifies empty-store "
        "edge cases, duplicate profit range boundaries, profit updates that reposition AVL nodes, deletion and "
        "re-insertion tombstone behavior, AVL height bounds on strictly ascending inserts, and exact result "
        "agreement across all three stores on <code>data_scripts/sample_100_rows.csv</code>.",
        styles["Body"],
    ))

    # --- PAGE 3: EXPERIMENTAL SETUP & EMPIRICAL TABLE + SCALING PLOTS ---
    story.append(PageBreak())
    story.append(Paragraph("4. Experimental Setup &amp; Empirical Benchmarks", styles["SecHead"]))
    story.append(Paragraph(
        "<b>Hardware &amp; Software Environment:</b> 13th Gen Intel Core i5-1335U (10 cores / 12 threads), "
        "15.7 GB usable RAM (16 GB installed), Microsoft Windows 11 Pro, MSVC 14.51 (Visual Studio 18 Build "
        "Tools) compiled with <code>/std:c++17 /O2 /EHsc /W4</code> (zero warnings). Benchmarks were timed using "
        "<code>std::chrono::high_resolution_clock</code> with a fixed linear congruential generator seed (<code>42</code>) so every "
        "structure executed identical queries:",
        styles["Body"],
    ))
    story.append(Paragraph("&bull; <b>Bulk Load (ms):</b> Parse CSV and insert N records directly into the store.", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Exact Lookups (4,000 ops):</b> 2,000 existing order ID hits + 2,000 guaranteed misses.", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Profit-Range Queries (2,000 ops):</b> Random focused windows of width $500 to $20,000.", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Profit Updates (2,000 ops):</b> Random existing order IDs assigned new profit values.", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Deletes + Re-inserts (2,000 pairs):</b> Remove then re-insert existing orders (keeps size at N).", styles["BulletBody"]))
    story.append(Spacer(1, 4))

    rows = load_csv_rows(RESULTS_CSV)
    tbl_data = [["DS_Name", "N", "Load (ms)", "Lookup (ms)", "Range (ms)", "Update (ms)", "Delete (ms)", "Peak RAM (MB)"]]
    for r in rows:
        tbl_data.append([
            r["DS_Name"],
            f"{int(r['N']):,}",
            f"{float(r['Load_ms']):.2f}",
            f"{float(r['Lookup_ms']):.2f}",
            f"{float(r['Range_ms']):.2f}",
            f"{float(r['Update_ms']):.2f}",
            f"{float(r['Delete_ms']):.2f}",
            f"{float(r['Peak_RAM_MB']):.2f}",
        ])
    story.append(make_table(
        tbl_data,
        [1.15 * inch, 0.72 * inch, 0.86 * inch, 0.90 * inch, 0.86 * inch, 0.88 * inch, 0.88 * inch, 1.05 * inch],
        font_size=7.4,
    ))
    story.append(Paragraph("Table 1: Raw benchmark measurements exported to benchmarks/results.csv (N = 10k, 25k, 50k, 100k).", styles["Caption"]))

    scaling_img = os.path.join(PLOTS_DIR, "scaling_operations.png")
    if os.path.exists(scaling_img):
        story.append(Image(scaling_img, width=5.65 * inch, height=3.82 * inch))
        story.append(Paragraph("Figure 1: Scaling trends (log-scale Y axis) across Lookup, Profit-Range, Update, and Delete+Re-insert workloads.", styles["Caption"]))

    # --- PAGE 4: MEMORY & LOAD PLOTS + VERDICT ---
    story.append(PageBreak())
    mem_img = os.path.join(PLOTS_DIR, "memory_footprint_mb.png")
    comp_img = os.path.join(PLOTS_DIR, "comparison_100k.png")
    load_img = os.path.join(PLOTS_DIR, "bulk_load_ms.png")

    if os.path.exists(comp_img):
        story.append(Image(comp_img, width=5.65 * inch, height=3.0 * inch))
        story.append(Paragraph("Figure 2: Side-by-side workload profile at N = 100,000 (log scale).", styles["Caption"]))

    if os.path.exists(mem_img):
        story.append(Image(mem_img, width=5.55 * inch, height=3.05 * inch))
        story.append(Paragraph("Figure 3: Tracked heap memory footprint (getMemoryBytes()) across N = 10k to 100k.", styles["Caption"]))

    if os.path.exists(load_img):
        story.append(Image(load_img, width=5.2 * inch, height=2.85 * inch))
        story.append(Paragraph("Figure 4: Bulk CSV parse + insert latency across dataset sizes.", styles["Caption"]))

    # --- PAGE 5: COMPARATIVE VERDICT & CONCLUSION ---
    story.append(PageBreak())
    story.append(Paragraph("5. Comparative Verdict &amp; Trade-off Analysis", styles["SecHead"]))
    story.append(Paragraph(
        "No single data structure wins across every operation. Each excels in the access pattern aligned with "
        "its memory layout and indexing key, and degrades sharply outside it:",
        styles["Body"],
    ))

    verdict = [
        ["Workload Criterion", "Winner (N = 100k)", "Worst (N = 100k)", "Reason"],
        ["Exact Order ID Lookup\n(4,000 ops)", "HashTable\n(0.10 ms)", "AVLTree\n(6,271.50 ms)", "O(1) probing vs O(N) pointer-chasing DFS (62,715x gap)"],
        ["Profit-Range Query\n(2,000 ops)", "AVLTree\n(181.24 ms)", "HashTable\n(4,718.57 ms)", "O(log N + k) pruning vs scanning 262,144 slots (26.0x gap)"],
        ["Profit Update\n(2,000 ops)", "HashTable\n(0.06 ms)", "AVLTree\n(1,866.66 ms)", "O(1) in-place update vs O(N) find + delete/re-insert"],
        ["Delete + Re-insert\n(2,000 pairs)", "HashTable\n(0.28 ms)", "AVLTree\n(1,886.75 ms)", "Tombstone flip vs O(N) search + tree rebalancing"],
        ["Peak Tracked RAM\n(N = 100,000)", "AVLTree\n(17.18 MB)", "HashTable\n(37.92 MB)", "Exact 100k nodes vs 262k hash slots (pow-2 slack)"],
    ]
    story.append(make_table(verdict, [1.55 * inch, 1.25 * inch, 1.25 * inch, 3.25 * inch], font_size=8.1))
    story.append(Spacer(1, 8))

    story.append(Paragraph("Key Engineering Insights", styles["SecHead"]))
    story.append(Paragraph("&bull; <b>CPU Cache Locality Explains AVL vs. Array Lookups:</b> Both <code>DynamicArrayStore</code> and the profit-keyed <code>AVLTreeStore</code> perform O(N) work for <code>findByOrderId</code>, yet the array finished in <b>614.90 ms</b> while the AVL tree took <b>6,271.50 ms</b> (10.2&times; slower). Sequential array scans exploit CPU cache lines and hardware prefetching, whereas tree traversals follow scattered heap pointers.", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Power-of-2 Allocation Slack Explains RAM Rankings:</b> At N = 100,000, <code>DynamicArrayStore</code> doubles from 65,536 to <b>131,072 slots</b> (18.92 MB, ~31% unused slack), making it slightly larger than <code>AVLTreeStore</code>'s exact 100,000 nodes (17.18 MB). <code>HashTableStore</code> doubles to <b>262,144 slots</b> (37.92 MB) to keep load factor &le; 0.70, which also explains why its full-table range scan (4,718.57 ms) is 4.9&times; slower than the tighter array scan (957.72 ms).", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Practical Crossover &amp; Production Recommendation:</b> For small datasets (N &le; 10,000), all three structures respond in tens of milliseconds, so a simple dynamic array is acceptable. At N = 100,000+, transactional order-ID systems should choose <b>HashTableStore</b>, while analytics dashboards performing frequent profit-range or Top-K queries should choose <b>AVLTreeStore</b> (or maintain a combined index pairing both when memory allows).", styles["BulletBody"]))
    story.append(Paragraph("&bull; <b>Worst Overall Structure for Mixed Production Workloads:</b> <code>DynamicArrayStore</code> serves well as a baseline, but offers neither O(1) point lookups nor O(log N + k) range queries — it only avoids being slowest on ID lookups due to cache-friendly contiguous memory.", styles["BulletBody"]))

    story.append(Spacer(1, 10))
    story.append(Paragraph("6. Conclusion &amp; References", styles["SecHead"]))
    story.append(Paragraph(
        "MarginPulse demonstrates the classic space-time and indexing trade-offs between linear, balanced-tree, "
        "and open-addressed hash structures on 100,000 real retail transactions. Every empirical measurement "
        "aligns with theoretical Big-O predictions once real-world hardware factors — CPU cache locality, "
        "composite-key tie-breaking, tombstone purging, and power-of-2 capacity slack — are taken into account.",
        styles["Body"],
    ))
    story.append(Spacer(1, 6))
    story.append(Paragraph("<b>References</b>", styles["Body"]))
    story.append(Paragraph("&bull; Dataset: Kaggle — <i>100,000 Sales Records</i> (<code>okhiriadaveoseghale/100000-sales-records</code>).", styles["BulletBody"]))
    story.append(Paragraph("&bull; Cormen, Leiserson, Rivest, and Stein, <i>Introduction to Algorithms</i> (CLRS) — Balanced BSTs &amp; Open-Addressing Hash Tables.", styles["BulletBody"]))
    story.append(Spacer(1, 10))
    story.append(Paragraph("<b>Notes / Student Declaration:</b> <i>[To be added by student before submission]</i>", styles["Body"]))

    doc.build(story)
    print("Generated PDF report:", OUTPUT_PDF)


if __name__ == "__main__":
    main()
