
import pandas as pd

# Load process benchmark results
data = pd.read_csv("benchmarks/process_results.csv")

# Check that all three methods have 30 trials
print("\nTRIAL COUNTS")
print(data.groupby("method")["time_ms"].count())

# Calculate descriptive statistics
summary = data.groupby("method")["time_ms"].agg(
    ["count", "mean", "median", "std", "min", "max"]
)

# Display statistics
print("\nPROCESS CREATION STATISTICAL ANALYSIS")
print("=" * 70)
print(summary.round(6))

# Save statistics
summary.to_csv("results/process_statistics.csv")

print("\nStatistics saved to results/process_statistics.csv")
