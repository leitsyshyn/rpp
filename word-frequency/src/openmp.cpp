#include "common.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <omp.h>

namespace {

void print_usage(const char* program_name) {
    std::cerr << "Usage: " << program_name << " <input_file> [output_file]\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2 && argc != 3) {
        print_usage(argv[0]);
        return 1;
    }

    const std::string input_path = argv[1];
    const std::optional<std::string> output_path = (argc == 3) ? std::optional<std::string>(argv[2]) : std::nullopt;

    try {
        const auto start = std::chrono::steady_clock::now();

        const std::string text = wf::read_file(input_path);
        const std::vector<std::string> words = wf::extract_words(text);

        const int max_threads = omp_get_max_threads();
        std::vector<wf::FrequencyMap> local_maps(static_cast<std::size_t>(max_threads));

        #pragma omp parallel
        {
            const int thread_id = omp_get_thread_num();
            const int thread_count = omp_get_num_threads();
            const std::size_t total_words = words.size();
            const std::size_t begin = total_words * static_cast<std::size_t>(thread_id) / static_cast<std::size_t>(thread_count);
            const std::size_t end = total_words * static_cast<std::size_t>(thread_id + 1) / static_cast<std::size_t>(thread_count);

            local_maps[static_cast<std::size_t>(thread_id)] = wf::count_words_range(words, begin, end);
        }

        wf::FrequencyMap frequencies;
        for (const auto& local_map : local_maps) {
            wf::merge_frequencies(frequencies, local_map);
        }

        if (output_path.has_value()) {
            wf::write_frequencies(frequencies, *output_path);
        } else {
            wf::write_frequencies(frequencies, std::cout);
            if (!std::cout) {
                throw std::runtime_error("Failed to write output to stdout");
            }
        }

        const auto end = std::chrono::steady_clock::now();
        const std::chrono::duration<double> elapsed = end - start;
        std::cerr << "Execution time: " << elapsed.count() << " sec\n";
    } catch (const std::exception& exception) {
        std::cerr << "Error: " << exception.what() << '\n';
        return 1;
    }

    return 0;
}
