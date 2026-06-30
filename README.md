# Cache Hierarchy and Replacement Policy Analysis using Intel PIN

## Overview

This project is a cache hierarchy simulator and memory access analysis framework built using Intel PIN. The tool dynamically instruments benchmark applications, captures memory access behavior, and evaluates cache performance under different replacement policies.

The simulator models a two-level cache hierarchy (L1 and L2) and compares the effectiveness of:

* LRU (Least Recently Used)
* Approximate LRU
* FIFO (First-In First-Out)
* Random Replacement

The project also measures memory locality characteristics and generates benchmark reports and visualizations.

---

## Features

* Dynamic Binary Instrumentation using Intel PIN
* Two-Level Cache Hierarchy Simulation
* Multiple Cache Replacement Policies
* Memory Access Tracking
* Spatial Locality Analysis
* Temporal Locality Analysis
* CSV Report Generation
* Automated Benchmark Evaluation
* Performance Visualization using Python

---

## System Architecture

```text
Application
      │
      ▼
Intel PIN Instrumentation
      │
      ▼
Memory Access Collection
      │
      ▼
Cache Simulator
 ┌─────────────┐
 │     L1      │
 └─────────────┘
        │
        ▼
 ┌─────────────┐
 │     L2      │
 └─────────────┘
        │
        ▼
 Replacement Policy Analysis
        │
        ▼
 CSV Reports + Graphs
```

---

## Cache Configuration

### L1 Cache

* Fast access cache
* Tracks memory references
* Records hits and misses

### L2 Cache

* Activated on L1 misses
* Measures secondary cache performance
* Evaluates hierarchy effectiveness

---

## Replacement Policies Evaluated

### LRU (Least Recently Used)

Evicts the block that has not been accessed for the longest period.

### Approximate LRU

Hardware-friendly approximation of true LRU with lower overhead.

### FIFO (First In First Out)

Evicts the oldest block in the cache regardless of usage.

### Random

Randomly selects a block for replacement.

---

## Benchmarks

### Matrix Multiplication

Tests cache behavior under heavy computational workloads with repeated accesses.

### Matrix Transpose

Creates strided memory accesses and demonstrates cache-unfriendly patterns.

### Sequential Traversal

Represents highly cache-friendly access patterns with strong spatial locality.

### Linked List Traversal

Demonstrates pointer chasing and poor spatial locality.

---

## Benchmark Results

| Workload              | L1 Miss Rate (%) | Spatial Locality (%) | Temporal Locality (%) |
| --------------------- | ---------------- | -------------------- | --------------------- |
| Matrix Multiply       | 0.49             | 78.55                | 78.57                 |
| Matrix Transpose      | 3.06             | 38.29                | 87.24                 |
| Sequential Traversal  | 0.16             | 67.50                | 87.50                 |
| Linked List Traversal | 6.25             | 18.75                | 93.75                 |

---

## Performance Analysis

### Key Findings

* Sequential Traversal achieved the lowest miss rate due to contiguous memory access.
* Matrix Multiply exhibited strong cache utilization and locality.
* Matrix Transpose generated significantly higher cache misses because of strided accesses.
* Linked List Traversal showed poor spatial locality due to non-contiguous memory allocation.
* LRU consistently provided competitive cache performance across workloads.

---

## Generated Reports

### results.csv

Contains:

* Instruction Count
* Memory Access Count
* L1 Hits
* L1 Misses
* L2 Hits
* L2 Misses
* Spatial Locality
* Temporal Locality

### policy_comparison.csv

Contains replacement policy comparison results.

### benchmark_summary.csv

Provides summarized cache performance metrics for each benchmark.

---

## Graphs

### L1 Miss Rate Comparison

![L1 Miss Rate](images/l1_miss_rate.png)

### Spatial Locality Comparison

![Spatial Locality](images/spatial_locality.png)

### Temporal Locality Comparison

![Temporal Locality](images/temporal_locality.png)

---

## How to Build

Compile the PIN tool:

```bash
make obj-intel64/mytrace.so TARGET=intel64
```

---

## Running Benchmarks

### Matrix Multiplication

```bash
~/pin_kit/pin -t obj-intel64/mytrace.so -- ./matrix_multiply
```

### Matrix Transpose

```bash
~/pin_kit/pin -t obj-intel64/mytrace.so -- ./matrix_transpose
```

### Sequential Traversal

```bash
~/pin_kit/pin -t obj-intel64/mytrace.so -- ./vector_traversal
```

### Linked List Traversal

```bash
~/pin_kit/pin -t obj-intel64/mytrace.so -- ./linked_list
```

---

## Technologies Used

* C++
* Intel PIN
* Cache Simulation
* Dynamic Binary Instrumentation
* Python
* Matplotlib
* Linux

---

## Learning Outcomes

Through this project:

* Developed understanding of cache hierarchies
* Studied memory locality concepts
* Implemented multiple replacement policies
* Learned dynamic binary instrumentation
* Analyzed real workload memory behavior
* Generated quantitative performance reports

---

## Future Improvements

* Multi-Core Cache Simulation
* Cache Coherence Protocol Analysis
* Hardware Prefetching Models
* Advanced Replacement Policies
* Interactive Dashboard for Visualization

---

## Author

Gowtham Telgamalla
Vansh Bansal
Computer Science Engineering Student

Focused on Computer Architecture.

