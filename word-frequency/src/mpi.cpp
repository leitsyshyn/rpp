#include "common.hpp"

#include <mpi.h>

#include <exception>
#include <iostream>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

void print_usage(const char* program_name, int rank) {
    if (rank == 0) {
        std::cerr << "Usage: " << program_name << " <input_file> [output_file]\n";
    }
}

std::vector<int> build_word_counts(int total_words, int process_count) {
    std::vector<int> counts(static_cast<std::size_t>(process_count), 0);
    const int base = (process_count == 0) ? 0 : total_words / process_count;
    const int remainder = (process_count == 0) ? 0 : total_words % process_count;

    for (int rank = 0; rank < process_count; ++rank) {
        counts[static_cast<std::size_t>(rank)] = base + (rank < remainder ? 1 : 0);
    }

    return counts;
}

std::vector<int> build_displacements(const std::vector<int>& counts) {
    std::vector<int> displacements(counts.size(), 0);
    for (std::size_t index = 1; index < counts.size(); ++index) {
        displacements[index] = displacements[index - 1] + counts[index - 1];
    }
    return displacements;
}

}  // namespace

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);

    int rank = 0;
    int process_count = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    if (argc != 2 && argc != 3) {
        print_usage(argv[0], rank);
        MPI_Finalize();
        return 1;
    }

    const std::string input_path = argv[1];
    const std::optional<std::string> output_path = (argc == 3) ? std::optional<std::string>(argv[2]) : std::nullopt;

    try {
        MPI_Barrier(MPI_COMM_WORLD);
        const double start = MPI_Wtime();

        std::vector<int> chunk_sizes(static_cast<std::size_t>(process_count), 0);
        std::vector<int> chunk_displacements(static_cast<std::size_t>(process_count), 0);
        std::string serialized_all_chunks;

        if (rank == 0) {
            const std::string text = wf::read_file(input_path);
            const std::vector<std::string> words = wf::extract_words(text);
            const std::vector<int> word_counts = build_word_counts(static_cast<int>(words.size()), process_count);
            const std::vector<int> word_displacements = build_displacements(word_counts);

            std::vector<std::string> serialized_chunks(static_cast<std::size_t>(process_count));
            for (int process = 0; process < process_count; ++process) {
                const std::size_t begin = static_cast<std::size_t>(word_displacements[static_cast<std::size_t>(process)]);
                const std::size_t end = begin + static_cast<std::size_t>(word_counts[static_cast<std::size_t>(process)]);
                serialized_chunks[static_cast<std::size_t>(process)] = wf::serialize_words_range(words, begin, end);
                chunk_sizes[static_cast<std::size_t>(process)] = static_cast<int>(serialized_chunks[static_cast<std::size_t>(process)].size());
            }

            chunk_displacements = build_displacements(chunk_sizes);
            serialized_all_chunks.reserve(static_cast<std::size_t>(std::accumulate(chunk_sizes.begin(), chunk_sizes.end(), 0)));
            for (const auto& chunk : serialized_chunks) {
                serialized_all_chunks += chunk;
            }
        }

        int local_chunk_size = 0;
        MPI_Scatter(
            chunk_sizes.data(),
            1,
            MPI_INT,
            &local_chunk_size,
            1,
            MPI_INT,
            0,
            MPI_COMM_WORLD);

        std::string local_serialized_words(static_cast<std::size_t>(local_chunk_size), '\0');
        MPI_Scatterv(
            rank == 0 ? serialized_all_chunks.data() : nullptr,
            chunk_sizes.data(),
            chunk_displacements.data(),
            MPI_CHAR,
            local_chunk_size > 0 ? local_serialized_words.data() : nullptr,
            local_chunk_size,
            MPI_CHAR,
            0,
            MPI_COMM_WORLD);

        const std::vector<std::string> local_words = wf::deserialize_words(local_serialized_words);
        const wf::FrequencyMap local_frequencies = wf::count_words(local_words);
        const std::string local_serialized_frequencies = wf::serialize_frequencies(local_frequencies);
        const int local_result_size = static_cast<int>(local_serialized_frequencies.size());

        std::vector<int> result_sizes(static_cast<std::size_t>(process_count), 0);
        MPI_Gather(
            &local_result_size,
            1,
            MPI_INT,
            rank == 0 ? result_sizes.data() : nullptr,
            1,
            MPI_INT,
            0,
            MPI_COMM_WORLD);

        std::vector<int> result_displacements(static_cast<std::size_t>(process_count), 0);
        std::string gathered_results;
        if (rank == 0) {
            result_displacements = build_displacements(result_sizes);
            gathered_results.resize(static_cast<std::size_t>(std::accumulate(result_sizes.begin(), result_sizes.end(), 0)));
        }

        MPI_Gatherv(
            local_result_size > 0 ? local_serialized_frequencies.data() : nullptr,
            local_result_size,
            MPI_CHAR,
            rank == 0 && !gathered_results.empty() ? gathered_results.data() : nullptr,
            rank == 0 ? result_sizes.data() : nullptr,
            rank == 0 ? result_displacements.data() : nullptr,
            MPI_CHAR,
            0,
            MPI_COMM_WORLD);

        if (rank == 0) {
            wf::FrequencyMap final_frequencies;
            const std::string_view gathered_results_view(gathered_results);
            for (int process = 0; process < process_count; ++process) {
                const int offset = result_displacements[static_cast<std::size_t>(process)];
                const int size = result_sizes[static_cast<std::size_t>(process)];
                const std::string_view serialized_part = gathered_results_view.substr(
                    static_cast<std::size_t>(offset),
                    static_cast<std::size_t>(size));
                wf::merge_frequencies(final_frequencies, wf::deserialize_frequencies(serialized_part));
            }

            if (output_path.has_value()) {
                wf::write_frequencies(final_frequencies, *output_path);
            } else {
                wf::write_frequencies(final_frequencies, std::cout);
                if (!std::cout) {
                    throw std::runtime_error("Failed to write output to stdout");
                }
            }

            const double end = MPI_Wtime();
            std::cerr << "Execution time: " << (end - start) << " sec\n";
        }
    } catch (const std::exception& exception) {
        if (rank == 0) {
            std::cerr << "Error: " << exception.what() << '\n';
        }
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }

    MPI_Finalize();
    return 0;
}
