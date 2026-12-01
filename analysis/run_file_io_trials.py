
import csv
import random
import re
import subprocess
from pathlib import Path

FILE_SIZE = 10 * 1024 * 1024
TRIALS = 30

PROJECT = Path(__file__).resolve().parent.parent
CSV_FILE = PROJECT / "benchmarks" / "file_io_results.csv"

PROGRAMS = {
    "read_write": "file_io/read_write.c",
    "fread_fwrite": "file_io/fread_fwrite.c",
    "mmap": "file_io/mmap.c",
    "sendfile": "file_io/sendfile.c",
}

def compile_programs():
    for name, source in PROGRAMS.items():
        output = PROJECT / "file_io" / name

        print(f"Compiling {name}...")

        subprocess.run(
            ["gcc", "-Wall", "-Wextra", "-O2",
             str(PROJECT / source), "-o", str(output)],
            check=True
        )

def extract_value(pattern, output):
    match = re.search(pattern, output, re.IGNORECASE)

    if not match:
        raise ValueError(
            f"Could not find expected measurement: {pattern}\n{output}"
        )

    return float(match.group(1))

def run_benchmark(method):
    executable = PROJECT / "file_io" / method

    result = subprocess.run(
        [str(executable), str(FILE_SIZE)],
        cwd=PROJECT,
        capture_output=True,
        text=True,
        check=True
    )

    output = result.stdout

    if method == "sendfile":
        transfer_time = extract_value(
            r"Transfer time:\s*([\d.]+)\s*seconds", output
        )
        transfer_speed = extract_value(
            r"Throughput:\s*([\d.]+)\s*MB/s", output
        )

        return {
            "write_time": 0,
            "read_time": transfer_time,
            "write_speed": 0,
            "read_speed": transfer_speed
        }

    write_time = extract_value(
        r"Write time:\s*([\d.]+)\s*seconds", output
    )
    read_time = extract_value(
        r"Read time:\s*([\d.]+)\s*seconds", output
    )
    write_speed = extract_value(
        r"Write throughput:\s*([\d.]+)\s*MB/s", output
    )
    read_speed = extract_value(
        r"Read throughput:\s*([\d.]+)\s*MB/s", output
    )

    return {
        "write_time": write_time,
        "read_time": read_time,
        "write_speed": write_speed,
        "read_speed": read_speed
    }

def main():
    compile_programs()

    methods = list(PROGRAMS.keys())
    rows = []

    print("\nRunning warm-up trials...")

    for method in methods:
        run_benchmark(method)

    print("\nStarting 30 measured trials per method.")
    print("Please allow the benchmark to finish.")

    random.seed(42)

    for trial in range(1, TRIALS + 1):
        random.shuffle(methods)

        for method in methods:
            values = run_benchmark(method)

            rows.append({
                "method": method,
                "file_size_bytes": FILE_SIZE,
                "buffer_size": 4096 if method in
                    ("read_write", "fread_fwrite") else 0,
                "trial": trial,
                "write_time_seconds": values["write_time"],
                "read_time_seconds": values["read_time"],
                "write_MB_s": values["write_speed"],
                "read_MB_s": values["read_speed"]
            })

        print(f"Completed trial round {trial}/{TRIALS}")

    fields = [
        "method",
        "file_size_bytes",
        "buffer_size",
        "trial",
        "write_time_seconds",
        "read_time_seconds",
        "write_MB_s",
        "read_MB_s"
    ]

    CSV_FILE.parent.mkdir(parents=True, exist_ok=True)

    with open(CSV_FILE, "w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)

    print("\nAll benchmarks completed!")
    print(f"Total measurements: {len(rows)}")
    print(f"Results saved to: {CSV_FILE}")

if __name__ == "__main__":
    main()
