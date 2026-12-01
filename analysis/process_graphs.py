
import pandas as pd
import matplotlib.pyplot as plt
import os

# Load experimental data
data = pd.read_csv("benchmarks/process_results.csv")

# Create results directory if necessary
os.makedirs("results", exist_ok=True)

# Calculate average execution time
averages = data.groupby("method")["time_ms"].mean()

# Graph 1: Average execution time
plt.figure(figsize=(9, 6))

averages.plot(
    kind="bar",
    color=["steelblue", "seagreen", "darkorange"]
)

plt.title("Process Creation Performance Comparison")
plt.xlabel("Process Creation Method")
plt.ylabel("Average Execution Time (ms)")
plt.xticks(rotation=0)
plt.grid(axis="y", alpha=0.3)
plt.tight_layout()

plt.savefig("results/process_average.png", dpi=300)
plt.close()

# Graph 2: Distribution of execution times
plt.figure(figsize=(9, 6))

methods = ["fork_exec", "vfork_exec", "posix_spawn"]

values = [
    data[data["method"] == method]["time_ms"]
    for method in methods
]

plt.boxplot(values, tick_labels=methods)

plt.title("Process Creation Execution Time Distribution")
plt.xlabel("Process Creation Method")
plt.ylabel("Execution Time (ms)")
plt.grid(axis="y", alpha=0.3)
plt.tight_layout()

plt.savefig("results/process_boxplot.png", dpi=300)
plt.close()

print("Graphs generated successfully!")
print("Saved:")
print("results/process_average.png")
print("results/process_boxplot.png")
