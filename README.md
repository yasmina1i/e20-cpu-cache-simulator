# E20 CPU & Cache Simulator

A C++ implementation of an E20 processor simulator, extended with a configurable memory cache hierarchy. The project models machine-language instruction execution, processor state management, and memory access behavior across L1 and L2 caches.

Developed in two stages: first implementing the CPU simulator, then extending it with cache simulation to explore how cache configuration and memory access patterns affect cache hits, misses, and replacement behavior.

## Features

### 1. CPU Simulation (`src/sim.cpp`)

Simulates the execution of E20 machine-language programs, including:

- **Instruction decoding:** Interprets 16-bit machine instructions using bitwise operations.
- **Arithmetic and logical operations:** Supports addition, subtraction, bitwise operations, and comparisons.
- **Control flow:** Handles conditional branches, jumps, jump-and-link, and jump-register instructions.
- **Memory operations:** Simulates load and store instructions across 8,192 memory cells.
- **Processor state management:** Maintains eight general-purpose registers and the program counter.
- **Execution results:** Outputs final register values, program counter state, and a memory dump.

### 2. Cache Simulation (`src/simcache.cpp`)

Extends the CPU simulator with a configurable cache subsystem that tracks memory access behavior during program execution.

Key features include:

- **L1 and L2 caching:** Supports single-level and two-level cache configurations.
- **Configurable cache architecture:** Allows customization of cache size, associativity, and block size.
- **Cache mapping:** Supports direct-mapped, set-associative, and fully associative configurations.
- **LRU replacement:** Uses a Least Recently Used eviction policy to manage blocks in associative caches.
- **Write-through and write-allocate policies:** Updates simulated cache contents and memory during store operations.
- **Cache-access logging:** Records cache hits, misses, writes, memory addresses, program counter values, and cache row indices.

## Technical Implementation

### CPU Architecture

The CPU simulator uses bitwise operations to decode instructions and execute the corresponding processor operations.

It maintains:

- Eight 16-bit general-purpose registers
- A 16-bit program counter
- 8,192 addressable memory cells

Instructions are processed sequentially unless a branch or jump changes the program counter. The simulator updates register and memory values according to the instruction being executed.

### Cache Architecture

The cache simulator introduces two primary data structures:

**`Row`**

Represents a cache set and maintains its stored tags. Uses a vector to track block usage order, supporting LRU replacement when an associative cache set reaches capacity.

**`Cache`**

Represents a configurable cache level and manages:

- Cache size, associativity, and block size
- Address mapping to cache rows and tags
- Cache hit and miss detection
- Block insertion and replacement
- Memory write behavior
- Cache-access logging

For a memory read, the simulator checks L1 first. If the access misses and an L2 cache is configured, it checks L2. Cache contents are updated according to the access result.

For memory writes, the simulator applies a write-through, write-allocate policy.

The cache subsystem models access behavior rather than physical hardware or actual CPU performance improvements.

## Project Structure

```text
e20-cpu-cache-simulator/
├── README.md
├── src/
│   ├── sim.cpp
│   └── simcache.cpp
├── tests/
├── docs/
└── .gitignore
```

- `src/` contains both C++ implementations.
- `tests/` contains permitted test programs and expected outputs.
- `docs/` contains supplemental architecture documentation, if included.

## Getting Started

### Prerequisites

- C++ compiler supporting C++11 or later
- Linux, macOS, or another environment with a compatible C++ toolchain

### Compilation

From the repository's root directory, compile the CPU simulator:

```bash
g++ -std=c++11 -Wall -o sim src/sim.cpp
```

Compile the cache simulator:

```bash
g++ -std=c++11 -Wall -o simcache src/simcache.cpp
```

These commands create two executables, `sim` and `simcache`, in the repository root.

### Running the CPU Simulator

Execute an E20 machine-language program:

```bash
./sim tests/cpu/loop3.bin
```

The simulator prints the final processor state, including register values, the program counter, and memory contents.

### Running the Cache Simulator

Execute a program with an L1 cache:

```bash
./simcache tests/cache/test.bin --cache 2,1,2
```

Execute a program with both L1 and L2 caches:

```bash
./simcache tests/cache/test.bin --cache 2,1,1,8,4,2
```

The cache configuration uses the following format:

```text
--cache L1size,L1associativity,L1blocksize
```

Or, for two cache levels:

```text
--cache L1size,L1associativity,L1blocksize,L2size,L2associativity,L2blocksize
```

The example commands assume the corresponding machine-code files are available in the `tests/` directory.

### Example Cache Output

```text
Cache L1 has size 2, associativity 1, blocksize 2, rows 1
L1 MISS pc:    1    addr:    6    row:   0
L1 HIT  pc:    2    addr:    7    row:   0
L1 SW   pc:    4    addr:    6    row:   0
```

This demonstrates how changing the cache block size can affect subsequent memory accesses. When consecutive memory addresses occupy the same cached block, a later access may result in a hit.

## Testing

The simulators were developed using E20 machine-language examples and test cases provided as part of the course.

The test materials cover instruction execution, processor state updates, and cache behavior under different configurations.

Additional testing can be performed by running E20 programs with different cache sizes, block sizes, and associativity settings and comparing the output with expected results.

## Technologies & Concepts

**Language:** C++

**Core concepts:**
- Computer architecture
- Instruction set simulation
- Bitwise operations and instruction decoding
- Data structures and memory management
- Cache mapping and associativity
- LRU replacement algorithms
- Memory hierarchies
- Systems programming

## Project Background

Developed individually for **CS-UY 2214: Computer Architecture and Organization** at NYU Tandon School of Engineering.

The project was completed in two stages, with the second building directly on the first to extend the processor simulator with a configurable cache subsystem.

Instructor-provided starter code was used for selected input-parsing and output-formatting functionality. The processor execution logic and cache simulation functionality were implemented as part of the coursework.

## Author

**Yasmin Ali**

Computer Science, NYU Tandon School of Engineering

[Portfolio](https://ali-yasmin.com) | [GitHub](https://github.com/yasmina1i)
