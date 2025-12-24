# Quick plot script for the benchmark results
import csv
import matplotlib.pyplot as plt

# Loading up the data from CSV
threads = []
serial_ms = []
parallel_ms = []
speedup = []

with open("../data/results.csv", "r", newline="") as f:
    reader = csv.DictReader(f)
    for row in reader:
        threads.append(int(row["threads"]))
        serial_ms.append(float(row["serial_ms"]))
        parallel_ms.append(float(row["parallel_ms"]))
        speedup.append(float(row["speedup"]))

# Plotting runtime vs threads
plt.figure()
plt.plot(threads, serial_ms, marker="o", label="Serial (same baseline)")
plt.plot(threads, parallel_ms, marker="o", label="Parallel (OpenMP)")
plt.xlabel("Threads")
plt.ylabel("Runtime (ms)")
plt.title("Runtime vs Threads")
plt.legend()
plt.tight_layout()
plt.savefig("runtime_vs_threads.png")
plt.show()

# Now speedup plot
plt.figure()
plt.plot(threads, speedup, marker="o")
plt.xlabel("Threads")
plt.ylabel("Speedup")
plt.title("Speedup vs Threads")
plt.tight_layout()
plt.savefig("speedup_vs_threads.png")
plt.show()
