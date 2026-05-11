SRC_DIR := src
IO_DIR := io
DIST_DIR := dist

CXX ?= g++
MPICXX ?= mpic++
MPIRUN ?= mpiexec
MPI_FLAGS ?=
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
UNAME_S := $(shell uname -s)
LIBOMP_PREFIX ?= $(shell brew --prefix libomp 2>/dev/null || printf %s /opt/homebrew/opt/libomp)

ifeq ($(UNAME_S),Darwin)
OPENMP_FLAGS ?= -Xpreprocessor -fopenmp -I$(LIBOMP_PREFIX)/include -L$(LIBOMP_PREFIX)/lib -lomp
else
OPENMP_FLAGS ?= -fopenmp
endif

BASIC_BIN := $(DIST_DIR)/basic
OPENMP_BIN := $(DIST_DIR)/openmp
MPI_BIN := $(DIST_DIR)/mpi

COMMON_SRC := $(SRC_DIR)/common.cpp
BASIC_SRC := $(SRC_DIR)/basic.cpp $(COMMON_SRC)
OPENMP_SRC := $(SRC_DIR)/openmp.cpp $(COMMON_SRC)
MPI_SRC := $(SRC_DIR)/mpi.cpp $(COMMON_SRC)

INPUT_FILE := $(IO_DIR)/input.txt
OUTPUT_BASIC := $(IO_DIR)/output_basic.txt
OUTPUT_OPENMP := $(IO_DIR)/output_openmp.txt
OUTPUT_MPI := $(IO_DIR)/output_mpi.txt
TEST_OPENMP_1 := $(DIST_DIR)/test_openmp_1.txt
TEST_OPENMP_2 := $(DIST_DIR)/test_openmp_2.txt
TEST_MPI_1 := $(DIST_DIR)/test_mpi_1.txt
TEST_MPI_2 := $(DIST_DIR)/test_mpi_2.txt

OMP_NUM_THREADS ?= 4
MPI_PROCS ?= 4

.PHONY: all basic openmp mpi run-basic run-openmp run-mpi clean test

all: basic openmp mpi

basic: $(BASIC_BIN)

openmp: $(OPENMP_BIN)

mpi: $(MPI_BIN)

$(DIST_DIR):
	mkdir -p $(DIST_DIR)

$(BASIC_BIN): $(BASIC_SRC) | $(DIST_DIR)
	$(CXX) $(CXXFLAGS) $(BASIC_SRC) -o $(BASIC_BIN)

$(OPENMP_BIN): $(OPENMP_SRC) | $(DIST_DIR)
	$(CXX) $(CXXFLAGS) $(OPENMP_FLAGS) $(OPENMP_SRC) -o $(OPENMP_BIN)

$(MPI_BIN): $(MPI_SRC) | $(DIST_DIR)
	$(MPICXX) $(CXXFLAGS) $(MPI_SRC) -o $(MPI_BIN)

run-basic: $(BASIC_BIN)
	./$(BASIC_BIN) $(INPUT_FILE) $(OUTPUT_BASIC)

run-openmp: $(OPENMP_BIN)
	OMP_NUM_THREADS=$(OMP_NUM_THREADS) ./$(OPENMP_BIN) $(INPUT_FILE) $(OUTPUT_OPENMP)

run-mpi: $(MPI_BIN)
	$(MPIRUN) $(MPI_FLAGS) -n $(MPI_PROCS) ./$(MPI_BIN) $(INPUT_FILE) $(OUTPUT_MPI)

test: all
	./$(BASIC_BIN) $(INPUT_FILE) $(OUTPUT_BASIC)
	OMP_NUM_THREADS=1 ./$(OPENMP_BIN) $(INPUT_FILE) $(TEST_OPENMP_1)
	OMP_NUM_THREADS=2 ./$(OPENMP_BIN) $(INPUT_FILE) $(TEST_OPENMP_2)
	OMP_NUM_THREADS=$(OMP_NUM_THREADS) ./$(OPENMP_BIN) $(INPUT_FILE) $(OUTPUT_OPENMP)
	$(MPIRUN) $(MPI_FLAGS) -n 1 ./$(MPI_BIN) $(INPUT_FILE) $(TEST_MPI_1)
	$(MPIRUN) $(MPI_FLAGS) -n 2 ./$(MPI_BIN) $(INPUT_FILE) $(TEST_MPI_2)
	$(MPIRUN) $(MPI_FLAGS) -n $(MPI_PROCS) ./$(MPI_BIN) $(INPUT_FILE) $(OUTPUT_MPI)
	@if cmp -s $(OUTPUT_BASIC) $(TEST_OPENMP_1) \
		&& cmp -s $(OUTPUT_BASIC) $(TEST_OPENMP_2) \
		&& cmp -s $(OUTPUT_BASIC) $(OUTPUT_OPENMP) \
		&& cmp -s $(OUTPUT_BASIC) $(TEST_MPI_1) \
		&& cmp -s $(OUTPUT_BASIC) $(TEST_MPI_2) \
		&& cmp -s $(OUTPUT_BASIC) $(OUTPUT_MPI); then \
		echo "Test passed: all implementations produced identical output."; \
	else \
		echo "Test failed: implementation outputs differ."; \
		exit 1; \
	fi

clean:
	rm -rf $(DIST_DIR)
