# Dataset Setup — 100,000 Sales Records

- **Source:** Kaggle — *100,000 Sales Records* (`okhiriadaveoseghale/100000-sales-records`)
- **Full file name:** `100000 Sales Records.csv` (~12.5 MB, 100,000 records + 1 header row)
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
Download the dataset from Kaggle, extract `100000 Sales Records.csv`, and either:
- pass its path as a command-line argument to `marginpulse.exe`, or
- enter the path when prompted inside the interactive CLI menu.
