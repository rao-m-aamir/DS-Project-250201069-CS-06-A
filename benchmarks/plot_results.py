import csv
import os
import matplotlib.pyplot as plt
import numpy as np

RESULTS_CSV = os.path.join("benchmarks", "results.csv")
PLOTS_DIR = os.path.join("report", "plots")

COLORS = {
    "DynamicArray": "#2E86AB",
    "AVLTree": "#E07A5F",
    "HashTable": "#3D9970",
}
MARKERS = {
    "DynamicArray": "o",
    "AVLTree": "s",
    "HashTable": "^",
}
LABELS = {
    "DynamicArray": "Dynamic Array",
    "AVLTree": "AVL Tree (profit-keyed)",
    "HashTable": "Hash Table (ID-keyed)",
}


def load_results(path):
    data = {}
    with open(path, "r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            ds = row["DS_Name"]
            data.setdefault(ds, []).append({
                "N": int(row["N"]),
                "Load_ms": float(row["Load_ms"]),
                "Lookup_ms": float(row["Lookup_ms"]),
                "Range_ms": float(row["Range_ms"]),
                "Update_ms": float(row["Update_ms"]),
                "Delete_ms": float(row["Delete_ms"]),
                "Peak_RAM_MB": float(row["Peak_RAM_MB"]),
            })
    for ds in data:
        data[ds].sort(key=lambda r: r["N"])
    return data


def save_line_panel(ax, data, metric, title, ylabel, use_log=False):
    for ds in ["DynamicArray", "AVLTree", "HashTable"]:
        if ds not in data:
            continue
        xs = [r["N"] / 1000.0 for r in data[ds]]
        ys = [max(r[metric], 0.01) if use_log else r[metric] for r in data[ds]]
        ax.plot(xs, ys, marker=MARKERS[ds], color=COLORS[ds],
                linewidth=2.2, markersize=7, label=LABELS[ds])
    ax.set_title(title, fontsize=11, fontweight="bold", pad=8)
    ax.set_xlabel("Dataset Size N (thousands)", fontsize=9.5)
    ax.set_ylabel(ylabel, fontsize=9.5)
    if use_log:
        ax.set_yscale("log")
    ax.set_xticks([10, 25, 50, 100])
    ax.grid(True, linestyle="--", alpha=0.45)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)


def main():
    os.makedirs(PLOTS_DIR, exist_ok=True)
    data = load_results(RESULTS_CSV)

    # 1. Scaling Overview (2x2 subplots)
    fig, axes = plt.subplots(2, 2, figsize=(10.5, 7.2))
    save_line_panel(axes[0, 0], data, "Lookup_ms",
                    "Exact Order ID Lookup (4,000 ops)", "Time (ms) — log scale", use_log=True)
    save_line_panel(axes[0, 1], data, "Range_ms",
                    "Profit-Range Query (2,000 ops)", "Time (ms) — log scale", use_log=True)
    save_line_panel(axes[1, 0], data, "Update_ms",
                    "Profit Update (2,000 ops)", "Time (ms) — log scale", use_log=True)
    save_line_panel(axes[1, 1], data, "Delete_ms",
                    "Delete + Re-insert (2,000 ops)", "Time (ms) — log scale", use_log=True)

    handles, labels = axes[0, 0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="upper center", ncol=3, frameon=False,
               fontsize=10, bbox_to_anchor=(0.5, 0.99))
    fig.suptitle("MarginPulse — Operation Scaling (N = 10k to 100k)",
                 fontsize=13, fontweight="bold", y=1.03)
    plt.tight_layout(rect=[0, 0, 1, 0.94])
    fig.savefig(os.path.join(PLOTS_DIR, "scaling_operations.png"), dpi=220, bbox_inches="tight")
    plt.close(fig)

    # 2. Bulk Load Time comparison
    fig, ax = plt.subplots(figsize=(7.5, 4.3))
    save_line_panel(ax, data, "Load_ms",
                    "Bulk Load Time (CSV Parse + Insert)", "Time (ms)", use_log=False)
    ax.legend(frameon=False, fontsize=9.5)
    plt.tight_layout()
    fig.savefig(os.path.join(PLOTS_DIR, "bulk_load_ms.png"), dpi=220, bbox_inches="tight")
    plt.close(fig)

    # 3. Memory Footprint grouped bar chart
    fig, ax = plt.subplots(figsize=(7.8, 4.4))
    sizes = [10000, 25000, 50000, 100000]
    x = np.arange(len(sizes))
    width = 0.25
    for idx, ds in enumerate(["DynamicArray", "AVLTree", "HashTable"]):
        ram = [next(r["Peak_RAM_MB"] for r in data[ds] if r["N"] == n) for n in sizes]
        bars = ax.bar(x + (idx - 1) * width, ram, width,
                      label=LABELS[ds], color=COLORS[ds], edgecolor="white")
        for b in bars:
            h = b.get_height()
            if h >= 1.0:
                ax.text(b.get_x() + b.get_width() / 2, h + 0.4, f"{h:.1f}",
                        ha="center", va="bottom", fontsize=7.5)
    ax.set_title("Tracked Memory Footprint Across Dataset Scales",
                 fontsize=11.5, fontweight="bold", pad=10)
    ax.set_xlabel("Dataset Size N", fontsize=9.5)
    ax.set_ylabel("Peak Tracked RAM (MB)", fontsize=9.5)
    ax.set_xticks(x)
    ax.set_xticklabels(["10k", "25k", "50k", "100k"])
    ax.legend(frameon=False, fontsize=9.5)
    ax.grid(True, axis="y", linestyle="--", alpha=0.45)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    plt.tight_layout()
    fig.savefig(os.path.join(PLOTS_DIR, "memory_footprint_mb.png"), dpi=220, bbox_inches="tight")
    plt.close(fig)

    # 4. N = 100k Workload Profile (side-by-side comparison)
    fig, ax = plt.subplots(figsize=(8.6, 4.6))
    ops = ["Load_ms", "Lookup_ms", "Range_ms", "Update_ms", "Delete_ms"]
    op_labels = ["Bulk Load", "Exact Lookup\n(4k ops)", "Profit Range\n(2k ops)",
                 "Profit Update\n(2k ops)", "Delete+Reinsert\n(2k ops)"]
    x = np.arange(len(ops))
    width = 0.25
    for idx, ds in enumerate(["DynamicArray", "AVLTree", "HashTable"]):
        row100 = next(r for r in data[ds] if r["N"] == 100000)
        vals = [max(row100[k], 0.05) for k in ops]
        ax.bar(x + (idx - 1) * width, vals, width, label=LABELS[ds], color=COLORS[ds])
    ax.set_yscale("log")
    ax.set_title("N = 100,000 Workload Comparison (Log Scale)",
                 fontsize=11.5, fontweight="bold", pad=10)
    ax.set_ylabel("Execution Time (ms) — log scale", fontsize=9.5)
    ax.set_xticks(x)
    ax.set_xticklabels(op_labels, fontsize=9)
    ax.legend(frameon=False, fontsize=9.5)
    ax.grid(True, axis="y", linestyle="--", alpha=0.45)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    plt.tight_layout()
    fig.savefig(os.path.join(PLOTS_DIR, "comparison_100k.png"), dpi=220, bbox_inches="tight")
    plt.close(fig)

    print("Generated 4 plots in", PLOTS_DIR)


if __name__ == "__main__":
    main()
