
import pandas as pd
import os

# Load all 120 measurements
data = pd.read_csv("benchmarks/file_io_results.csv")

os.makedirs("results", exist_ok=True)

print("\nFILE I/O PERFORMANCE ANALYSIS")
print("=" * 75)

# Verify trial counts
print("\nTRIAL COUNTS")
print(data.groupby("method")["trial"].count())

# Separate sendfile because it measures file transfer,
# not ordinary file writing or reading.
ordinary_io = data[data["method"] != "sendfile"]
sendfile_data = data[data["method"] == "sendfile"]

# Calculate write statistics
write_stats = ordinary_io.groupby("method")["write_MB_s"].agg(
    ["count", "mean", "median", "std", "min", "max"]
)

# Calculate ordinary read statistics
read_stats = ordinary_io.groupby("method")["read_MB_s"].agg(
    ["count", "mean", "median", "std", "min", "max"]
)

# Calculate sendfile transfer statistics
transfer_stats = sendfile_data["read_MB_s"].agg(
    ["count", "mean", "median", "std", "min", "max"]
)

print("\nWRITE THROUGHPUT STATISTICS (MB/s)")
print(write_stats.round(3))

print("\nREAD THROUGHPUT STATISTICS (MB/s)")
print(read_stats.round(3))

print("\nSENDFILE TRANSFER THROUGHPUT (MB/s)")
print(transfer_stats.round(3))

# Save statistics
write_stats.to_csv("results/file_io_write_statistics.csv")
read_stats.to_csv("results/file_io_read_statistics.csv")
transfer_stats.to_csv("results/sendfile_statistics.csv")

print("\nAll file I/O statistics saved successfully!")
