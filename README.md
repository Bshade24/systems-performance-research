Systems Performance Research – Phase 2
Project Overview

This project investigates file I/O performance and process creation performance using C benchmarks on Ubuntu running through WSL2.

File I/O Experiments
Unbuffered I/O (read() / write())
Buffered I/O (fread() / fwrite())
Memory-mapped I/O (mmap())
Zero-copy file transfer (sendfile())

Each method was tested with 30 trials using a 10 MB file.

Process Creation Experiments
fork() + exec()
vfork() + exec()
posix_spawn()

Each method was tested with 30 trials.

Experimental Results

The benchmarks/ directory contains the CSV measurement datasets.

The results/ directory contains:

Descriptive statistics
Performance comparison graphs
File I/O analysis results
Analysis Tools
C (GCC)
Python 3
Pandas
Matplotlib
Ubuntu WSL2
Visual Studio Code
Running the Analysis

Activate the Python environment:

bash
source .venv/bin/activate


Run process analysis:

bash
python analysis/process_analysis.py


Run file I/O analysis:

bash
python analysis/file_io_analysis.py


Generate process graphs:

bash
python analysis/process_graphs.py


Generate file I/O graphs:

bash
python analysis/file_io_graphs.py