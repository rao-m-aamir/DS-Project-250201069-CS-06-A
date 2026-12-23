# Dataset Setup — 100,000 Sales Records

- **Source:** Kaggle — *100,000 Sales Records* (`okhiriadaveoseghale/100000-sales-records`)
- **Full file:** `data/100000 Sales Records.csv` in this repository (~12.5 MB, 100,000 records + 1 header row)
- **Columns used by `CSVLoader`:**
  - `0`: `Region`
  - `2`: `Item Type`
  - `3`: `Sales Channel`
  - `6`: `Order ID` (`long long`)
  - `8`: `Units Sold` (`int`)
  - `9`: `Unit Price` (`double`)
  - `11`: `Total Revenue` (`double`)
  - `13`: `Total Profit` (`double`)

## Quick Test
A 100-row sample is already included in this folder: `data_scripts/sample_100_rows.csv`.

## Running Full 100k Benchmarks
The full dataset is already in the repository, and the programs use it by default:
- `build\marginpulse.exe --benchmark` runs the benchmark on it.
- In the CLI menu, option 1 offers it as the default path (press Enter).
- The dashboard loads it on start.

To use a different CSV, pass its path as a command-line argument or type it when asked.
