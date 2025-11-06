import subprocess
import time
import os
import shutil
import pandas as pd

# Configuration
benchmark_dir = "benchmark"
num_runs = 1  # Number of times to run each benchmark

interpreters = {
    "CPython": "python3",
    "MiniPy": "./minipy",
}

if shutil.which("pypy3"):
    interpreters["PyPy"] = "pypy3"
else:
    print("Warning: PyPy not found in PATH, skipping PyPy benchmarks.")

# Collect .py files from benchmark folder
benchmark_files = [f for f in os.listdir(benchmark_dir) if f.endswith(".py")]
benchmark_files.remove("benchmark.py")  # Exclude this script

# Prepare results container
results = []

# Run each benchmark under each interpreter multiple times
for file in benchmark_files:
    file_path = os.path.join(benchmark_dir, file)
    for name, cmd in interpreters.items():
        times = []
        for _ in range(num_runs):
            try:
                start = time.time()
                subprocess.run([cmd, file_path], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
                end = time.time()
                times.append(end - start)
            except subprocess.TimeoutExpired:
                times.append(float('inf'))
            except Exception:
                times.append(None)
        # Compute average ignoring None values
        valid_times = [t for t in times if t is not None]
        avg_time = sum(valid_times) / len(valid_times) if valid_times else None
        results.append({
            "Benchmark": file,
            "Interpreter": name,
            "Time (s)": round(avg_time, 3) if avg_time is not None else "Error"
        })

# Create a DataFrame and reshape for table output
df = pd.DataFrame(results)
pivot_df = df.pivot(index="Benchmark", columns="Interpreter", values="Time (s)")
print(pivot_df.to_markdown())
print("The result is exported to benchmark_results.csv")
pivot_df.to_csv("benchmark/benchmark_results.csv")
