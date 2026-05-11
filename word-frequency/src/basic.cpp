#include "common.hpp"

#include <chrono>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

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
        const wf::FrequencyMap frequencies = wf::count_words(words);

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
