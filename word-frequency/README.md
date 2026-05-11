# Distributed Word Frequency Counting in a Text File

## Task Statement

This laboratory project implements deterministic word frequency counting for a text file in three ways:

1. basic serial implementation;
2. OpenMP implementation;
3. MPI implementation.

For the same input file, all three programs produce exactly the same sorted output.

## Project Structure

```text
word-frequency/
├── Makefile
├── README.md
├── io/
│   ├── input.txt
│   ├── output_basic.txt
│   ├── output_openmp.txt
│   └── output_mpi.txt
└── src/
    ├── common.hpp
    ├── common.cpp
    ├── basic.cpp
    ├── openmp.cpp
    └── mpi.cpp
```

After building, binaries are placed in `dist/`:

- `dist/basic`
- `dist/openmp`
- `dist/mpi`

## Word Normalization Rules

A word is a non-empty sequence of alphanumeric characters.

- all words are converted to lowercase;
- punctuation and whitespace are separators;
- other non-alphanumeric characters are also separators.

Examples:

- `Hello, MPI!` -> `hello`, `mpi`
- `word-count` -> `word`, `count`
- `Test123` -> `test123`

## Shared Algorithmic Parts

Reusable logic is placed in `src/common.hpp` and `src/common.cpp`:

- reading the full input file;
- extracting normalized words;
- counting words in a full vector or a half-open range `[begin, end)`;
- merging partial frequency maps;
- writing the final sorted frequencies;
- serializing and deserializing data for MPI communication.

The project uses `std::map<std::string, long long>` to keep output deterministic and lexicographically sorted.

## Implementation Algorithms

## Basic

File: `src/basic.cpp`

Algorithm:

1. read the whole input file into a string;
2. tokenize the string into normalized words;
3. count frequencies in one `std::map`;
4. write the sorted result to a file or to standard output.

This version is the correctness baseline.

## OpenMP

File: `src/openmp.cpp`

Algorithm:

1. read and tokenize the full input in the main thread;
2. enter an OpenMP parallel region;
3. split the vector of words into contiguous ranges by thread id;
4. each thread builds its own local `std::map`;
5. after the parallel region, merge all local maps into one global result;
6. write the final sorted result.

This avoids lock contention that would happen if all threads updated one shared map for every word.

The number of threads is controlled by `OMP_NUM_THREADS`.

## MPI

File: `src/mpi.cpp`

Algorithm:

1. initialize MPI;
2. rank 0 reads the file and tokenizes the whole text into words;
3. rank 0 splits the vector of words into contiguous ranges for all processes;
4. rank 0 serializes each process range as newline-separated words;
5. chunk sizes are distributed with `MPI_Scatter`;
6. serialized word chunks are distributed with `MPI_Scatterv`;
7. each process deserializes its words and counts local frequencies;
8. each process serializes its local map as `word count\n` lines;
9. result sizes are gathered with `MPI_Gather`;
10. serialized local maps are gathered with `MPI_Gatherv`;
11. rank 0 deserializes all local maps, merges them, and writes the final sorted output;
12. finalize MPI.

Only rank 0 writes the final output.

## Why MPI Splits by Words, Not Raw Bytes

The MPI version tokenizes the whole text on rank 0 before distribution. This is important because splitting raw bytes can cut a word in half at a process boundary and produce incorrect tokens. Splitting by already-extracted words guarantees correctness and identical output across all implementations.

## Timing

Each implementation prints execution time to `stderr`.

- serial and OpenMP use `std::chrono`;
- MPI uses `MPI_Wtime`.

The word-frequency output remains clean because it is written to a file or to `stdout`, while timing is sent to `stderr`.

Example:

```text
Execution time: 0.002315 sec
```

## Build

Default compiler variables in `Makefile`:

- `CXX ?= g++`
- `MPICXX ?= mpic++`
- `CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra`
- `OPENMP_FLAGS` is selected by platform:
  Linux uses `-fopenmp`
  macOS uses `-Xpreprocessor -fopenmp ... -lomp`

Build everything:

```bash
make
```

Build only one implementation:

```bash
make basic
make openmp
make mpi
```

## Run

Direct commands:

```bash
./dist/basic io/input.txt io/output_basic.txt
./dist/openmp io/input.txt io/output_openmp.txt
mpiexec -n 4 ./dist/mpi io/input.txt io/output_mpi.txt
```

If the output file path is omitted, the result is printed to `stdout`:

```bash
./dist/basic io/input.txt
```

Convenience Make targets:

```bash
make run-basic
make run-openmp
make run-mpi
```

## Test Correctness

Run the complete test:

```bash
make test
```

This target:

1. builds all three programs;
2. runs OpenMP with `1`, `2`, and `OMP_NUM_THREADS` threads on `io/input.txt`;
3. runs MPI with `1`, `2`, and `MPI_PROCS` processes on `io/input.txt`;
4. compares all generated outputs against the serial baseline;
5. writes the representative OpenMP and MPI outputs to `io/output_openmp.txt` and `io/output_mpi.txt`;
6. prints a success or failure message.

## Experiments

Run OpenMP with different thread counts:

```bash
OMP_NUM_THREADS=1 ./dist/openmp io/input.txt
OMP_NUM_THREADS=2 ./dist/openmp io/input.txt
OMP_NUM_THREADS=4 ./dist/openmp io/input.txt
```

Run MPI with different process counts:

```bash
mpiexec -n 1 ./dist/mpi io/input.txt
mpiexec -n 2 ./dist/mpi io/input.txt
mpiexec -n 4 ./dist/mpi io/input.txt
mpiexec --oversubscribe -n 16 ./dist/mpi io/input.txt
```

You can also change Make variables:

```bash
make run-openmp OMP_NUM_THREADS=2
make run-mpi MPI_PROCS=4
make run-mpi MPI_PROCS=16 MPI_FLAGS=--oversubscribe
```

If your local MPI runtime refuses to start more processes than available CPU slots, add `--oversubscribe`:

```bash
mpiexec --oversubscribe -n 16 ./dist/mpi io/input.txt
```

## Expected Speedup Limitations

- small input files may not speed up because thread and communication overhead dominates;
- larger input files benefit more from parallel work;
- MPI has additional serialization, scattering, gathering, and merging overhead.

Because of this, the basic implementation can be competitive on small inputs, while OpenMP and MPI are more useful for larger workloads.

## Error Handling and Edge Cases

The programs handle:

- missing or unreadable input file;
- invalid command-line arguments;
- empty input files;
- punctuation-only input;
- more MPI processes than words;
- cases where the number of words is not divisible by the number of threads or processes.

## Sample Input

`io/input.txt` contains:

```text
Hello MPI! Hello world.
World of MPI.
OpenMP and MPI count words, words, words.
```

Expected sorted output:

```text
and 1
count 1
hello 2
mpi 3
of 1
openmp 1
words 3
world 2
```

## Notes for macOS

On Linux, `g++` with `-fopenmp` and a standard MPI installation usually works directly.

On macOS, OpenMP support depends on your compiler:

- Homebrew GCC usually works with `-fopenmp` directly;
- Apple Clang often needs explicit `libomp` flags.

Example for Apple Clang with Homebrew `libomp`:

```bash
make openmp CXX=clang++ OPENMP_FLAGS="-Xpreprocessor -fopenmp -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp"
```

The MPI build can use either OpenMPI or MPICH as long as `mpic++` and `mpiexec` are available.
