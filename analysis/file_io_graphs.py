
import pandas as pd
import matplotlib.pyplot as plt
import os

data = pd.read_csv("benchmarks/file_io_results.csv")

os.makedirs("results", exist_ok=True)

# Separate sendfile from ordinary file I/O
ordinary = data[data["method"] != "sendfile"]
sendfile = data[data["method"] == "sendfile"]

# Graph 1: Average write throughput
write_avg = ordinary.groupby("method")["write_MB_s"].mean()

plt.figure(figsize=(9, 6))
write_avg.plot(kind="bar", color="steelblue")

plt.title("Average File I/O Write Throughput")
plt.xlabel("I/O Method")
plt.ylabel("Throughput (MB/s)")
plt.xticks(rotation=0)
plt.grid(axis="y", alpha=0.3)
plt.tight_layout()
plt.savefig("results/file_io_write.png", dpi=300)
plt.close()

# Graph 2: Average read throughput
read_avg = ordinary.groupby("method")["read_MB_s"].mean()

plt.figure(figsize=(9, 6))
read_avg.plot(kind="bar", color="seagreen")

plt.title("Average File I/O Read Throughput")
plt.xlabel("I/O Method")
plt.ylabel("Throughput (MB/s)")
plt.xticks(rotation=0)
plt.grid(axis="y", alpha=0.3)
plt.tight_layout()
plt.savefig("results/file_io_read.png", dpi=300)
plt.close()

# Graph 3: Sendfile transfer throughput
plt.figure(figsize=(8, 6))
plt.boxplot(sendfile["read_MB_s"], tick_labels=["sendfile"])

plt.title("Zero-Copy File Transfer Performance")
plt.ylabel("Transfer Throughput (MB/s)")
plt.grid(axis="y", alpha=0.3)
plt.tight_layout()
plt.savefig("results/file_io_sendfile.png", dpi=300)
plt.close()

print("File I/O graphs generated successfully!")
print("results/file_io_write.png")
print("results/file_io_read.png")
print("results/file_io_sendfile.png")
